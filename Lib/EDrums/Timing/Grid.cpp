#include "Grid.h"

#include <eacp/Core/Maths/Constants.h>

#include <cmath>
#include <cstdlib>

namespace EDrums
{
constexpr auto swingDelayAtFullSwing = 1.0 / 3.0;

namespace
{
bool isWholeMultiple(double value, double step) noexcept
{
    auto ratio = value / step;
    return eacp::Maths::nearlyEqual(ratio, std::round(ratio), quarterNoteTolerance);
}

GridLineKind getLineKind(int index, double offset, TimeSignature signature) noexcept
{
    if (index == 0)
        return GridLineKind::Bar;

    if (isWholeMultiple(offset, signature.getBeatLength()))
        return GridLineKind::Beat;

    return GridLineKind::Subdivision;
}

bool isSwung(int index) noexcept
{
    return index % 2 == 1;
}
} // namespace

double getDivisionLength(GridDivision division, TimeSignature signature) noexcept
{
    switch (division)
    {
        case GridDivision::Bar:
            return signature.getBarLength();
        case GridDivision::Beat:
            return signature.getBeatLength();
        case GridDivision::Eighth:
            return 1.0 / 2.0;
        case GridDivision::Sixteenth:
            return 1.0 / 4.0;
        case GridDivision::ThirtySecond:
            return 1.0 / 8.0;
        case GridDivision::QuarterTriplet:
            return 2.0 / 3.0;
        case GridDivision::EighthTriplet:
            return 1.0 / 3.0;
        case GridDivision::SixteenthTriplet:
            return 1.0 / 6.0;
    }

    return signature.getBeatLength();
}

Grid::Grid(TempoMap tempoMapToUse,
           double sampleRateToUse,
           GridDivision divisionToUse,
           double swingToUse)
    : tempoMap(std::move(tempoMapToUse))
    , sampleRate(sampleRateToUse)
    , division(divisionToUse)
    , swing(std::clamp(swingToUse, 0.0, 1.0))
{
}

Grid::Grid(TempoMap tempoMapToUse,
           double sampleRateToUse,
           const GridSettings& settings)
    : Grid(std::move(tempoMapToUse),
           sampleRateToUse,
           settings.division,
           settings.swing)
{
}

Vector<GridLine> Grid::getLines(const FrameRange& range) const
{
    if (range.empty())
        return {};

    auto lines =
        getLinesOfBars(getBarAtFrame(range.start) - 1, getBarAtFrame(range.end()));

    return EA::Vectors::filter(
        lines, [&](const GridLine& line) { return range.contains(line.position); });
}

GridLine Grid::getNearestLine(FrameCount position) const
{
    auto bar = getBarAtFrame(position);
    auto lines = getLinesOfBars(bar - 1, bar + 1);
    auto nearest = lines.front();

    for (auto& line: lines)
        if (std::llabs(line.position - position)
            < std::llabs(nearest.position - position))
            nearest = line;

    return nearest;
}

Vector<GridLine> Grid::getLinesOfBars(int firstBar, int lastBar) const
{
    auto lines = Vector<GridLine> {};

    for (auto bar = firstBar; bar <= lastBar; ++bar)
        addLinesOfBar(bar, lines);

    return lines;
}

void Grid::addLinesOfBar(int bar, Vector<GridLine>& lines) const
{
    auto signature = tempoMap.getTimeSignatureOfBar(bar);
    auto barStart = tempoMap.getBarStart(bar);
    auto barLength = tempoMap.getBarLength(bar);
    auto step = getDivisionLength(division, signature);
    auto swingDelay = swing * swingDelayAtFullSwing * step;

    for (auto index = 0; index * step < barLength - quarterNoteTolerance; ++index)
    {
        auto offset = index * step;
        auto quarterNotes = barStart + offset + (isSwung(index) ? swingDelay : 0.0);

        lines.add(
            {.position = tempoMap.quarterNotesToFrames(quarterNotes, sampleRate),
             .quarterNotes = quarterNotes,
             .kind = getLineKind(index, offset, signature)});
    }
}

int Grid::getBarAtFrame(FrameCount position) const noexcept
{
    return tempoMap.getBarAt(tempoMap.framesToQuarterNotes(position, sampleRate));
}
} // namespace EDrums
