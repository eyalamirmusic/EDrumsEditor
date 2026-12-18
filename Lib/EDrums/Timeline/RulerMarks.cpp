#include "RulerMarks.h"

#include <functional>
#include <limits>
#include <optional>

namespace EDrums
{
namespace
{
constexpr auto maxBarStride = 1 << 20;

constexpr double timeTickSteps[] = {0.001,
                                    0.002,
                                    0.005,
                                    0.01,
                                    0.02,
                                    0.05,
                                    0.1,
                                    0.2,
                                    0.5,
                                    1.0,
                                    2.0,
                                    5.0,
                                    10.0,
                                    15.0,
                                    30.0,
                                    60.0,
                                    120.0,
                                    300.0,
                                    600.0};

float getMinGap(const Vector<VisibleGridLine>& lines,
                const std::function<bool(const VisibleGridLine&)>& isIncluded)
{
    auto minGap = std::numeric_limits<float>::max();
    auto previousX = std::optional<float>();

    for (auto& line: lines)
    {
        if (!isIncluded(line))
            continue;

        if (previousX)
            minGap = std::min(minGap, line.x - *previousX);

        previousX = line.x;
    }

    return minGap;
}

void removeKindIfDense(Vector<VisibleGridLine>& lines,
                       GridLineKind kind,
                       float minSpacing)
{
    if (getMinGap(lines, [](auto&) { return true; }) >= minSpacing)
        return;

    lines.eraseIf([kind](auto& line) { return line.line.kind == kind; });
}

bool isBar(const VisibleGridLine& line) noexcept
{
    return line.line.kind == GridLineKind::Bar;
}

Vector<VisibleGridLine> placeLines(const Grid& grid, const TimeAxis& axis)
{
    auto placed = Vector<VisibleGridLine>();

    for (auto& line: grid.getLines(axis.getVisibleRange()))
        placed.add({.line = line,
                    .bar = grid.getTempoMap().getBarAt(line.quarterNotes),
                    .x = axis.frameToX(line.position)});

    return placed;
}
} // namespace

Vector<VisibleGridLine>
    getVisibleGridLines(const Grid& grid, const TimeAxis& axis, float minSpacing)
{
    auto lines = placeLines(grid, axis);

    removeKindIfDense(lines, GridLineKind::Subdivision, minSpacing);
    removeKindIfDense(lines, GridLineKind::Beat, minSpacing);

    auto stride = getBarStride(lines, minSpacing);
    lines.eraseIf([stride](auto& line) { return !isBarShown(line.bar, stride); });

    return lines;
}

int getBarStride(const Vector<VisibleGridLine>& lines, float minSpacing)
{
    auto stride = 1;

    while (stride < maxBarStride
           && getMinGap(
                  lines,
                  [stride](auto& line)
                  { return isBar(line) && isBarShown(line.bar, stride); })
                  < minSpacing)
        stride *= 2;

    return stride;
}

bool isBarShown(int bar, int stride) noexcept
{
    return stride > 0 && bar % stride == 0;
}

double getTimeTickStep(double secondsPerPoint, float minSpacing) noexcept
{
    auto minStep = secondsPerPoint * (double) minSpacing;

    for (auto step: timeTickSteps)
        if (step >= minStep)
            return step;

    auto longest = std::size(timeTickSteps) - 1;
    return std::ceil(minStep / timeTickSteps[longest]) * timeTickSteps[longest];
}

Vector<FrameCount>
    getTimeTicks(const TimeAxis& axis, double sampleRate, double stepSeconds)
{
    auto ticks = Vector<FrameCount>();

    if (sampleRate <= 0.0 || stepSeconds <= 0.0)
        return ticks;

    auto range = axis.getVisibleRange();
    auto first = (FrameCount) std::ceil(framesToSeconds(range.start, sampleRate)
                                        / stepSeconds);

    for (auto tick = first;; ++tick)
    {
        auto frame = secondsToFrames((double) tick * stepSeconds, sampleRate);

        if (frame >= range.end())
            break;

        if (frame >= range.start)
            ticks.add(frame);
    }

    return ticks;
}
} // namespace EDrums
