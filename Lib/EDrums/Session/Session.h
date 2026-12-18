#pragma once

#include <EDrums/Document/Document.h>
#include <EDrums/Export/Export.h>

namespace EDrums
{
// Where a Session's player plays: through the default output device, or nowhere,
// leaving it to the caller to render (tests, offline rendering).
enum class AudioOutput
{
    Device,
    None
};

// What opening a project file came to.
struct OpenResult
{
    bool succeeded() const noexcept { return error.empty(); }

    // Why the file was not opened; the session is left as it was.
    std::string error;

    // What did not load as it was saved; the project opened without it.
    Vector<std::string> problems;
};

// One open project, the drum group's edit and the audio engine playing them.
// Imports files, keeps the player's sources, channels and edit list in step
// with the project, opens the audio device at the project's sample rate once it
// has one, and runs the transport.
//
// The edit is one EditList every drum track shares, kept in an undo history:
// every change is a step undo can take back, and the player plays the current
// list from its next block. Importing drum tracks starts the edit and its
// history again, with one segment covering the longest drum track, and so does
// opening a project.
//
// Every change to the project or the edit marks the session as having unsaved
// changes, until it is saved or another project is opened.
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
    const Vector<Hit>& getHits() const noexcept { return hits; }

    void setTrackMix(int index, const ChannelSettings& mix);
    void setTrackName(int index, std::string name);
    void setTrackRole(int index, DrumRole role);
    void setTrackOnsetSettings(int index, const OnsetSettings& settings);
    void setTempoMap(TempoMap tempoMap, std::optional<FilePath> midiFile = {});
    void setGridSettings(const GridSettings& settings);
    void setQuantizeSettings(const QuantizeSettings& settings);

    // --- Project file --------------------------------------------------------

    // Closes the project for an empty, untitled one.
    void newProject();

    // Makes an already loaded project the open one, with its edit as the start
    // of a new undo history, the transport stopped at the start and no unsaved
    // changes. `file` is where it was loaded from, if anywhere.
    void open(LoadedProject loaded, std::optional<FilePath> file = {});

    // Reads the project file and opens what loadProject rebuilds from it.
    OpenResult loadProject(const FilePath& file);

    // Writes the project, its edit and hits to the file, which becomes the
    // project's file once written.
    SaveResult saveProject(const FilePath& file);

    // Where the project was last loaded from or saved to; nothing while
    // untitled.
    const std::optional<FilePath>& getProjectFile() const noexcept
    {
        return projectFile;
    }

    // The project file's name without its extension, or "Untitled".
    std::string getProjectName() const;

    bool hasUnsavedChanges() const noexcept { return unsavedChanges; }

    // --- Export --------------------------------------------------------------

    // Every track, the current edit and the project's rate as exportStems takes
    // them, with these options.
    StemExportRequest makeStemExportRequest(StemExportOptions options) const;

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
    void markChanged() noexcept { unsavedChanges = true; }

    AudioOutput output;
    UndoHistory<EditList> edits {EditList()};
    FrameCount length = 0;
    Vector<Hit> hits;
    std::optional<FilePath> projectFile;
    bool unsavedChanges = false;

    // In this order, so the engine stops before the tracks it plays go.
    Project project;
    AudioEngine engine;
    std::string audioProblem;
};
} // namespace EDrums
