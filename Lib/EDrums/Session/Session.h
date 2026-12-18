#pragma once

#include <EDrums/Project/Project.h>

namespace EDrums
{
// One open project and the audio engine playing it. Imports files, keeps the
// player's sources and channels in step with the project's tracks, opens the
// audio device at the project's sample rate once it has one, and runs the
// transport.
//
// Message thread only.
class Session
{
public:
    // Project::importWavs, then the player is given the new tracks. The reasons
    // for every refusal, in order.
    Vector<std::string> importWavs(Span<const FilePath> files, TrackKind kind);

    const Project& getProject() const noexcept { return project; }

    void setTrackMix(int index, const ChannelSettings& mix);

    void play();
    void stop();
    void togglePlayback();
    void returnToStart();

    bool isPlaying() const noexcept;
    FrameCount getPosition() const noexcept;
    FrameCount getLength() const;

    // Why the device is not playing at the project's rate, or empty when it is
    // (or when there is no project rate yet).
    const std::string& getAudioProblem() const noexcept { return audioProblem; }

private:
    void updatePlayer();
    void startAudioIfNeeded();
    std::string describeAudioProblem(MS::Error error) const;

    MultitrackPlayer& getPlayer() noexcept { return engine.getPlayer(); }

    // In this order, so the engine stops before the tracks it plays go.
    Project project;
    AudioEngine engine;
    std::string audioProblem;
};
} // namespace EDrums
