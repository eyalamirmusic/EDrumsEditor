#include "Session.h"

namespace EDrums
{
Session::Session(AudioOutput outputToUse)
    : output(outputToUse)
{
}

Vector<std::string> Session::importWavs(Span<const FilePath> files, TrackKind kind)
{
    auto numDrumTracksBefore = project.getNumTracks(TrackKind::Drum);
    auto errors = project.importWavs(files, kind);

    restartEditIfDrumsChanged(numDrumTracksBefore);
    startAudioIfNeeded();
    updatePlayer();

    return errors;
}

void Session::setTrackMix(int index, const ChannelSettings& mix)
{
    project.setTrackMix(index, mix);
    getPlayer().setChannelSettings(index, mix);
}

void Session::setTempoMap(TempoMap tempoMap)
{
    project.setTempoMap(std::move(tempoMap));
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

FrameCount Session::getLength() const
{
    return getPlaybackLength(project.getSources(), &getEditList());
}

bool Session::applyEdit(EditList list, std::string description)
{
    auto& current = getEditList();

    if (!isValid(list) || list.getSourceLength() != current.getSourceLength()
        || list == current)
        return false;

    edits.push(std::move(list), std::move(description));
    sendEditToPlayer();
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
    return true;
}

bool Session::redo()
{
    if (!edits.redo())
        return false;

    sendEditToPlayer();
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
    getPlayer().setEditList(makeSharedEditList(getEditList()));
}

void Session::startAudioIfNeeded()
{
    auto projectRate = project.getSampleRate();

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
