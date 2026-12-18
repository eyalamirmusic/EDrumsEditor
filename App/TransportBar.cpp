#include "TransportBar.h"

namespace EDrums::App
{
constexpr auto padding = 6.f;
constexpr auto gap = 6.f;
constexpr auto toStartWidth = 40.f;
constexpr auto playStopWidth = 72.f;
constexpr auto positionWidth = 180.f;

TransportBar::TransportBar(Session& sessionToUse)
    : session(sessionToUse)
{
    toStart.onClick = [this] { session.returnToStart(); };
    playStop.onClick = [this] { session.togglePlayback(); };
    audioStatus.setJustification(UI::Justification::Right);
    audioStatus.setThemeColour(UI::ThemeKeys::dimText);

    addChildren({toStart, playStop, position, audioStatus});
    refresh();
}

void TransportBar::refresh()
{
    playStop.setText(session.isPlaying() ? "Stop" : "Play");
    position.setText(describePosition());
    audioStatus.setText(describeAudio());
}

std::string TransportBar::describePosition() const
{
    auto rate = session.getProject().getSampleRate().value_or(0.0);

    return formatFramesAsTime(session.getPosition(), rate) + " / "
           + formatFramesAsTime(session.getLength(), rate);
}

std::string TransportBar::describeAudio() const
{
    if (!session.getAudioProblem().empty())
        return session.getAudioProblem();

    auto rate = session.getProject().getSampleRate();

    return rate ? "Project sample rate: " + formatSampleRate(*rate)
                : "Drop WAV files to start a project";
}

void TransportBar::resized()
{
    auto area = getLocalBounds().inset(padding);

    toStart.setBounds(area.removeFromLeft(toStartWidth));
    area.removeFromLeft(gap);
    playStop.setBounds(area.removeFromLeft(playStopWidth));
    area.removeFromLeft(gap * 2);
    position.setBounds(area.removeFromLeft(positionWidth));
    area.removeFromLeft(gap);
    audioStatus.setBounds(area);
}
} // namespace EDrums::App
