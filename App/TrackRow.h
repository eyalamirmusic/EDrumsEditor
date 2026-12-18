#pragma once

#include <EDrums/Project/Project.h>

#include <eacp/UI/UI.h>

namespace EDrums::App
{
using namespace eacp;

// One track's header and mixer strip, beside its lane: its kind and name on top,
// with a stripe in the kind's colour, and mute, solo and a gain fader in
// decibels below.
class TrackRow final : public UI::Component
{
public:
    static constexpr float minHeight = 56.f;
    static constexpr float preferredWidth = 260.f;

    explicit TrackRow(const Track& track);

    std::function<void(const ChannelSettings&)> onMixChange =
        [](const ChannelSettings&) {};

    void paint(UI::Graphics& g) override;
    void resized() override;

private:
    void wireControls();
    void showMix();
    void changeMix(const std::function<void(ChannelSettings&)>& change);

    ChannelSettings mix;
    TrackKind trackKind;

    UI::Label kind;
    UI::Label name;
    UI::Button mute {"M"};
    UI::Button solo {"S"};
    UI::Slider gain;
    UI::Label gainText;
};

// The fader's travel, linear in decibels.
float gainDecibelsToFader(float decibels);
float faderToGainDecibels(float faderValue);
} // namespace EDrums::App
