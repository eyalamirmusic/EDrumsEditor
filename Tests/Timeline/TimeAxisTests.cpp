#include <EDrums/Timeline/Timeline.h>

#include <eacp/Core/Maths/Constants.h>

#include <NanoTest/NanoTest.h>

using namespace nano;
using namespace EDrums;

namespace TimeAxisTests
{
TimeAxis makeAxis(float width, FrameCount length, double framesPerPoint)
{
    auto axis = TimeAxis();
    axis.setWidth(width);
    axis.setContentLength(length);
    axis.setFramesPerPoint(framesPerPoint);
    return axis;
}

auto tConversion = test("TimeAxis/convertsBetweenFramesAndPoints") = []
{
    auto axis = makeAxis(1000.f, 1'000'000, 100.0);
    axis.scrollTo(5000.0);

    check(axis.frameToX(5000) == 0.f);
    check(axis.frameToX(15000) == 100.f);
    check(axis.xToFrame(100.f) == 15000);
    check(axis.xToFrame(100.4f) == 15040);
    check(axis.framesToPoints(250) == 2.5f);
    check(axis.pointsToFrames(2.5f) == 250);
};

auto tNeverBeforeZero = test("TimeAxis/framesNeverGoBeforeZero") = []
{
    auto axis = makeAxis(1000.f, 1'000'000, 100.0);

    check(axis.xToFrame(-50.f) == 0);
    axis.scrollTo(-1000.0);
    check(axis.getStart() == 0.0);
};

auto tVisibleRange = test("TimeAxis/visibleRangeCoversTheWidth") = []
{
    auto axis = makeAxis(1000.f, 1'000'000, 100.0);
    axis.scrollTo(2500.5);

    check(axis.getVisibleRange() == FrameRange {2500, 100'001});
    check(axis.getColumns().numPixels == 1000);
    check(eacp::Maths::nearlyEqual(axis.getColumnsOrigin(), -0.005f));
};

auto tZoomAnchor = test("TimeAxis/zoomKeepsTheAnchorInPlace") = []
{
    auto axis = makeAxis(1000.f, 10'000'000, 100.0);
    axis.scrollTo(100'000.0);

    auto anchorFrame = axis.xToExactFrame(400.f);
    axis.zoomAround(2.0, 400.f);

    check(axis.getFramesPerPoint() == 50.0);
    check(axis.xToExactFrame(400.f) == anchorFrame);

    axis.zoomAround(0.25, 400.f);

    check(axis.getFramesPerPoint() == 200.0);
    check(axis.xToExactFrame(400.f) == anchorFrame);
};

auto tZoomLimits = test("TimeAxis/zoomStaysWithinItsLimits") = []
{
    auto axis = makeAxis(1000.f, 10'000'000, 100.0);

    axis.zoomAround(1e9, 0.f);
    check(axis.getFramesPerPoint() == TimeAxis::minFramesPerPoint);

    axis.zoomAround(1e-9, 0.f);
    check(axis.getFramesPerPoint() == TimeAxis::maxFramesPerPoint);
};

auto tScrollLimit = test("TimeAxis/scrollStopsHalfAWidthPastTheEnd") = []
{
    auto axis = makeAxis(1000.f, 200'000, 100.0);

    axis.scrollByPoints(10'000.f);
    check(axis.getStart() == 150'000.0);

    axis.scrollByPoints(-500.f);
    check(axis.getStart() == 100'000.0);
};

auto tShortContent = test("TimeAxis/shortContentDoesNotScroll") = []
{
    auto axis = makeAxis(1000.f, 20'000, 100.0);

    axis.scrollByPoints(100.f);
    check(axis.getStart() == 0.0);
};

auto tZoomToFit = test("TimeAxis/zoomToFitShowsTheWholeContent") = []
{
    auto axis = makeAxis(1000.f, 480'000, 10.0);
    axis.scrollTo(1000.0);
    axis.zoomToFit();

    check(axis.getStart() == 0.0);
    check(axis.getFramesPerPoint() == 480.0);
    check(axis.frameToX(480'000) == 1000.f);
};

auto tScrollToShow = test("TimeAxis/scrollToShowTurnsAPage") = []
{
    auto axis = makeAxis(1000.f, 1'000'000, 100.0);

    axis.scrollToShow(50'000);
    check(axis.getStart() == 0.0);

    axis.scrollToShow(100'000);
    check(axis.getStart() == 100'000.0);

    axis.scrollToShow(20'000);
    check(axis.getStart() == 20'000.0);
};
} // namespace TimeAxisTests
