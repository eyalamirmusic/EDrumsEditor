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
// The edit is a DrumEdit, the EditList every drum track shares and the hits in
// its HitMap, kept in one undo history: every change to either is a step undo
// can take back, and the player plays the current list from its next block.
// Importing drum tracks starts the edit and its history again, with one segment
// covering the longest drum track and no hits, and so does opening a project.
//
// Hits are detected in the background on the drum tracks, with each track's
// role and onset settings from the project; a finished detection is an undo
// step. Changing a track's onset settings finds that track's onsets again, and
// changing a role or the hit settings regroups, once hits have been detected.
// Track settings themselves, like the mix, are not undone.
//
// Every change to the project or the edit marks the session as having unsaved
// changes, until it is saved or another project is opened.
//
// Message thread only; its callbacks run there too.
class Session
{
public:
    explicit Session(AudioOutput output = AudioOutput::Device);

    // Project::importWavs, then the player is given the new tracks. The reasons
    // for every refusal, in order.
    Vector<std::string> importWavs(Span<const FilePath> files, TrackKind kind);

    const Project& getProject() const noexcept { return project; }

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
    // changes. Hits are detected again when they had been, without an undo
    // step. `file` is where it was loaded from, if anywhere.
    void open(LoadedProject loaded, std::optional<FilePath> file = {});

    // Reads the project file and opens what loadProject rebuilds from it.
    OpenResult loadProject(const FilePath& file);

    // Writes the project, its edit and the edits to its hits to the file, which
    // becomes the project's file once written.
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

    const DrumEdit& getDrumEdit() const noexcept { return history.getCurrent(); }
    const EditList& getEditList() const noexcept { return getDrumEdit().edit; }

    // Makes the list the current edit, as one undo step with this description:
    // the way in for whole-list edits. False, changing nothing, when the list
    // is not valid, is for another source length or is the current one already.
    bool applyEdit(EditList list, std::string description);

    // EditList's edits, each one undo step. False when it changed nothing.
    bool splitAt(FrameCount timelineFrame);
    bool splitAtPlayhead();
    bool moveSegments(Span<const int> indices, FrameCount offset);
    bool setSegmentFades(int index, FrameCount fadeIn, FrameCount fadeOut);
    bool removeSegment(int index);

    bool undo();
    bool redo();
    bool canUndo() const noexcept { return history.canUndo(); }
    bool canRedo() const noexcept { return history.canRedo(); }

    // What undo() or redo() would change; empty when there is nothing to.
    std::string getUndoDescription() const { return history.getUndoDescription(); }
    std::string getRedoDescription() const { return history.getRedoDescription(); }

    // --- Hits ----------------------------------------------------------------

    const HitMap& getHitMap() const noexcept { return getDrumEdit().hits; }

    // Sorted by position, in source frames.
    const Vector<Hit>& getHits() const noexcept { return getHitMap().getHits(); }

    // Detects the drum tracks' hits on the thread pool, abandoning any
    // detection in flight. Its progress and the finished hits are reported
    // through the callbacks below.
    void detectHits();
    void cancelHitDetection();
    bool isDetectingHits() const noexcept { return analyser.isBusy(); }

    // How onsets group into hits; regroups at once, as one undo step.
    void setHitSettings(const HitSettings& settings);

    // The user's hit edits, each one undo step; indices are into getHits().
    // False, changing nothing, for an index out of range.
    bool addHit(FrameCount sourcePosition);
    bool removeHit(int index);
    bool nudgeHit(int index, FrameCount offset);
    bool setTriggerTrack(int index, int track);

    std::function<void(double fraction)> onHitDetectionProgress = [](double) {};

    // A detection finished and its hits are current.
    std::function<void()> onHitsDetected = [] {};

    // --- Quantize ------------------------------------------------------------

    // Quantize starts from the edit as it was before quantizing, while the
    // current one is a quantize's result: its filled tails play some audio
    // twice, so a hit no longer plays in one place. Quantizing again, with new
    // settings, replaces the result instead of quantizing it.
    const EditList& getEditToQuantize() const noexcept;
    bool isQuantized() const noexcept
    {
        return getDrumEdit().unquantizedEdit.has_value();
    }

    // Where quantize would move each hit getEditToQuantize() plays, at the
    // project's grid and quantize settings; empty before there is a sample rate.
    Vector<HitQuantizePreview> previewQuantize() const;

    // Moves the hits toward the grid as one undo step, keeping what quantize
    // warned about with it. False when there are no hits or nothing changed.
    bool quantize();

    const Vector<QuantizeWarning>& getQuantizeWarnings() const noexcept
    {
        return getDrumEdit().quantizeWarnings;
    }

    // --- Audio ---------------------------------------------------------------

    // Why the device is not playing at the project's rate, or empty when it is
    // (or when there is no project rate yet).
    const std::string& getAudioProblem() const noexcept { return audioProblem; }

    // The player, for rendering it directly with AudioOutput::None.
    MultitrackPlayer& getPlayer() noexcept { return engine.getPlayer(); }

private:
    template <typename Change>
    bool changeEdit(std::string description, Change&& change);

    template <typename Change>
    void changeHits(std::string description, Change&& change);

    template <typename Step>
    bool stepThroughHistory(Step&& step);

    bool canReplaceEdit(const EditList& list) const noexcept;
    void commit(DrumEdit drumEdit, std::string description);
    void restartHistory(DrumEdit start);
    void restartEditIfDrumsChanged(int numDrumTracksBefore);
    void updatePlayer();
    void sendEditToPlayer();
    void startAudioIfNeeded();
    std::string describeAudioProblem(MS::Error error) const;
    void markChanged() noexcept { unsavedChanges = true; }

    void wireAnalyser();
    bool haveDetectedHits() const noexcept;
    bool isValidHitIndex(int index) const noexcept;
    TrackToAnalyse getTrackToAnalyse(int track) const;
    void takeAnalysis(const TransientAnalysis& analysis);
    void takeTrackOnsets(int track, const Vector<Onset>& onsets);

    AudioOutput output;
    UndoHistory<DrumEdit> history {DrumEdit()};
    FrameCount length = 0;
    std::optional<FilePath> projectFile;
    bool unsavedChanges = false;

    // True from opening a project until anything else changes the edit: a
    // detection then restores what was saved, and is no undo step.
    bool isRestoringHits = false;

    // In this order, so the engine stops before the tracks it plays go.
    Project project;
    AudioEngine engine;
    std::string audioProblem;

    AsyncTransientAnalyser analyser;
};
} // namespace EDrums
