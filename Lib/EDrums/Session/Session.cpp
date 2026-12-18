#include "Session.h"

namespace EDrums
{
Vector<std::string> Session::importWavs(Span<const FilePath> files, TrackKind kind)
{
    auto errors = project.importWavs(files, kind);

    startAudioIfNeeded();
    updatePlayer();

    return errors;
}

void Session::setTrackMix(int index, const ChannelSettings& mix)
{
    project.setTrackMix(index, mix);
    getPlayer().setChannelSettings(index, mix);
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
    getPlayer().setPosition(0);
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
    return project.getLength();
}

void Session::updatePlayer()
{
    auto& tracks = project.getTracks();

    getPlayer().setSources(makeSharedSourceList(project.getSources()));

    for (auto index = 0; index < tracks.size(); ++index)
        getPlayer().setChannelSettings(index, tracks[index].mix);
}

void Session::startAudioIfNeeded()
{
    auto projectRate = project.getSampleRate();

    if (!projectRate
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
