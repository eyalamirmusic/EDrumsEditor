#pragma once

#include "AppDialogs.h"
#include "DropZone.h"
#include "LaunchFiles.h"
#include "ProgressPanel.h"
#include "QuantizePanel.h"
#include "TempoBar.h"
#include "TimelineView.h"
#include "TransportBar.h"

namespace EDrums::App
{
// The editor window's content: the transport and the tempo settings on top, a
// drop zone each for drum and guide WAVs, the groove controls and the timeline.
// Refused imports are reported in an alert.
//
// Runs the File menu: new, open and save projects, asking before unsaved
// changes are lost, and exports stems in the background with their progress
// shown beside the transport. Detects hits and quantizes them, each an undo
// step, with the timeline previewing what quantize would do when asked.
class MainView final : public UI::Component
{
public:
    explicit MainView(Session& sessionToUse);

    // Opens the project, or imports the files, named when the app was launched.
    void openLaunchFiles(const LaunchFiles& files);

    // Shows the session's current transport state and the window title. Called
    // on a timer.
    void refresh();

    TimelineView& getTimeline() noexcept { return timeline; }

    // The window title: the project's name, marked while it has unsaved changes.
    std::string getTitle() const;
    std::function<void(const std::string&)> onTitleChange =
        [](const std::string&) {};

    // The File menu's commands.
    void newProject();
    void openProject();
    void saveProject(std::function<void()> afterSaving = [] {});
    void saveProjectAs(std::function<void()> afterSaving = [] {});
    void exportStems();
    bool canExportStems() const noexcept;

    // Whether the app may quit now. With unsaved changes it may not: the user
    // is asked, and the app quits once they are saved or discarded.
    bool allowQuit();

    // The edit commands, each an undo step in the session. Deleting removes the
    // selected hit, or else the selected segment.
    void splitAtPlayhead();
    void deleteSelection();
    void detectHits();
    bool canDetectHits() const noexcept;
    void quantize();
    bool canQuantize() const noexcept { return !session.getHits().empty(); }
    void undo();
    void redo();
    bool canUndo() const noexcept { return session.canUndo(); }
    bool canRedo() const noexcept { return session.canRedo(); }

    void paint(UI::Graphics& g) override;
    void resized() override;
    bool keyDown(const UI::KeyEvent& event) override;

private:
    void wireControls();
    void wireTimeline();
    void wireGroove();
    void wireExporter();
    void importFiles(const Vector<std::string>& files, TrackKind kind);
    void importPaths(const Vector<FilePath>& paths, TrackKind kind);
    void changeTempoMap(const TempoMap& tempoMap,
                        const std::optional<FilePath>& midiFile);
    void changeGridSettings(const GridSettings& grid);
    void changeQuantizeSettings(const QuantizeSettings& settings);
    void showQuantizePreview();
    void seek(FrameCount position);

    void whenChangesAreSafe(std::function<void()> action);
    void loadProject(const FilePath& file);
    void writeProject(const FilePath& file,
                      const std::function<void()>& afterSaving);
    void startExport(const FilePath& folder);

    void showProject();
    void showTracks();
    void showGrooveSettings();
    void showEdit();
    void editIf(bool changed);
    void updateTitle();

    Session& session;

    TransportBar transport {session};
    ProgressPanel progress;
    TempoBar tempoBar;
    DropZone drumDrop {"Drop drum WAVs here, or click to choose"};
    DropZone guideDrop {"Drop guide WAVs here, or click to choose"};
    QuantizePanel groove;
    TimelineView timeline;

    AsyncStemExporter exporter;
    FilePath exportFolder;
    std::string shownTitle;
};
} // namespace EDrums::App
