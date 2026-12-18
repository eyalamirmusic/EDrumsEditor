#pragma once

#include "Crossfade.h"
#include "TransportFade.h"
#include "../AudioFile/AudioFile.h"
#include "../Mixing/ChannelSettings.h"

#include <EDrums/Edit/Edit.h>

#include <MakeASound/Realtime/SPSCQueue.h>
#include <MakeASound/Realtime/Smoother.h>

#include <atomic>
#include <memory>
#include <optional>

namespace EDrums
{
// One mixer channel's source audio and how it plays: through the shared edit
// list (a drum track) or as recorded (a guide track).
struct PlayerSource
{
    SourceAudio audio;
    bool followsEdit = false;
};

// The sources the player reads, one entry per mixer channel, and the edit the
// ones that follow it share. Immutable once published; made by the make
// functions below so the audio thread never frees them.
using SourceList = Vector<PlayerSource>;
using SharedSourceList = std::shared_ptr<const SourceList>;
using SharedEditList = std::shared_ptr<const EditList>;

// Message thread only: each allocates and registers the copy with MSampler's
// reaper.
SharedSourceList makeSharedSourceList(SourceList sources);
SharedEditList makeSharedEditList(EditList list);

// The longest source as recorded, in frames.
FrameCount getLongestLength(const SourceList& sources) noexcept;

// How long playback runs: to the end of the edit for the sources that follow
// it, to the end of the recording for the others, and for every source when
// there is no edit.
FrameCount getPlaybackLength(const SourceList& sources,
                             const EditList* edit) noexcept;

// Plays every source from one shared position, each through its own channel
// (gain, mute, solo), summed into the output. Sources that follow the edit all
// play through the same edit list, so they stay phase-coherent; the others play
// their recording at its own positions. The sources must already run at the
// device's rate: nothing is resampled.
//
// Starting, stopping and jumping fade the output out and back in over
// transportFadeSeconds, sample accurately, so none of them clicks. A stop or a
// jump while playing takes effect once its fade-out has played. A new edit list
// while playing crossfades in from the old one over editCrossfadeSeconds.
//
// Two threads. One control thread (the message thread) calls the public
// non-audio members, which return at once. Channel settings are published as
// the latest value per channel; every other call queues a command. When the
// queue is full the command waits until the next call or sendPendingCommands()
// finds room, replacing any waiting command of its kind (sources, edit list,
// position, play or stop): the latest of each always arrives, in order, and the
// wait stays bounded however long the audio thread is away. The audio thread calls
// process() or render(), which applies the queued commands at the start of the
// block and never allocates, locks or frees. The transport state the audio
// thread last rendered is readable from any thread.
//
// prepare(), reset() and the destructor follow Processor's rules: never while
// process() can run.
class MultitrackPlayer final : public MS::Processor
{
public:
    static constexpr int maxChannels = 256;
    static constexpr int commandQueueSize = 1024;
    static constexpr int renderChunkSize = 256;
    static constexpr float gainRampSeconds = 0.02f;
    static constexpr double transportFadeSeconds = 0.005;
    static constexpr double editCrossfadeSeconds = 0.01;

    MultitrackPlayer();

    MS::BusLayout getBusLayout() const override
    {
        return MS::BusLayout::stereoOut();
    }

    void prepare(const MS::ProcessSpec& spec) override;
    void reset() noexcept override;
    void process(MS::ProcessContext& context) noexcept override;

    // Audio thread: applies the queued commands, then overwrites the output with
    // the mix, advancing the position while playing. Playback stops at the
    // playback length.
    void render(MS::Buffer& output) noexcept;

    // --- Control thread ------------------------------------------------------

    // Replaces every source at once. Channels past maxChannels are not played.
    void setSources(SharedSourceList sources);

    // The edit the sources that follow it play through; null plays them as
    // recorded.
    void setEditList(SharedEditList editList);

    // Ignored for a channel outside [0, maxChannels).
    void setChannelSettings(int channel, const ChannelSettings& settings) noexcept;

    // Starts from the current position, or from the start once at the end.
    void play();
    void stop();
    void setPosition(FrameCount position);

    // Queues the commands that waited for room, as far as there is room now.
    // AudioEngine calls it on a timer.
    void sendPendingCommands();
    int getNumPendingCommands() const noexcept { return pendingCommands.size(); }

    // --- Any thread ----------------------------------------------------------

    bool isPlaying() const noexcept;

    // While a jump fades out, already the position it jumps to.
    FrameCount getPosition() const noexcept;
    FrameCount getLength() const noexcept;

private:
    enum class CommandType : std::uint8_t
    {
        SetSources,
        SetEditList,
        Play,
        Stop,
        SetPosition
    };

    // The queue moves a command out when it is popped, so a slot keeps no
    // reference to a list once the audio thread has taken it.
    struct Command
    {
        CommandType type = CommandType::Stop;
        SharedSourceList sources;
        SharedEditList editList;
        FrameCount position = 0;
    };

    using AtomicChannelSettings = std::atomic<ChannelSettings>;
    static_assert(AtomicChannelSettings::is_always_lock_free);

    using Scratch = Array<float, renderChunkSize>;

    void push(const Command& command);
    void addPending(const Command& command);
    static bool isSameKind(const Command& a, const Command& b) noexcept;

    void applyCommands() noexcept;
    void apply(Command& command) noexcept;
    void changeEditList(SharedEditList newList) noexcept;
    void updateLength() noexcept;

    void startPlaying() noexcept;
    void resumePlaying() noexcept;
    void requestStop() noexcept;
    void requestPosition(FrameCount newPosition) noexcept;
    void finishFadeOut() noexcept;
    void stopNow() noexcept;

    int getFramesToRender(int framesLeftInBlock) const noexcept;
    void renderFrames(MS::Buffer& output, int offset, int numFrames) noexcept;
    void renderSource(const PlayerSource& source,
                      Span<const float> gains,
                      MS::Buffer& output,
                      int offset) noexcept;
    void readSource(const PlayerSource& source,
                    SourceReader& reader,
                    int channel,
                    Span<float> destination) noexcept;
    void advancePosition(int numFrames) noexcept;
    void endEditCrossfade() noexcept;

    ChannelSettings getChannelSettings(int channel) const noexcept;
    int getNumActiveChannels() const noexcept;
    bool isAnyActiveChannelSoloed() const noexcept;

    MS::SPSCQueue<Command, commandQueueSize> commands;
    Array<AtomicChannelSettings, maxChannels> channelSettings;

    // Control side.
    Vector<Command> pendingCommands;

    // Audio side.
    SharedSourceList sources;
    SharedEditList editList;
    SharedEditList previousEditList;
    Vector<MS::Smoother> channelGains;
    TransportFade fade;
    Crossfade editCrossfade;
    FrameCount position = 0;
    FrameCount length = 0;
    bool playing = false;
    bool stopAfterFade = false;
    std::optional<FrameCount> positionAfterFade;

    Scratch fadeGains {};
    Scratch sourceGains {};
    Scratch sourceAudio {};
    Scratch editWeights {};
    Scratch previousEditAudio {};

    // Published by the audio thread after every block.
    std::atomic<FrameCount> publishedPosition {0};
    std::atomic<FrameCount> publishedLength {0};
    std::atomic<bool> publishedPlaying {false};
};
} // namespace EDrums
