#include "Session.h"

namespace EDrums
{
constexpr auto untitledProjectName = "Untitled";

namespace
{
StemSource toStemSource(const Track& track)
{
    return {.name = track.name,
            .audio = track.audio,
            .originalFile = track.file,
            .mix = track.mix,
            .isGuide = track.kind == TrackKind::Guide};
}
} // namespace

Session::Session(AudioOutput outputToUse)
    : output(outputToUse)
{
}

Vector<std::string> Session::importWavs(Span<const FilePath> files, TrackKind kind)
{
    auto numTracksBefore = project.getNumTracks();
    auto numDrumTracksBefore = project.getNumTracks(TrackKind::Drum);
    auto errors = project.importWavs(files, kind);

    if (project.getNumTracks() == numTracksBefore)
        return errors;

    restartEditIfDrumsChanged(numDrumTracksBefore);
    startAudioIfNeeded();
    updatePlayer();
    markChanged();

    return errors;
}

void Session::setTrackMix(int index, const ChannelSettings& mix)
{
    project.setTrackMix(index, mix);
    getPlayer().setChannelSettings(index, mix);
    markChanged();
}

void Session::setTrackName(int index, std::string name)
{
    project.setTrackName(index, std::move(name));
    markChanged();
}

void Session::setTrackRole(int index, DrumRole role)
{
    project.setTrackRole(index, role);
    markChanged();
}

void Session::setTrackOnsetSettings(int index, const OnsetSettings& settings)
{
    project.setTrackOnsetSettings(index, settings);
    markChanged();
}

void Session::setTempoMap(TempoMap tempoMap, std::optional<FilePath> midiFile)
{
    project.setTempoMap(std::move(tempoMap), std::move(midiFile));
    markChanged();
}

void Session::setGridSettings(const GridSettings& settings)
{
    project.setGridSettings(settings);
    markChanged();
}

void Session::setQuantizeSettings(const QuantizeSettings& settings)
{
    project.setQuantizeSettings(settings);
    markChanged();
}

void Session::newProject()
{
    open({});
}

void Session::open(LoadedProject loaded, std::optional<FilePath> file)
{
    stop();

    project = std::move(loaded.project);
    hits = std::move(loaded.hits);
    edits.reset(std::move(loaded.edit));
    projectFile = std::move(file);
    unsavedChanges = false;

    startAudioIfNeeded();
    updatePlayer();
    returnToStart();
}

OpenResult Session::loadProject(const FilePath& file)
{
    auto read = loadProjectFile(file);

    if (!read.succeeded())
        return {.error = read.error};

    auto loaded = EDrums::loadProject(read.document, file);
    auto problems = loaded.problems;

    open(std::move(loaded), file);
    return {.problems = std::move(problems)};
}

SaveResult Session::saveProject(const FilePath& file)
{
    auto document = toDocument(project, getEditList(), hits, file);
    auto result = saveProjectFile(document, file);

    if (result.succeeded())
    {
        projectFile = file;
        unsavedChanges = false;
    }

    return result;
}

std::string Session::getProjectName() const
{
    return projectFile ? projectFile->stem() : untitledProjectName;
}

StemExportRequest Session::makeStemExportRequest(StemExportOptions options) const
{
    return {.sources = project.getTracks().transform(toStemSource),
            .edit = getEditList(),
            .sampleRate = project.getSampleRate().value_or(0.0),
            .options = std::move(options)};
}

void Session::play()
{
    getPlayer().play();
}

void Session::stop()
{
    getPlayer().stop();
}

void Session::togglePlayback()
{
    if (isPlaying())
        stop();
    else
        play();
}

void Session::returnToStart()
{
    setPosition(0);
}

void Session::setPosition(FrameCount position)
{
    getPlayer().setPosition(position);
}

bool Session::isPlaying() const noexcept
{
    return engine.getPlayer().isPlaying();
}

FrameCount Session::getPosition() const noexcept
{
    return engine.getPlayer().getPosition();
}

bool Session::applyEdit(EditList list, std::string description)
{
    auto& current = getEditList();

    if (!isValid(list) || list.getSourceLength() != current.getSourceLength()
        || list == current)
        return false;

    edits.push(std::move(list), std::move(description));
    sendEditToPlayer();
    markChanged();
    return true;
}

template <typename Change>
bool Session::changeEdit(std::string description, Change&& change)
{
    auto list = getEditList();
    change(list);
    return applyEdit(std::move(list), std::move(description));
}

bool Session::splitAt(FrameCount timelineFrame)
{
    return changeEdit("Split", [&](EditList& list) { list.split(timelineFrame); });
}

bool Session::splitAtPlayhead()
{
    return splitAt(getPosition());
}

bool Session::moveSegments(Span<const int> indices, FrameCount offset)
{
    return changeEdit("Move segments",
                      [&](EditList& list) { list.moveSegments(indices, offset); });
}

bool Session::setSegmentFades(int index, FrameCount fadeIn, FrameCount fadeOut)
{
    return changeEdit(
        "Set fades", [&](EditList& list) { list.setFades(index, fadeIn, fadeOut); });
}

bool Session::removeSegment(int index)
{
    return changeEdit("Delete segment", [&](EditList& list) { list.remove(index); });
}

bool Session::undo()
{
    if (!edits.undo())
        return false;

    sendEditToPlayer();
    markChanged();
    return true;
}

bool Session::redo()
{
    if (!edits.redo())
        return false;

    sendEditToPlayer();
    markChanged();
    return true;
}

void Session::restartEditIfDrumsChanged(int numDrumTracksBefore)
{
    if (project.getNumTracks(TrackKind::Drum) != numDrumTracksBefore)
        edits.reset(EditList(project.getLength(TrackKind::Drum)));
}

void Session::updatePlayer()
{
    auto& tracks = project.getTracks();

    getPlayer().setSources(makeSharedSourceList(project.getSources()));
    sendEditToPlayer();

    for (auto index = 0; index < tracks.size(); ++index)
        getPlayer().setChannelSettings(index, tracks[index].mix);
}

void Session::sendEditToPlayer()
{
    length = getPlaybackLength(project.getSources(), &getEditList());
    getPlayer().setEditList(makeSharedEditList(getEditList()));
}

void Session::startAudioIfNeeded()
{
    auto projectRate = project.getSampleRate();

    if (!projectRate)
        audioProblem.clear();

    if (output == AudioOutput::None || !projectRate
        || (engine.isRunning() && engine.getSampleRate() == *projectRate))
        return;

    auto error = engine.start(MS::roundSampleRate(*projectRate));
    audioProblem = describeAudioProblem(error);
}

std::string Session::describeAudioProblem(MS::Error error) const
{
    if (error != MS::Error::NoError)
        return "The audio device could not start: " + MS::getErrorMessage(error);

    auto deviceRate = engine.getSampleRate();

    if (deviceRate != *project.getSampleRate())
        return eacp::Strings::format(
            "The audio device runs at {}, not the project's {}.",
            formatSampleRate(deviceRate),
            formatSampleRate(*project.getSampleRate()));

    return {};
}
} // namespace EDrums
