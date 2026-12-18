#include <EDrums/Core/Core.h>

#include <NanoTest/NanoTest.h>

using namespace nano;
using namespace EDrums;

namespace FramesTests
{
auto tMakesRange = test("Frames/makesARangeFromItsEnds") = []
{
    check(makeFrameRange(10, 25) == FrameRange {.start = 10, .length = 15});
    check(makeFrameRange(25, 10).empty());
};

auto tIntersects = test("Frames/intersectsOverlappingRanges") = []
{
    auto a = makeFrameRange(0, 100);
    auto b = makeFrameRange(50, 150);

    check(getIntersection(a, b) == makeFrameRange(50, 100));
    check(overlaps(a, b));
};

auto tDisjoint = test("Frames/disjointRangesShareNothing") = []
{
    auto a = makeFrameRange(0, 100);
    auto b = makeFrameRange(100, 200);

    check(getIntersection(a, b).empty());
    check(!overlaps(a, b));
};

auto tShifts = test("Frames/shiftsARange") = []
{ check(shifted(makeFrameRange(10, 20), -5) == makeFrameRange(5, 15)); };

auto tClamps = test("Frames/clampsAPositionIntoALength") = []
{
    check(clampPosition(-3, 100) == 0);
    check(clampPosition(150, 100) == 100);
    check(clampPosition(40, 100) == 40);
};

auto tConvertsSeconds = test("Frames/convertsBetweenSecondsAndFrames") = []
{
    check(secondsToFrames(0.5, 48000.0) == 24000);
    check(framesToSeconds(24000, 48000.0) == 0.5);
    check(framesToSeconds(24000, 0.0) == 0.0);
};
} // namespace FramesTests
