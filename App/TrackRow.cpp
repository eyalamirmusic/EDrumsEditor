#include "TrackRow.h"
#include "TimelineColours.h"

#include <algorithm>

namespace EDrums::App
{
constexpr auto minGainDecibels = -60.f;
constexpr auto maxGainDecibels = 12.f;

constexpr auto rowPadding = 6.f;
constexpr auto gap = 6.f;
constexpr auto stripeWidth = 4.f;
constexpr auto maxLineHeight = 24.f;
constexpr auto kindWidth = 48.f;
constexpr auto buttonWidth = 28.f;
constexpr auto gainTextWidth = 58.f;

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
    , trackKind(track.kind)
    , kind(getKindName(track.kind))
    , name(track.name)
{
    kind.setThemeColour(UI::ThemeKeys::dimText);
    kind.setJustification(UI::Justification::Right);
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
    auto area = getLocalBounds();

    g.setColour(getHostTheme().get(UI::ThemeKeys::panel));
    g.fillRect(area);

    g.setColour(TimelineColours::getWaveform(trackKind));
    g.fillRect(area.fromLeft(stripeWidth));

    g.setColour(TimelineColours::getLaneSeparator());
    g.fillRect(area.fromBottom(1.f));
}

void TrackRow::resized()
{
    auto area = getLocalBounds().inset(gap, rowPadding);
    area.removeFromLeft(stripeWidth);

    auto lineHeight = std::min(area.h / 2.f, maxLineHeight);
    auto top = area.removeFromTop(lineHeight);
    auto bottom = area.removeFromBottom(lineHeight);

    kind.setBounds(top.removeFromRight(kindWidth));
    name.setBounds(top);

    mute.setBounds(bottom.removeFromLeft(buttonWidth));
    bottom.removeFromLeft(gap);
    solo.setBounds(bottom.removeFromLeft(buttonWidth));
    bottom.removeFromLeft(gap);
    gainText.setBounds(bottom.removeFromRight(gainTextWidth));
    bottom.removeFromRight(gap);
    gain.setBounds(bottom);
}
} // namespace EDrums::App
