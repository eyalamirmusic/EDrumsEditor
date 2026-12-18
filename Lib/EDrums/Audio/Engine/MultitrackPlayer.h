#pragma once

#include "../AudioFile/AudioFile.h"
#include "../Mixing/ChannelSettings.h"

#include <MakeASound/Realtime/SPSCQueue.h>
#include <MakeASound/Realtime/Smoother.h>

#include <atomic>
#include <memory>

namespace EDrums
{
// The source audio the player reads, one entry per mixer channel. Immutable once
// published; made by makeSharedSourceList so the audio thread never frees it.
using SourceList = Vector<SourceAudio>;
using SharedSourceList = std::shared_ptr<const SourceList>;

// Message thread only: allocates and registers the list with MSampler's reaper.
SharedSourceList makeSharedSourceList(SourceList sources);

// The longest source, in frames.
FrameCount getLongestLength(const SourceList& sources) noexcept;

// Plays every source from one shared position, each through its own channel
// (gain, mute, solo), summed into the output. The sources must already run at
// the device's rate: nothing is resampled.
//
// Two threads. One control thread (the message thread) calls the public
// non-audio members; each queues a command and returns at once, false when the
// queue is full, and never allocates. The audio thread calls process() or
// render(), which applies the queued commands at the start of the block and
// never allocates, locks or frees. The transport state the audio thread last
// rendered is readable from any thread.
//
// prepare(), reset() and the destructor follow Processor's rules: never while
// process() can run.
class MultitrackPlayer final : public MS::Processor
{
public:
    static constexpr int maxChannels = 256;
    static constexpr int commandQueueSize = 1024;
    static constexpr float gainRampSeconds = 0.02f;

    MultitrackPlayer();

    MS::BusLayout getBusLayout() const override
    {
        return MS::BusLayout::stereoOut();
    }

    void prepare(const MS::ProcessSpec& spec) override;
    void reset() noexcept override;
    void process(MS::ProcessContext& context) noexcept override;

    // Audio thread: applies the queued commands, then overwrites the output with
    // the mix, advancing the position while playing. Playback stops at the end
    // of the longest source.
    void render(MS::Buffer& output) noexcept;

    // --- Control thread ------------------------------------------------------

    // Replaces every source at once. Channels past maxChannels are not played.
    bool setSources(SharedSourceList sources);
    bool setChannelSettings(int channel, const ChannelSettings& settings);

    // Starts from the current position, or from the start once at the end.
    bool play();
    bool stop();
    bool setPosition(FrameCount position);

    // --- Any thread ----------------------------------------------------------

    bool isPlaying() const noexcept;
    FrameCount getPosition() const noexcept;
    FrameCount getLength() const noexcept;

private:
    enum class CommandType : std::uint8_t
    {
        SetSources,
        SetChannelSettings,
        Play,
        Stop,
        SetPosition
    };

    // The queue moves a command out when it is popped, so a slot keeps no
    // reference to a source list once the audio thread has taken it.
    struct Command
    {
        CommandType type = CommandType::Stop;
        SharedSourceList sources;
        int channel = 0;
        ChannelSettings settings;
        FrameCount position = 0;
    };

    struct Channel
    {
        ChannelSettings settings;
        MS::Smoother gain;
    };

    bool push(Command command);

    void applyCommands() noexcept;
    void apply(Command& command) noexcept;
    void startPlaying() noexcept;
    void renderChannels(MS::Buffer& output) noexcept;
    void advancePosition(int numFrames) noexcept;
    int getNumActiveChannels() const noexcept;
    bool isAnyActiveChannelSoloed() const noexcept;

    MS::SPSCQueue<Command, commandQueueSize> commands;

    // Audio side.
    SharedSourceList sources;
    Vector<Channel> channels;
    FrameCount position = 0;
    FrameCount length = 0;
    bool playing = false;

    // Published by the audio thread after every block.
    std::atomic<FrameCount> publishedPosition {0};
    std::atomic<FrameCount> publishedLength {0};
    std::atomic<bool> publishedPlaying {false};
};
} // namespace EDrums
