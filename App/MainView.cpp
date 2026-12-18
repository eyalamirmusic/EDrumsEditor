#include "MainView.h"

namespace EDrums::App
{
constexpr auto margin = 12.f;
constexpr auto gap = 8.f;
constexpr auto dropZoneHeight = 56.f;

namespace
{
Vector<FilePath> toFilePaths(const Vector<std::string>& files)
{
    auto paths = Vector<FilePath>();

    for (auto& file: files)
        paths.add(FilePath(file));

    return paths;
}
} // namespace

void showImportErrors(const Vector<std::string>& errors)
{
    if (errors.empty())
        return;

    Apps::showAlert({.title = "Some files were not imported",
                     .message = Strings::join(errors, "\n\n"),
                     .icon = Apps::AlertIcon::warning});
}

MainView::MainView(Session& sessionToUse)
    : session(sessionToUse)
{
    drumDrop.onFilesChosen = [this](const Vector<std::string>& files)
    { importFiles(files, TrackKind::Drum); };

    guideDrop.onFilesChosen = [this](const Vector<std::string>& files)
    { importFiles(files, TrackKind::Guide); };

    trackList.onMixChange = [this](int trackIndex, const ChannelSettings& mix)
    { session.setTrackMix(trackIndex, mix); };

    tracksPanel.setContent(trackList);
    setWantsKeyboardFocus(true);

    addChildren({transport, drumDrop, guideDrop, tracksPanel});
}

void MainView::refresh()
{
    transport.refresh();
}

void MainView::importFiles(const Vector<std::string>& files, TrackKind kind)
{
    auto paths = toFilePaths(files);
    auto errors = session.importWavs(paths, kind);

    showTracks();
    refresh();
    showImportErrors(errors);
}

void MainView::showTracks()
{
    trackList.setTracks(session.getProject().getTracks());
    resized();
}

void MainView::paint(UI::Graphics& g)
{
    g.fillAll(getHostTheme().get(UI::ThemeKeys::background));
}

void MainView::resized()
{
    auto area = getLocalBounds().inset(margin);

    transport.setBounds(area.removeFromTop(TransportBar::preferredHeight));
    area.removeFromTop(gap);

    auto dropRow = area.removeFromTop(dropZoneHeight);
    auto dropWidth = (dropRow.w - gap) / 2.f;
    drumDrop.setBounds(dropRow.removeFromLeft(dropWidth));
    guideDrop.setBounds(dropRow.removeFromRight(dropWidth));
    area.removeFromTop(gap);

    tracksPanel.setBounds(area);
    trackList.setBounds({0.f, 0.f, area.w, trackList.getPreferredHeight()});
}

bool MainView::keyDown(const UI::KeyEvent& event)
{
    if (event.keyCode != UI::KeyCode::Space)
        return false;

    session.togglePlayback();
    refresh();
    return true;
}
} // namespace EDrums::App
