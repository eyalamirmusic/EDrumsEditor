#pragma once

#include <EDrums/Groove/Groove.h>

#include <eacp/UI/UI.h>

namespace EDrums::App
{
using namespace eacp;

// A slider with its name before it and its value, described, after it. The
// slider runs 0 to 1; what that means is the owner's.
class SettingSlider final : public UI::Component
{
public:
    SettingSlider(std::string name, std::function<std::string(float)> describeToUse);

    void setValue(float value);
    float getValue() const { return slider.getValue(); }

    std::function<void(float)> onChange = [](float) {};

    void resized() override;

private:
    void showValue();

    std::function<std::string(float)> describe;
    UI::Label name;
    UI::Slider slider;
    UI::Label valueText;
};

// The groove controls above the timeline: detecting hits (with its progress,
// and cancelling it), snapping segment drags to the grid, quantize's settings
// and swing, previewing and applying quantize, and what its warnings were.
// Lengths are shown in milliseconds and handed over in frames at the sample
// rate.
class QuantizePanel final : public UI::Component
{
public:
    static constexpr float preferredHeight = 54.f;

    QuantizePanel();

    void showSettings(const QuantizeSettings& settings,
                      double swing,
                      double sampleRate);
    void showDetecting(bool isDetecting);
    void showDetectionProgress(double fraction);
    void showHits(int numHits, const Vector<QuantizeWarning>& warnings);

    bool isPreviewing() const { return preview.isChecked(); }

    std::function<void()> onDetectHits = [] {};
    std::function<void()> onCancelDetection = [] {};
    std::function<void(bool)> onSnapChange = [](bool) {};
    std::function<void(const QuantizeSettings&)> onSettingsChange =
        [](const QuantizeSettings&) {};
    std::function<void(double)> onSwingChange = [](double) {};
    std::function<void(bool)> onPreviewChange = [](bool) {};
    std::function<void()> onQuantize = [] {};

    void resized() override;

private:
    void wireControls();
    void changeSettings();
    FrameCount toFrames(double milliseconds) const noexcept;

    QuantizeSettings settings;
    double sampleRate = 48000.0;
    bool detecting = false;

    UI::Button detect {"Detect Hits"};
    UI::Checkbox snap {"Snap"};
    SettingSlider strength;
    SettingSlider window;
    SettingSlider swing;
    SettingSlider crossfade;
    SettingSlider maxFill;
    UI::Checkbox preview {"Preview"};
    UI::Button quantize {"Quantize"};
    UI::Label status;
};

// "No hits", "120 hits", "120 hits, 3 warnings: 1 double hit, 2 gaps".
std::string describeHits(int numHits, const Vector<QuantizeWarning>& warnings);
} // namespace EDrums::App
