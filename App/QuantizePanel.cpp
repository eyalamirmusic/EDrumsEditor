#include "QuantizePanel.h"

#include <algorithm>

namespace EDrums::App
{
constexpr auto gap = 8.f;
constexpr auto rowHeight = 24.f;
constexpr auto rowGap = QuantizePanel::preferredHeight - 2.f * rowHeight;
constexpr auto buttonWidth = 96.f;
constexpr auto checkboxWidth = 80.f;
constexpr auto maxSliderWidth = 240.f;
constexpr auto nameWidth = 56.f;
constexpr auto valueWidth = 52.f;

constexpr auto maxWindowMs = 200.0;
constexpr auto maxCrossfadeMs = 20.0;
constexpr auto maxFillMs = 500.0;

namespace
{
std::string describePercent(float value)
{
    return Strings::format("{:.0f}%", (double) value * 100.0);
}

// The top of a slider whose last step is "any length".
bool isUnlimited(float value) noexcept
{
    return value >= 1.f;
}

std::string describeLimit(float value, double maxMs)
{
    if (isUnlimited(value))
        return "Any";

    return Strings::format("{:.0f} ms", (double) value * maxMs);
}

std::string describeCrossfade(float value)
{
    return Strings::format("{:.1f} ms", (double) value * maxCrossfadeMs);
}

std::string countOf(int count, std::string_view singular, std::string_view plural)
{
    return Strings::format("{} {}", count, count == 1 ? singular : plural);
}

int countWarnings(const Vector<QuantizeWarning>& warnings, QuantizeWarningKind kind)
{
    return (int) std::ranges::count(warnings, kind, &QuantizeWarning::kind);
}
} // namespace

SettingSlider::SettingSlider(std::string nameToUse,
                             std::function<std::string(float)> describeToUse)
    : describe(std::move(describeToUse))
    , name(std::move(nameToUse))
{
    name.setThemeColour(UI::ThemeKeys::dimText);
    valueText.setJustification(UI::Justification::Right);

    slider.onValueChange = [this](float value)
    {
        showValue();
        onChange(value);
    };

    showValue();
    addChildren({name, slider, valueText});
}

void SettingSlider::setValue(float value)
{
    slider.setValue(value);
    showValue();
}

void SettingSlider::showValue()
{
    valueText.setText(describe(slider.getValue()));
}

void SettingSlider::resized()
{
    auto area = getLocalBounds();

    name.setBounds(area.removeFromLeft(nameWidth));
    valueText.setBounds(area.removeFromRight(valueWidth));
    slider.setBounds(area);
}

QuantizePanel::QuantizePanel()
    : strength("Strength", describePercent)
    , window("Window", [](float value) { return describeLimit(value, maxWindowMs); })
    , swing("Swing", describePercent)
    , crossfade("Xfade", describeCrossfade)
    , maxFill("Max fill",
              [](float value) { return describeLimit(value, maxFillMs); })
{
    wireControls();
    showHits(0, {});

    addChildren({detect,
                 snap,
                 strength,
                 window,
                 swing,
                 crossfade,
                 maxFill,
                 preview,
                 quantize,
                 status});
}

void QuantizePanel::wireControls()
{
    detect.onClick = [this]
    {
        if (detecting)
            onCancelDetection();
        else
            onDetectHits();
    };

    snap.onChange = [this](bool shouldSnap) { onSnapChange(shouldSnap); };
    preview.onChange = [this](bool shouldPreview)
    { onPreviewChange(shouldPreview); };
    quantize.onClick = [this] { onQuantize(); };

    for (auto* setting: {&strength, &window, &crossfade, &maxFill})
        setting->onChange = [this](float) { changeSettings(); };

    swing.onChange = [this](float value) { onSwingChange((double) value); };
}

FrameCount QuantizePanel::toFrames(double milliseconds) const noexcept
{
    return (FrameCount) std::llround(milliseconds * sampleRate / 1000.0);
}

void QuantizePanel::changeSettings()
{
    auto toLimit = [this](float value, double maxMs)
    { return isUnlimited(value) ? unlimitedFrames : toFrames(value * maxMs); };

    settings.strength = strength.getValue();
    settings.captureWindow = toLimit(window.getValue(), maxWindowMs);
    settings.crossfadeLength = toFrames(crossfade.getValue() * maxCrossfadeMs);
    settings.maxFillLength = toLimit(maxFill.getValue(), maxFillMs);

    onSettingsChange(settings);
}

void QuantizePanel::showSettings(const QuantizeSettings& newSettings,
                                 double swingAmount,
                                 double sampleRateToUse)
{
    settings = newSettings;
    sampleRate = sampleRateToUse;

    auto toSlider = [this](FrameCount frames, double maxMs)
    {
        if (frames == unlimitedFrames)
            return 1.f;

        auto ms = (double) frames * 1000.0 / sampleRate;
        return (float) std::min(ms / maxMs, 1.0);
    };

    strength.setValue((float) settings.strength);
    window.setValue(toSlider(settings.captureWindow, maxWindowMs));
    swing.setValue((float) swingAmount);
    crossfade.setValue(toSlider(settings.crossfadeLength, maxCrossfadeMs));
    maxFill.setValue(toSlider(settings.maxFillLength, maxFillMs));
}

void QuantizePanel::showDetecting(bool isDetecting)
{
    if (detecting == isDetecting)
        return;

    detecting = isDetecting;
    detect.setText(detecting ? "Cancel" : "Detect Hits");

    if (detecting)
        showDetectionProgress(0.0);
}

void QuantizePanel::showDetectionProgress(double fraction)
{
    showDetecting(true);
    status.setText(Strings::format("Detecting hits {:.0f}%", fraction * 100.0));
}

void QuantizePanel::showHits(int numHits, const Vector<QuantizeWarning>& warnings)
{
    status.setText(describeHits(numHits, warnings));
}

void QuantizePanel::resized()
{
    auto area = getLocalBounds();
    auto commands = area.removeFromTop(rowHeight);
    area.removeFromTop(rowGap);
    auto sliders = area.removeFromTop(rowHeight);

    auto place = [](UI::Rect& row, UI::Component& component, float width)
    {
        component.setBounds(row.removeFromLeft(width));
        row.removeFromLeft(gap);
    };

    place(commands, detect, buttonWidth);
    place(commands, snap, checkboxWidth);
    place(commands, preview, checkboxWidth);
    place(commands, quantize, buttonWidth);
    status.setBounds(commands);

    auto settingWidth = std::min(maxSliderWidth, (sliders.w - 4.f * gap) / 5.f);

    for (auto* setting: {&strength, &window, &swing, &crossfade, &maxFill})
        place(sliders, *setting, settingWidth);
}

std::string describeHits(int numHits, const Vector<QuantizeWarning>& warnings)
{
    if (numHits == 0)
        return "No hits";

    auto text = countOf(numHits, "hit", "hits");

    if (warnings.empty())
        return text;

    auto doubles = countWarnings(warnings, QuantizeWarningKind::DoubleHit);
    auto gaps = countWarnings(warnings, QuantizeWarningKind::FillTooLong);
    auto close = countWarnings(warnings, QuantizeWarningKind::HitTooClose);

    auto kinds = Vector<std::string>();

    if (doubles > 0)
        kinds.add(countOf(doubles, "double hit", "double hits"));

    if (gaps > 0)
        kinds.add(countOf(gaps, "gap", "gaps"));

    if (close > 0)
        kinds.add(countOf(close, "hit too close", "hits too close"));

    return Strings::format("{}, {}: {}",
                           text,
                           countOf(warnings.size(), "warning", "warnings"),
                           Strings::join(kinds, ", "));
}
} // namespace EDrums::App
