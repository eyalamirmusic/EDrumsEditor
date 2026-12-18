#include <EDrums/Timing/Timing.h>

#include <eacp/Core/Maths/Constants.h>

#include <NanoTest/NanoTest.h>

using namespace nano;
using namespace EDrums;

namespace GridTests
{
constexpr auto sampleRate = 48000.0;
constexpr auto framesPerQuarterNote = FrameCount {24000};
constexpr auto framesPerBar = 4 * framesPerQuarterNote;

Grid makeGrid(GridDivision division, double swing = 0.0)
{
    return {TempoMap::fixed(120.0), sampleRate, division, swing};
}

Vector<FrameCount> getPositions(const Vector<GridLine>& lines)
{
    return EA::Vectors::transform(lines, [](auto& line) { return line.position; });
}

auto tSixteenths = test("Grid/sixteenthsOfABar") = []
{
    auto lines = makeGrid(GridDivision::Sixteenth).getLines({0, framesPerBar});

    check(lines.size() == 16);

    for (auto index = 0; index < lines.size(); ++index)
    {
        auto expectedKind = index == 0       ? GridLineKind::Bar
                            : index % 4 == 0 ? GridLineKind::Beat
                                             : GridLineKind::Subdivision;

        check(lines[index].position == index * framesPerQuarterNote / 4);
        check(lines[index].quarterNotes == index / 4.0);
        check(lines[index].kind == expectedKind);
    }
};

auto tHalfOpen = test("Grid/linesFallInTheHalfOpenRange") = []
{
    auto grid = makeGrid(GridDivision::Beat);

    check(getPositions(grid.getLines({1, framesPerBar}))
          == Vector<FrameCount> {24000, 48000, 72000, 96000});
    check(grid.getLines({1, 23999}).empty());
    check(grid.getLines({0, 0}).empty());
};

auto tBars = test("Grid/barDivisionHasOneLinePerBar") = []
{
    auto lines = makeGrid(GridDivision::Bar).getLines({0, 3 * framesPerBar});

    check(getPositions(lines) == Vector<FrameCount> {0, 96000, 192000});

    for (auto& line: lines)
        check(line.kind == GridLineKind::Bar);
};

auto tRangeInsideSong = test("Grid/enumeratesARangeLaterInTheSong") = []
{
    auto start = 100 * framesPerBar + 5;
    auto lines = makeGrid(GridDivision::Beat).getLines({start, framesPerBar});

    check(lines.size() == 4);
    check(lines.front().position == 100 * framesPerBar + framesPerQuarterNote);
    check(lines.back().position == 101 * framesPerBar);
    check(lines.back().kind == GridLineKind::Bar);
};

auto tNearest = test("Grid/findsTheNearestLine") = []
{
    auto grid = makeGrid(GridDivision::Sixteenth);

    check(grid.getNearestLine(18000 + 2999).position == 18000);
    check(grid.getNearestLine(18000 + 3001).position == 24000);
    check(grid.getNearestLine(3000).position == 0);
    check(grid.getNearestLine(95000).position == framesPerBar);
    check(grid.getNearestLine(95000).kind == GridLineKind::Bar);
    check(grid.getNearestLine(-100).position == 0);
};

auto tSwing = test("Grid/swingDelaysEverySecondLine") = []
{
    auto fullSwing = makeGrid(GridDivision::Eighth, 1.0).getLines({0, 48000});
    auto halfSwing = makeGrid(GridDivision::Eighth, 0.5).getLines({0, 48000});

    check(getPositions(fullSwing) == Vector<FrameCount> {0, 16000, 24000, 40000});
    check(getPositions(halfSwing) == Vector<FrameCount> {0, 14000, 24000, 38000});
    check(fullSwing[1].kind == GridLineKind::Subdivision);
    check(eacp::Maths::nearlyEqual(fullSwing[1].quarterNotes, 2.0 / 3.0, 1e-12));
};

auto tSwingNearest = test("Grid/theNearestLineIsSwung") = []
{
    auto grid = makeGrid(GridDivision::Sixteenth, 1.0);

    check(grid.getNearestLine(8100).position == 8000);
    check(grid.getNearestLine(3900).position == 0);
};

auto tTriplets = test("Grid/eighthTripletsPutThreeLinesInABeat") = []
{
    auto lines = makeGrid(GridDivision::EighthTriplet).getLines({0, framesPerBar});

    check(lines.size() == 12);
    check(lines[1].position == 8000);
    check(lines[2].position == 16000);
    check(lines[3].position == 24000);
    check(lines[3].kind == GridLineKind::Beat);
    check(lines[4].kind == GridLineKind::Subdivision);
};

auto tQuarterTriplets = test("Grid/quarterTripletsPutThreeLinesInTwoBeats") = []
{
    auto lines = makeGrid(GridDivision::QuarterTriplet).getLines({0, framesPerBar});

    check(getPositions(lines)
          == Vector<FrameCount> {0, 16000, 32000, 48000, 64000, 80000});
    check(lines[3].kind == GridLineKind::Beat);
};

auto tMeterChange = test("Grid/followsAMeterChange") = []
{
    auto map = TempoMap({}, {{4.0, {3, 4}}});
    auto lines = Grid(map, sampleRate, GridDivision::Beat).getLines({0, 7 * 24000});

    check(getPositions(lines)
          == Vector<FrameCount> {0, 24000, 48000, 72000, 96000, 120000, 144000});
    check(lines[4].kind == GridLineKind::Bar);
    check(lines[5].kind == GridLineKind::Beat);
};

auto tCompoundMeter = test("Grid/beatsFollowTheMeterDenominator") = []
{
    auto map = TempoMap::fixed(120.0, {6, 8});
    auto grid = Grid(map, sampleRate, GridDivision::Beat);
    auto lines = grid.getLines({0, 72000});

    check(lines.size() == 6);
    check(lines[1].position == 12000);
    check(lines[1].kind == GridLineKind::Beat);
    check(getDivisionLength(GridDivision::Bar, {6, 8}) == 3.0);
};

auto tTempoChange = test("Grid/followsATempoChange") = []
{
    auto map = TempoMap({{.quarterNotes = 4.0, .bpm = 60.0}}, {});
    auto lines = Grid(map, sampleRate, GridDivision::Beat).getLines({72000, 120000});

    check(getPositions(lines) == Vector<FrameCount> {72000, 96000, 144000});
};

auto tClampsSwing = test("Grid/clampsSwingToZeroToOne") = []
{
    check(makeGrid(GridDivision::Eighth, 2.0).getSwing() == 1.0);
    check(makeGrid(GridDivision::Eighth, -1.0).getSwing() == 0.0);
};
} // namespace GridTests
