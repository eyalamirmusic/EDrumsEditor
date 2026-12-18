#pragma once

#include "DropZone.h"
#include "LaunchFiles.h"
#include "TempoBar.h"
#include "TimelineView.h"
#include "TransportBar.h"

namespace EDrums::App
{
// The editor window's content: the transport and the tempo settings on top, a
// drop zone each for drum and guide WAVs, and the timeline. Refused imports are
// reported in an alert.
class MainView final : public UI::Component
{
public:
    explicit MainView(Session& sessionToUse);

    // Imports the files named when the app was launched.
    void openLaunchFiles(const LaunchFiles& files);

    // Shows the session's current transport state. Called on a timer.
    void refresh();

    TimelineView& getTimeline() noexcept { return timeline; }

    // The edit commands, each an undo step in the session.
    void splitAtPlayhead();
    void deleteSelectedSegment();
    void undo();
    void redo();
    bool canUndo() const noexcept { return session.canUndo(); }
    bool canRedo() const noexcept { return session.canRedo(); }

    void paint(UI::Graphics& g) override;
    void resized() override;
    bool keyDown(const UI::KeyEvent& event) override;

private:
    void wireControls();
    void importFiles(const Vector<std::string>& files, TrackKind kind);
    void importPaths(const Vector<FilePath>& paths, TrackKind kind);
    void changeTempoMap(const TempoMap& tempoMap);
    void seek(FrameCount position);
    void showTracks();
    void showEdit();
    void editIf(bool changed);

    Session& session;

    TransportBar transport {session};
    TempoBar tempoBar;
    DropZone drumDrop {"Drop drum WAVs here, or click to choose"};
    DropZone guideDrop {"Drop guide WAVs here, or click to choose"};
    TimelineView timeline;
};

// Tells the user which files were not imported, and why.
void showImportErrors(const Vector<std::string>& errors);
} // namespace EDrums::App
