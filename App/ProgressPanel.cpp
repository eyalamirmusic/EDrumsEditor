#include "ProgressPanel.h"

#include <algorithm>

namespace EDrums::App
{
constexpr auto padding = 4.f;
constexpr auto gap = 8.f;
constexpr auto cancelWidth = 72.f;
constexpr auto barHeight = 6.f;
constexpr auto barRadius = 3.f;
constexpr auto cornerRadius = 6.f;

ProgressPanel::ProgressPanel()
{
    cancel.onClick = [this] { cancelTask(); };
    addChildren({cancel});
    setVisible(false);
}

void ProgressPanel::start(std::string taskName,
                          std::function<void()> cancelTaskToUse)
{
    task = std::move(taskName);
    cancelTask = std::move(cancelTaskToUse);
    progress = 0.0;
    setVisible(true);
    repaint();
}

void ProgressPanel::setProgress(double fraction)
{
    progress = std::clamp(fraction, 0.0, 1.0);
    repaint();
}

void ProgressPanel::finish()
{
    setVisible(false);
}

UI::Rect ProgressPanel::getBarArea() const
{
    auto area = getLocalBounds().inset(padding);
    area.removeFromRight(cancelWidth + gap);

    return area.fromBottom(barHeight, padding);
}

void ProgressPanel::paint(UI::Graphics& g)
{
    auto& theme = getHostTheme();
    auto area = getLocalBounds();

    g.setColour(theme.get(UI::ThemeKeys::panel));
    g.fillRoundedRect(area, cornerRadius);

    auto textArea = area.inset(padding);
    textArea.removeFromRight(cancelWidth + gap);
    textArea.removeFromBottom(barHeight + padding);

    g.setColour(theme.get(UI::ThemeKeys::text));
    g.drawText(task, textArea.inset(padding, 0.f));

    auto bar = getBarArea();
    g.setColour(theme.get(UI::ThemeKeys::outline));
    g.fillRoundedRect(bar, barRadius);

    g.setColour(theme.get(UI::ThemeKeys::accent));
    g.fillRoundedRect(bar.withWidth(bar.w * (float) progress), barRadius);
}

void ProgressPanel::resized()
{
    cancel.setBounds(getLocalBounds().inset(padding).fromRight(cancelWidth));
}
} // namespace EDrums::App
