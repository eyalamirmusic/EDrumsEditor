#include "TimelineRuler.h"
#include "TimelineColours.h"

namespace EDrums::App
{
constexpr auto minTickSpacing = 6.f;
constexpr auto minBarLabelSpacing = 36.f;
constexpr auto minTimeLabelSpacing = 90.f;
constexpr auto labelFontSize = 11.f;
constexpr auto labelInset = 3.f;
constexpr auto labelBaselineInset = 4.f;

namespace
{
float getTickHeight(GridLineKind kind, float rowHeight)
{
    switch (kind)
    {
        case GridLineKind::Bar:
            return rowHeight;
        case GridLineKind::Beat:
            return rowHeight * 0.4f;
        case GridLineKind::Subdivision:
            break;
    }

    return rowHeight * 0.2f;
}

void drawTick(UI::Graphics& g, float x, UI::Rect row, float height)
{
    g.fillRect({x, row.bottom() - height, 1.f, height});
}

void drawLabel(UI::Graphics& g, const std::string& text, float x, UI::Rect row)
{
    g.drawText(text, {x + labelInset, row.bottom() - labelBaselineInset});
}
} // namespace

TimelineRuler::TimelineRuler(const TimeAxis& axisToUse)
    : axis(axisToUse)
{
    setInterceptsMouseClicks(true);
}

void TimelineRuler::setGrid(const Grid& newGrid)
{
    grid = newGrid;
    repaint();
}

void TimelineRuler::paint(UI::Graphics& g)
{
    auto area = getLocalBounds();

    g.setColour(getHostTheme().get(UI::ThemeKeys::panel));
    g.fillRect(area);
    g.setFontSize(labelFontSize);

    auto bars = area.removeFromTop(area.h / 2.f);
    paintBars(g, bars);
    paintTimes(g, area);

    g.setColour(TimelineColours::getLaneSeparator());
    g.fillRect(getLocalBounds().fromBottom(1.f));
}

void TimelineRuler::paintBars(UI::Graphics& g, UI::Rect area)
{
    auto lines = getVisibleGridLines(grid, axis, minTickSpacing);
    auto labelStride = getBarStride(lines, minBarLabelSpacing);
    auto text = getHostTheme().get(UI::ThemeKeys::text);

    for (auto& line: lines)
    {
        g.setColour(TimelineColours::getGridLine(line.line.kind).withAlpha(0.8f));
        drawTick(g, line.x, area, getTickHeight(line.line.kind, area.h));

        if (line.line.kind == GridLineKind::Bar && isBarShown(line.bar, labelStride))
        {
            g.setColour(text);
            drawLabel(g, std::to_string(line.bar + 1), line.x, area);
        }
    }
}

void TimelineRuler::paintTimes(UI::Graphics& g, UI::Rect area)
{
    auto sampleRate = grid.getSampleRate();
    auto step =
        getTimeTickStep(axis.getFramesPerPoint() / sampleRate, minTimeLabelSpacing);

    for (auto frame: getTimeTicks(axis, sampleRate, step))
    {
        auto x = axis.frameToX(frame);

        g.setColour(TimelineColours::getTimeTick());
        drawTick(g, x, area, area.h * 0.35f);

        g.setColour(getHostTheme().get(UI::ThemeKeys::dimText));
        drawLabel(g, formatFramesAsTime(frame, sampleRate), x, area);
    }
}

void TimelineRuler::mouseDown(const UI::MouseEvent& event)
{
    onSeek(axis.xToFrame(event.position.x));
}

void TimelineRuler::mouseDrag(const UI::MouseEvent& event)
{
    onSeek(axis.xToFrame(event.position.x));
}
} // namespace EDrums::App
