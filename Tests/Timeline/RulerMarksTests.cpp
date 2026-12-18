#include <EDrums/Timeline/Timeline.h>

#include <NanoTest/NanoTest.h>

using namespace nano;
using namespace EDrums;

namespace RulerMarksTests
{
constexpr auto sampleRate = 48000.0;
constexpr auto minSpacing = 8.f;

// At 120 bpm in 4/4 a sixteenth is 6000 frames and a bar 96000.
Grid makeGrid()
{
    return {TempoMap::fixed(120.0), sampleRate, GridDivision::Sixteenth};
}

TimeAxis makeAxis(double framesPerPoint)
{
    auto axis = TimeAxis();
    axis.setWidth(1000.f);
    axis.setContentLength(100'000'000);
    axis.setFramesPerPoint(framesPerPoint);
    return axis;
}

int countKind(const Vector<VisibleGridLine>& lines, GridLineKind kind)
{
    auto count = 0;

    for (auto& line: lines)
        if (line.line.kind == kind)
            ++count;

    return count;
}

auto tAllLines = test("RulerMarks/keepsEveryLineWithRoomForIt") = []
{
    auto lines = getVisibleGridLines(makeGrid(), makeAxis(100.0), minSpacing);

    check(lines.size() == 17);
    check(lines[1].x == 60.f);
    check(lines[16].bar == 1);
    check(lines[16].line.kind == GridLineKind::Bar);
};

auto tDropSubdivisions = test("RulerMarks/dropsSubdivisionsFirst") = []
{
    auto lines = getVisibleGridLines(makeGrid(), makeAxis(1000.0), minSpacing);

    check(countKind(lines, GridLineKind::Subdivision) == 0);
    check(lines.size() == 42);
};

auto tDropBeats = test("RulerMarks/thenDropsBeats") = []
{
    auto lines = getVisibleGridLines(makeGrid(), makeAxis(10'000.0), minSpacing);

    check(countKind(lines, GridLineKind::Beat) == 0);
    check(lines.size() == 105);
};

auto tThinBars = test("RulerMarks/thenKeepsEveryNthBar") = []
{
    auto lines = getVisibleGridLines(makeGrid(), makeAxis(40'000.0), minSpacing);

    check(!lines.empty());

    for (auto& line: lines)
        check(line.bar % 4 == 0);

    check(lines[1].bar == 4);
};

auto tLabelStride = test("RulerMarks/barStrideLeavesRoomForLabels") = []
{
    auto lines = getVisibleGridLines(makeGrid(), makeAxis(10'000.0), minSpacing);

    check(getBarStride(lines, 9.f) == 1);
    check(getBarStride(lines, 40.f) == 8);
    check(isBarShown(16, 8));
    check(!isBarShown(12, 8));
};

auto tTickStep = test("RulerMarks/timeTickStepIsRound") = []
{
    check(getTimeTickStep(0.01, 60.f) == 1.0);
    check(getTimeTickStep(0.0001, 60.f) == 0.01);
    check(getTimeTickStep(10.0, 100.f) == 1200.0);
};

auto tTicks = test("RulerMarks/timeTicksFallOnMultiplesOfTheStep") = []
{
    auto axis = makeAxis(48.0);
    axis.scrollTo(24'000.0);

    check(getTimeTicks(axis, sampleRate, 0.25)
          == Vector<FrameCount> {24'000, 36'000, 48'000, 60'000});
    check(getTimeTicks(axis, 0.0, 0.25).empty());
};
} // namespace RulerMarksTests
