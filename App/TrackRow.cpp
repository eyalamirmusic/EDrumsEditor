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
constexpr auto roleWidth = 96.f;
constexpr auto sensitivityLabelWidth = 40.f;

float gainDecibelsToFader(float decibels)
{
    auto clamped = std::clamp(decibels, minGainDecibels, maxGainDecibels);
    return (clamped - minGainDecibels) / (maxGainDecibels - minGainDecibels);
}

float faderToGainDecibels(float faderValue)
{
    return minGainDecibels + faderValue * (maxGainDecibels - minGainDecibels);
}

const Vector<DrumRole>& getDrumRoles()
{
    static const auto roles = Vector<DrumRole> {DrumRole::Kick,
                                                DrumRole::Snare,
                                                DrumRole::Tom,
                                                DrumRole::HiHat,
                                                DrumRole::Other,
                                                DrumRole::Overhead,
                                                DrumRole::Room};
    return roles;
}

int getDrumRoleIndex(DrumRole drumRole)
{
    auto& roles = getDrumRoles();
    return (int) (std::ranges::find(roles, drumRole) - roles.begin());
}

TrackRow::TrackRow(const Track& track, int trackIndex)
    : mix(track.mix)
    , onsets(track.onsets)
    , trackKind(track.kind)
    , index(trackIndex)
    , kind(getKindName(track.kind))
    , name(track.name)
{
    kind.setThemeColour(UI::ThemeKeys::dimText);
    kind.setJustification(UI::Justification::Right);
    gainText.setJustification(UI::Justification::Right);
    sensitivityLabel.setThemeColour(UI::ThemeKeys::dimText);
    sensitivityText.setJustification(UI::Justification::Right);

    mute.setToggleable(true);
    solo.setToggleable(true);
    gain.setDefaultValue(gainDecibelsToFader(0.f));
    sensitivity.setDefaultValue(OnsetSettings().sensitivity);

    fillRoles();
    role.setSelectedIndex(getDrumRoleIndex(track.role));

    wireControls();
    showMix();
    showSensitivity();

    addChildren({name, mute, solo, gain, gainText});

    if (trackKind == TrackKind::Drum)
        addChildren({role, sensitivityLabel, sensitivity, sensitivityText});
    else
        addChildren({kind});
}

void TrackRow::fillRoles()
{
    for (auto drumRole: getDrumRoles())
        role.addItem(getRoleName(drumRole));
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

    role.onChange = [this](int choice) { onRoleChange(getDrumRoles()[choice]); };

    sensitivity.onValueChange = [this](float value)
    {
        onsets.sensitivity = value;
        showSensitivity();
    };

    sensitivity.onDragEnd = [this] { onOnsetSettingsChange(onsets); };
}

void TrackRow::showMix()
{
    mute.setToggleState(mix.muted);
    solo.setToggleState(mix.soloed);
    gain.setValue(gainDecibelsToFader(mix.gainDecibels));
    gainText.setText(Strings::format("{:.1f} dB", mix.gainDecibels));
}

void TrackRow::showSensitivity()
{
    sensitivity.setValue(onsets.sensitivity);
    sensitivityText.setText(
        Strings::format("{:.0f}%", (double) onsets.sensitivity * 100.0));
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

    g.setColour(trackKind == TrackKind::Drum
                    ? TimelineColours::getTriggerTrack(index)
                    : TimelineColours::getWaveform(trackKind));
    g.fillRect(area.fromLeft(stripeWidth));

    g.setColour(TimelineColours::getLaneSeparator());
    g.fillRect(area.fromBottom(1.f));
}

void TrackRow::resized()
{
    auto area = getLocalBounds().inset(gap, rowPadding);
    area.removeFromLeft(stripeWidth);

    auto lineHeight = std::min(area.h / 3.f, maxLineHeight);
    auto top = area.removeFromTop(lineHeight);
    auto middle = area.removeFromTop(lineHeight);
    auto bottom = area.removeFromTop(lineHeight);

    if (trackKind == TrackKind::Drum)
        role.setBounds(top.removeFromRight(roleWidth));
    else
        kind.setBounds(top.removeFromRight(kindWidth));

    name.setBounds(top);

    mute.setBounds(middle.removeFromLeft(buttonWidth));
    middle.removeFromLeft(gap);
    solo.setBounds(middle.removeFromLeft(buttonWidth));
    middle.removeFromLeft(gap);
    gainText.setBounds(middle.removeFromRight(gainTextWidth));
    middle.removeFromRight(gap);
    gain.setBounds(middle);

    sensitivityLabel.setBounds(bottom.removeFromLeft(sensitivityLabelWidth));
    sensitivityText.setBounds(bottom.removeFromRight(gainTextWidth));
    bottom.removeFromRight(gap);
    sensitivity.setBounds(bottom);
}
} // namespace EDrums::App
