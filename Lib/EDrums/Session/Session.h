#pragma once

#include <EDrums/Project/Project.h>

namespace EDrums
{
// Where a Session's player plays: through the default output device, or nowhere,
// leaving it to the caller to render (tests, offline rendering).
enum class AudioOutput
{
    Device,
    None
};

// One open project, the drum group's edit and the audio engine playing them.
// Imports files, keeps the player's sources, channels and edit list in step
// with the project, opens the audio device at the project's sample rate once it
// has one, and runs the transport.
//
// The edit is one EditList every drum track shares, kept in an undo history:
// every change is a step undo can take back, and the player plays the current
// list from its next block. Importing drum tracks starts the edit and its
// history again, with one segment covering the longest drum track.
//
// Message thread only.
class Session
{
public:
    explicit Session(AudioOutput output = AudioOutput::Device);

    // Project::importWavs, then the player is given the new tracks. The reasons
    // for every refusal, in order.
    Vector<std::string> importWavs(Span<const FilePath> files, TrackKind kind);

    const Project& getProject() const noexcept { return project; }

    void setTrackMix(int index, const ChannelSettings& mix);
    void setTempoMap(TempoMap tempoMap);

    // --- Transport -----------------------------------------------------------

    void play();
    void stop();
    void togglePlayback();
    void returnToStart();
    void setPosition(FrameCount position);

    bool isPlaying() const noexcept;
    FrameCount getPosition() const noexcept;

    // How long playback runs: the edit or the longest guide track, whichever
    // ends later. Kept up to date by every import and edit, so reading it never
    // allocates.
    FrameCount getLength() const noexcept { return length; }

    // --- Edit ----------------------------------------------------------------

    const EditList& getEditList() const noexcept { return edits.getCurrent(); }

    // Makes the list the current edit, as one undo step with this description:
    // the way in for whole-list edits such as quantize. False, changing nothing,
    // when the list is not valid, is for another source length or is the
    // current one already.
    bool applyEdit(EditList list, std::string description);

    // EditList's edits, each one undo step. False when it changed nothing.
    bool splitAt(FrameCount timelineFrame);
    bool splitAtPlayhead();
    bool moveSegments(Span<const int> indices, FrameCount offset);
    bool setSegmentFades(int index, FrameCount fadeIn, FrameCount fadeOut);
    bool removeSegment(int index);

    bool undo();
    bool redo();
    bool canUndo() const noexcept { return edits.canUndo(); }
    bool canRedo() const noexcept { return edits.canRedo(); }

    // What undo() or redo() would change; empty when there is nothing to.
    std::string getUndoDescription() const { return edits.getUndoDescription(); }
    std::string getRedoDescription() const { return edits.getRedoDescription(); }

    // --- Audio ---------------------------------------------------------------

    // Why the device is not playing at the project's rate, or empty when it is
    // (or when there is no project rate yet).
    const std::string& getAudioProblem() const noexcept { return audioProblem; }

    // The player, for rendering it directly with AudioOutput::None.
    MultitrackPlayer& getPlayer() noexcept { return engine.getPlayer(); }

private:
    template <typename Change>
    bool changeEdit(std::string description, Change&& change);

    void restartEditIfDrumsChanged(int numDrumTracksBefore);
    void updatePlayer();
    void sendEditToPlayer();
    void startAudioIfNeeded();
    std::string describeAudioProblem(MS::Error error) const;

    AudioOutput output;
    UndoHistory<EditList> edits {EditList()};
    FrameCount length = 0;

    // In this order, so the engine stops before the tracks it plays go.
    Project project;
    AudioEngine engine;
    std::string audioProblem;
};
} // namespace EDrums
