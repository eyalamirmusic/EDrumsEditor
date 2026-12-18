#include "MainView.h"

namespace EDrums::App
{
constexpr auto margin = 12.f;
constexpr auto gap = 8.f;
constexpr auto dropZoneHeight = 44.f;
constexpr auto progressWidth = 320.f;
constexpr auto appName = "EDrums Editor";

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

MainView::MainView(Session& sessionToUse)
    : session(sessionToUse)
{
    wireControls();
    wireExporter();
    setWantsKeyboardFocus(true);

    addChildren({transport, progress, tempoBar, drumDrop, guideDrop, timeline});
}

void MainView::wireControls()
{
    drumDrop.onFilesChosen = [this](const Vector<std::string>& files)
    { importFiles(files, TrackKind::Drum); };

    guideDrop.onFilesChosen = [this](const Vector<std::string>& files)
    { importFiles(files, TrackKind::Guide); };

    tempoBar.onTempoMapChange =
        [this](const TempoMap& tempoMap, const std::optional<FilePath>& midiFile)
    { changeTempoMap(tempoMap, midiFile); };

    tempoBar.onDivisionChange = [this](GridDivision division)
    { changeDivision(division); };

    timeline.onSeek = [this](FrameCount position) { seek(position); };
    timeline.onSplit = [this](FrameCount position)
    { editIf(session.splitAt(position)); };
    timeline.onEdit = [this](const EditList& edit, const std::string& description)
    { editIf(session.applyEdit(edit, description)); };

    timeline.onMixChange = [this](int trackIndex, const ChannelSettings& mix)
    { session.setTrackMix(trackIndex, mix); };
}

void MainView::wireExporter()
{
    exporter.onProgress = [this](double fraction)
    { progress.setProgress(fraction); };

    exporter.onFinished = [this](const Vector<StemResult>& results)
    {
        progress.finish();
        showExportResults(results, exportFolder);
    };
}

void MainView::openLaunchFiles(const LaunchFiles& files)
{
    if (files.project)
    {
        loadProject(*files.project);
        return;
    }

    importPaths(files.drums, TrackKind::Drum);
    importPaths(files.guides, TrackKind::Guide);

    if (files.tempoMidi)
        tempoBar.importMidiFile(*files.tempoMidi);
}

void MainView::refresh()
{
    transport.refresh();
    timeline.setPlayhead(session.getPosition(), session.isPlaying());
    updateTitle();
}

std::string MainView::getTitle() const
{
    auto marker = session.hasUnsavedChanges() ? "*" : "";
    return Strings::format("{}{} - {}", session.getProjectName(), marker, appName);
}

void MainView::updateTitle()
{
    auto title = getTitle();

    if (title == shownTitle)
        return;

    shownTitle = title;
    onTitleChange(title);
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
    showProblems("Some files were not imported", errors);
}

void MainView::changeTempoMap(const TempoMap& tempoMap,
                              const std::optional<FilePath>& midiFile)
{
    session.setTempoMap(tempoMap, midiFile);
    timeline.setTempoMap(tempoMap);
}

void MainView::changeDivision(GridDivision division)
{
    auto grid = session.getProject().getGridSettings();
    grid.division = division;

    session.setGridSettings(grid);
    timeline.setDivision(division);
}

void MainView::seek(FrameCount position)
{
    session.setPosition(clampPosition(position, session.getLength()));
    refresh();
}

void MainView::whenChangesAreSafe(std::function<void()> action)
{
    if (!session.hasUnsavedChanges())
    {
        action();
        return;
    }

    askAboutUnsavedChanges(session.getProjectName(),
                           [this, action](UnsavedChangesChoice choice)
                           {
                               if (choice == UnsavedChangesChoice::Save)
                                   saveProject(action);
                               else if (choice == UnsavedChangesChoice::Discard)
                                   action();
                           });
}

bool MainView::allowQuit()
{
    if (!session.hasUnsavedChanges() || Apps::isSystemPoweringOff())
        return true;

    whenChangesAreSafe([] { Apps::quit(); });
    return false;
}

void MainView::newProject()
{
    whenChangesAreSafe(
        [this]
        {
            session.newProject();
            showProject();
        });
}

void MainView::openProject()
{
    whenChangesAreSafe(
        [this]
        {
            chooseProjectToOpen([this](const FilePath& file) { loadProject(file); });
        });
}

void MainView::loadProject(const FilePath& file)
{
    auto result = session.loadProject(file);

    if (!result.succeeded())
    {
        showError("The project was not opened", result.error);
        return;
    }

    showProject();
    showProblems("Some of the project could not be restored", result.problems);
}

void MainView::saveProject(std::function<void()> afterSaving)
{
    if (auto& file = session.getProjectFile())
        writeProject(*file, afterSaving);
    else
        saveProjectAs(std::move(afterSaving));
}

void MainView::saveProjectAs(std::function<void()> afterSaving)
{
    chooseProjectToSave(session.getProjectName(),
                        [this, afterSaving](const FilePath& file)
                        { writeProject(file, afterSaving); });
}

void MainView::writeProject(const FilePath& file,
                            const std::function<void()>& afterSaving)
{
    auto result = session.saveProject(file);

    if (!result.succeeded())
    {
        showError("The project was not saved", result.error);
        return;
    }

    updateTitle();
    afterSaving();
}

bool MainView::canExportStems() const noexcept
{
    return session.getProject().getNumTracks(TrackKind::Drum) > 0
           && !exporter.isExporting();
}

void MainView::exportStems()
{
    if (canExportStems())
        chooseStemFolder([this](const FilePath& folder) { startExport(folder); });
}

void MainView::startExport(const FilePath& folder)
{
    exportFolder = folder;
    progress.start("Exporting stems",
                   [this]
                   {
                       exporter.cancel();
                       progress.finish();
                   });
    exporter.start(session.makeStemExportRequest({.folder = folder}));
}

void MainView::showProject()
{
    auto& project = session.getProject();

    tempoBar.showTempoMap(project.getTempoMap(), project.getTempoMidiFile());
    tempoBar.showDivision(project.getGridSettings().division);
    timeline.setTempoMap(project.getTempoMap());
    timeline.setDivision(project.getGridSettings().division);

    showTracks();
    timeline.zoomToFit();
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

    auto transportRow = area.removeFromTop(TransportBar::preferredHeight);
    transport.setBounds(transportRow);
    progress.setBounds(transportRow.fromRight(progressWidth));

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
