#include <EDrums/Edit/Edit.h>

#include <NanoTest/NanoTest.h>

using namespace nano;
using namespace EDrums;

namespace SegmentTests
{
Segment makeSegment(FrameCount sourceStart,
                    FrameCount length,
                    FrameCount timelineStart,
                    FrameCount fadeIn = 0,
                    FrameCount fadeOut = 0)
{
    return {.source = {.start = sourceStart, .length = length},
            .timelineStart = timelineStart,
            .fadeIn = fadeIn,
            .fadeOut = fadeOut};
}

auto tMapsPositions = test("Segment/mapsTimelineFramesToSourceFrames") = []
{
    auto segment = makeSegment(100, 50, 30);

    check(segment.getLength() == 50);
    check(segment.getTimelineEnd() == 80);
    check(segment.getTimelineRange() == makeFrameRange(30, 80));
    check(segment.getSourceFrameAt(30) == 100);
    check(segment.getSourceFrameAt(79) == 149);
    check(segment.containsTimelineFrame(79));
    check(!segment.containsTimelineFrame(80));
};

auto tUnityGain = test("Segment/playsAtUnityGainOutsideItsFades") = []
{
    auto segment = makeSegment(0, 100, 0, 10, 20);

    check(segment.getGainAt(10) == 1.f);
    check(segment.getGainAt(79) == 1.f);
    check(makeSegment(0, 100, 0).getGainAt(0) == 1.f);
};

auto tFadeGains = test("Segment/appliesItsFadeCurvesAtItsEdges") = []
{
    auto segment = makeSegment(0, 100, 50, 10, 20);

    check(segment.getGainAt(50) == getFadeInGain(0, 10));
    check(segment.getGainAt(59) == getFadeInGain(9, 10));
    check(segment.getGainAt(130) == getFadeOutGain(0, 20));
    check(segment.getGainAt(149) == getFadeOutGain(19, 20));
};

auto tTouchingFades = test("Segment/multipliesFadesThatMeet") = []
{
    auto segment = makeSegment(0, 4, 0, 2, 2);

    check(segment.getGainAt(1) == getFadeInGain(1, 2));
    check(segment.getGainAt(2) == getFadeOutGain(0, 2));
};

auto tValidity = test("Segment/isValidOnlyInsideItsSource") = []
{
    check(isValid(makeSegment(0, 100, 0), 100));
    check(isValid(makeSegment(0, 100, 0, 60, 40), 100));
    check(!isValid(makeSegment(0, 0, 0), 100));
    check(!isValid(makeSegment(-1, 10, 0), 100));
    check(!isValid(makeSegment(95, 10, 0), 100));
    check(!isValid(makeSegment(0, 10, -1), 100));
    check(!isValid(makeSegment(0, 100, 0, 60, 41), 100));
    check(!isValid(makeSegment(0, 100, 0, -1, 0), 100));
};

auto tClampsFades = test("Segment/clampsFadesIntoItsLength") = []
{
    auto clamped = withFadesClamped(makeSegment(0, 100, 0, 70, 70));

    check(clamped.fadeIn == 70);
    check(clamped.fadeOut == 30);
    check(withFadesClamped(makeSegment(0, 100, 0, 500, 0)).fadeIn == 100);
    check(withFadesClamped(makeSegment(0, 100, 0, -5, -5)).fadeOut == 0);
};
} // namespace SegmentTests
