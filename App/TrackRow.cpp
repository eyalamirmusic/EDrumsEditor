#include "TrackRow.h"

#include <algorithm>

namespace EDrums::App
{
constexpr auto minGainDecibels = -60.f;
constexpr auto maxGainDecibels = 12.f;

constexpr auto rowPadding = 4.f;
constexpr auto gap = 6.f;
constexpr auto kindWidth = 56.f;
constexpr auto buttonWidth = 32.f;
constexpr auto faderWidth = 180.f;
constexpr auto gainTextWidth = 64.f;

float gainDecibelsToFader(float decibels)
{
    auto clamped = std::clamp(decibels, minGainDecibels, maxGainDecibels);
    return (clamped - minGainDecibels) / (maxGainDecibels - minGainDecibels);
}

float faderToGainDecibels(float faderValue)
{
    return minGainDecibels + faderValue * (maxGainDecibels - minGainDecibels);
}

TrackRow::TrackRow(const Track& track)
    : mix(track.mix)
    , kind(getKindName(track.kind))
    , name(track.name)
{
    kind.setThemeColour(UI::ThemeKeys::dimText);
    gainText.setJustification(UI::Justification::Right);

    mute.setToggleable(true);
    solo.setToggleable(true);
    gain.setDefaultValue(gainDecibelsToFader(0.f));

    wireControls();
    showMix();

    addChildren({kind, name, mute, solo, gain, gainText});
}

void TrackRow::wireControls()
{
    mute.onClick = [this]
    { changeMix([this](ChannelSettings& m) { m.muted = mute.getToggleState(); }); };

    solo.onClick = [this]
    { changeMix([this](ChannelSettings& m) { m.soloed = solo.getToggleState(); }); };

    gain.onValueChange = [this](float value)
    {
        changeMix([value](ChannelSettings& m)
                  { m.gainDecibels = faderToGainDecibels(value); });
    };
}

void TrackRow::showMix()
{
    mute.setToggleState(mix.muted);
    solo.setToggleState(mix.soloed);
    gain.setValue(gainDecibelsToFader(mix.gainDecibels));
    gainText.setText(Strings::format("{:.1f} dB", mix.gainDecibels));
}

void TrackRow::changeMix(const std::function<void(ChannelSettings&)>& change)
{
    change(mix);
    showMix();
    onMixChange(mix);
}

void TrackRow::paint(UI::Graphics& g)
{
    g.setColour(getHostTheme().get(UI::ThemeKeys::panel));
    g.fillRect(getLocalBounds().inset(0.f, 1.f));
}

void TrackRow::resized()
{
    auto area = getLocalBounds().inset(gap, rowPadding);

    kind.setBounds(area.removeFromLeft(kindWidth));
    gainText.setBounds(area.removeFromRight(gainTextWidth));
    area.removeFromRight(gap);
    gain.setBounds(area.removeFromRight(faderWidth));
    area.removeFromRight(gap);
    solo.setBounds(area.removeFromRight(buttonWidth));
    area.removeFromRight(gap);
    mute.setBounds(area.removeFromRight(buttonWidth));
    area.removeFromRight(gap);
    name.setBounds(area);
}
} // namespace EDrums::App
