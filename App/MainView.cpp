#include "MainView.h"

namespace EDrums::App
{
constexpr auto margin = 12.f;
constexpr auto gap = 8.f;
constexpr auto dropZoneHeight = 44.f;
constexpr auto progressWidth = 320.f;
constexpr auto defaultSampleRate = 48000.0;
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
    wireTimeline();
    wireGroove();
    wireExporter();
    showGrooveSettings();
    setWantsKeyboardFocus(true);

    addChildren({transport, tempoBar, drumDrop, guideDrop, groove, timeline});
    addChildComponent(progress);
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
    {
        auto grid = session.getProject().getGridSettings();
        grid.division = division;
        changeGridSettings(grid);
    };
}

void MainView::wireTimeline()
{
    timeline.onSeek = [this](FrameCount position) { seek(position); };
    timeline.onSplit = [this](FrameCount position)
    { editIf(session.splitAt(position)); };
    timeline.onEdit = [this](const EditList& edit, const std::string& description)
    { editIf(session.applyEdit(edit, description)); };

    timeline.onAddHit = [this](FrameCount position)
    { editIf(session.addHit(position)); };
    timeline.onNudgeHit = [this](int hit, FrameCount offset)
    { editIf(session.nudgeHit(hit, offset)); };
    timeline.onSetTriggerTrack = [this](int hit, int track)
    { editIf(session.setTriggerTrack(hit, track)); };

    timeline.onMixChange = [this](int trackIndex, const ChannelSettings& mix)
    { session.setTrackMix(trackIndex, mix); };
    timeline.onRoleChange = [this](int trackIndex, DrumRole role)
    { session.setTrackRole(trackIndex, role); };
    timeline.onOnsetSettingsChange =
        [this](int trackIndex, const OnsetSettings& onsets)
    { session.setTrackOnsetSettings(trackIndex, onsets); };
}

void MainView::wireGroove()
{
    groove.onDetectHits = [this] { detectHits(); };
    groove.onCancelDetection = [this]
    {
        session.cancelHitDetection();
        groove.showDetecting(false);
        showEdit();
    };

    groove.onSnapChange = [this](bool shouldSnap)
    { timeline.setSnapToGrid(shouldSnap); };

    groove.onSettingsChange = [this](const QuantizeSettings& settings)
    { changeQuantizeSettings(settings); };

    groove.onSwingChange = [this](double swing)
    {
        auto grid = session.getProject().getGridSettings();
        grid.swing = swing;
        changeGridSettings(grid);
    };

    groove.onPreviewChange = [this](bool) { showQuantizePreview(); };
    groove.onQuantize = [this] { quantize(); };

    session.onHitDetectionProgress = [this](double fraction)
    { groove.showDetectionProgress(fraction); };

    session.onHitsDetected = [this]
    {
        groove.showDetecting(false);
        showEdit();
    };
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
    groove.showDetecting(session.isDetectingHits());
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

void MainView::changeGridSettings(const GridSettings& grid)
{
    session.setGridSettings(grid);
    timeline.setGridSettings(grid);
    showQuantizePreview();
}

void MainView::changeQuantizeSettings(const QuantizeSettings& settings)
{
    session.setQuantizeSettings(settings);
    showQuantizePreview();
}

void MainView::showQuantizePreview()
{
    if (groove.isPreviewing())
        timeline.setQuantizePreview(session.previewQuantize());
    else
        timeline.setQuantizePreview({});
}

bool MainView::canDetectHits() const noexcept
{
    return session.getProject().getNumTracks(TrackKind::Drum) > 0;
}

void MainView::detectHits()
{
    if (!canDetectHits())
        return;

    session.detectHits();
    groove.showDetecting(true);
}

void MainView::quantize()
{
    editIf(session.quantize());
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
    timeline.setGridSettings(project.getGridSettings());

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
    showGrooveSettings();
    showEdit();
}

void MainView::showGrooveSettings()
{
    auto& project = session.getProject();

    groove.showSettings(project.getQuantizeSettings(),
                        project.getGridSettings().swing,
                        project.getSampleRate().value_or(defaultSampleRate));
}

void MainView::showEdit()
{
    timeline.setEdit(session.getEditList(), session.getLength());
    timeline.setHits(session.getHits());
    timeline.setQuantizeWarnings(session.getQuantizeWarnings());
    groove.showHits(session.getHits().size(), session.getQuantizeWarnings());
    showQuantizePreview();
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

void MainView::deleteSelection()
{
    if (auto hit = timeline.getSelectedHit(); hit >= 0)
        editIf(session.removeHit(hit));
    else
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

    groove.setBounds(area.removeFromTop(QuantizePanel::preferredHeight));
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
            deleteSelection();
            return true;
        default:
            return timeline.keyDown(event);
    }
}
} // namespace EDrums::App
