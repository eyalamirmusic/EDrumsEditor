#pragma once

#include <EDrums/Project/Project.h>

#include <eacp/UI/UI.h>

namespace EDrums::App
{
using namespace eacp;

// One track's header and mixer strip, beside its lane: its kind and name on top,
// with a stripe in the colour of the hits it triggers (drums) or of guides, then
// mute, solo and a gain fader in decibels. A drum track also has its role and
// the sensitivity its onsets are found with.
class TrackRow final : public UI::Component
{
public:
    static constexpr float minHeight = 72.f;
    static constexpr float preferredWidth = 260.f;

    TrackRow(const Track& track, int trackIndex);

    std::function<void(const ChannelSettings&)> onMixChange =
        [](const ChannelSettings&) {};
    std::function<void(DrumRole)> onRoleChange = [](DrumRole) {};
    std::function<void(const OnsetSettings&)> onOnsetSettingsChange =
        [](const OnsetSettings&) {};

    void paint(UI::Graphics& g) override;
    void resized() override;

private:
    void wireControls();
    void fillRoles();
    void showMix();
    void showSensitivity();
    void changeMix(const std::function<void(ChannelSettings&)>& change);

    ChannelSettings mix;
    OnsetSettings onsets;
    TrackKind trackKind;
    int index;

    UI::Label kind;
    UI::Label name;
    UI::Button mute {"M"};
    UI::Button solo {"S"};
    UI::Slider gain;
    UI::Label gainText;

    UI::ComboBox role;
    UI::Label sensitivityLabel {"Sens."};
    UI::Slider sensitivity;
    UI::Label sensitivityText;
};

// The roles offered for a drum track, in menu order, and where a role is in it.
const Vector<DrumRole>& getDrumRoles();
int getDrumRoleIndex(DrumRole role);

// The fader's travel, linear in decibels.
float gainDecibelsToFader(float decibels);
float faderToGainDecibels(float faderValue);
} // namespace EDrums::App
