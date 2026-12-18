#pragma once

#include "DropZone.h"
#include "TrackList.h"
#include "TransportBar.h"

namespace EDrums::App
{
// The editor window's content: the transport on top, a drop zone each for drum
// and guide WAVs, and the track list. Refused imports are reported in an alert.
class MainView final : public UI::Component
{
public:
    explicit MainView(Session& sessionToUse);

    // Shows the session's current transport state. Called on a timer.
    void refresh();

    void paint(UI::Graphics& g) override;
    void resized() override;
    bool keyDown(const UI::KeyEvent& event) override;

private:
    void importFiles(const Vector<std::string>& files, TrackKind kind);
    void showTracks();

    Session& session;

    TransportBar transport {session};
    DropZone drumDrop {"Drop drum WAVs here, or click to choose"};
    DropZone guideDrop {"Drop guide WAVs here, or click to choose"};
    TrackList trackList;
    UI::ScrollPanel tracksPanel;
};

// Tells the user which files were not imported, and why.
void showImportErrors(const Vector<std::string>& errors);
} // namespace EDrums::App
