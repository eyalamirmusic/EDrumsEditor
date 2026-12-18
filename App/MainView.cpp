#include "MainView.h"

namespace EDrums::App
{
constexpr auto margin = 12.f;
constexpr auto gap = 8.f;
constexpr auto dropZoneHeight = 44.f;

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
    wireControls();
    setWantsKeyboardFocus(true);

    addChildren({transport, tempoBar, drumDrop, guideDrop, timeline});
}

void MainView::wireControls()
{
    drumDrop.onFilesChosen = [this](const Vector<std::string>& files)
    { importFiles(files, TrackKind::Drum); };

    guideDrop.onFilesChosen = [this](const Vector<std::string>& files)
    { importFiles(files, TrackKind::Guide); };

    tempoBar.onTempoMapChange = [this](const TempoMap& tempoMap)
    { changeTempoMap(tempoMap); };

    tempoBar.onDivisionChange = [this](GridDivision division)
    { timeline.setDivision(division); };

    timeline.onSeek = [this](FrameCount position) { seek(position); };
    timeline.onSplit = [this](FrameCount position)
    { editIf(session.splitAt(position)); };
    timeline.onEdit = [this](const EditList& edit, const std::string& description)
    { editIf(session.applyEdit(edit, description)); };

    timeline.onMixChange = [this](int trackIndex, const ChannelSettings& mix)
    { session.setTrackMix(trackIndex, mix); };
}

void MainView::openLaunchFiles(const LaunchFiles& files)
{
    importPaths(files.drums, TrackKind::Drum);
    importPaths(files.guides, TrackKind::Guide);

    if (files.tempoMidi)
        tempoBar.importMidiFile(*files.tempoMidi);
}

void MainView::refresh()
{
    transport.refresh();
    timeline.setPlayhead(session.getPosition(), session.isPlaying());
}

void MainView::importFiles(const Vector<std::string>& files, TrackKind kind)
{
    importPaths(toFilePaths(files), kind);
}

void MainView::importPaths(const Vector<FilePath>& paths, TrackKind kind)
{
    if (paths.empty())
        return;

    auto errors = session.importWavs(paths, kind);

    showTracks();
    refresh();
    showImportErrors(errors);
}

void MainView::changeTempoMap(const TempoMap& tempoMap)
{
    session.setTempoMap(tempoMap);
    timeline.setTempoMap(tempoMap);
}

void MainView::seek(FrameCount position)
{
    session.setPosition(clampPosition(position, session.getLength()));
    refresh();
}

void MainView::showTracks()
{
    auto& project = session.getProject();

    timeline.setTracks(project.getTracks(),
                       session.getLength(),
                       project.getSampleRate().value_or(0.0));
    showEdit();
}

void MainView::showEdit()
{
    timeline.setEdit(session.getEditList(), session.getLength());
}

void MainView::editIf(bool changed)
{
    if (changed)
        showEdit();
}

void MainView::splitAtPlayhead()
{
    editIf(session.splitAtPlayhead());
}

void MainView::deleteSelectedSegment()
{
    editIf(session.removeSegment(timeline.getSelectedSegment()));
}

void MainView::undo()
{
    editIf(session.undo());
}

void MainView::redo()
{
    editIf(session.redo());
}

void MainView::paint(UI::Graphics& g)
{
    g.fillAll(getHostTheme().get(UI::ThemeKeys::background));
}

void MainView::resized()
{
    auto area = getLocalBounds().inset(margin);

    transport.setBounds(area.removeFromTop(TransportBar::preferredHeight));
    tempoBar.setBounds(area.removeFromTop(TempoBar::preferredHeight));
    area.removeFromTop(gap);

    auto dropRow = area.removeFromTop(dropZoneHeight);
    auto dropWidth = (dropRow.w - gap) / 2.f;
    drumDrop.setBounds(dropRow.removeFromLeft(dropWidth));
    guideDrop.setBounds(dropRow.removeFromRight(dropWidth));
    area.removeFromTop(gap);

    timeline.setBounds(area);
}

bool MainView::keyDown(const UI::KeyEvent& event)
{
    if (event.modifiers.command)
        return false;

    switch (event.keyCode)
    {
        case UI::KeyCode::Space:
            session.togglePlayback();
            refresh();
            return true;
        case UI::KeyCode::S:
            splitAtPlayhead();
            return true;
        case UI::KeyCode::Delete:
        case UI::KeyCode::ForwardDelete:
            deleteSelectedSegment();
            return true;
        default:
            return timeline.keyDown(event);
    }
}
} // namespace EDrums::App
