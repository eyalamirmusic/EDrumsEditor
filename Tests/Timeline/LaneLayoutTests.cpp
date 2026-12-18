#include <EDrums/Timeline/Timeline.h>

#include <NanoTest/NanoTest.h>

using namespace nano;
using namespace EDrums;

namespace LaneLayoutTests
{
LaneLayout makeLayout(int numLanes, float laneHeight, float viewHeight)
{
    auto layout = LaneLayout();
    layout.setNumLanes(numLanes);
    layout.setLaneHeight(laneHeight);
    layout.setViewHeight(viewHeight);
    return layout;
}

auto tStacked = test("LaneLayout/lanesStackInOrder") = []
{
    auto layout = makeLayout(4, 50.f, 120.f);

    check(layout.getContentHeight() == 200.f);
    check(layout.getLane(0) == LaneSpan {.top = 0.f, .height = 50.f});
    check(layout.getLane(3) == LaneSpan {.top = 150.f, .height = 50.f});
    check(layout.getLane(4) == LaneSpan {});
    check(layout.getLane(-1) == LaneSpan {});
};

auto tScrolled = test("LaneLayout/scrollingMovesEveryLaneUp") = []
{
    auto layout = makeLayout(4, 50.f, 120.f);
    layout.scrollBy(30.f);

    check(layout.getLane(1).top == 20.f);
    check(layout.getLaneAt(0.f) == 0);
    check(layout.getLaneAt(25.f) == 1);
};

auto tScrollLimits = test("LaneLayout/scrollStopsAtTheLastLane") = []
{
    auto layout = makeLayout(4, 50.f, 120.f);

    layout.scrollBy(1000.f);
    check(layout.getScroll() == 80.f);

    layout.scrollBy(-1000.f);
    check(layout.getScroll() == 0.f);
};

auto tFits = test("LaneLayout/lanesThatFitDoNotScroll") = []
{
    auto layout = makeLayout(2, 50.f, 120.f);
    layout.scrollBy(10.f);

    check(layout.getScroll() == 0.f);
};

auto tShrinking = test("LaneLayout/removingLanesKeepsTheScrollInRange") = []
{
    auto layout = makeLayout(10, 50.f, 120.f);
    layout.scrollBy(300.f);
    layout.setNumLanes(3);

    check(layout.getScroll() == 30.f);
};

auto tLaneAt = test("LaneLayout/laneAtFindsNoneOutsideTheLanes") = []
{
    auto layout = makeLayout(2, 50.f, 200.f);

    check(layout.getLaneAt(49.9f) == 0);
    check(layout.getLaneAt(50.f) == 1);
    check(layout.getLaneAt(100.f) == -1);
    check(layout.getLaneAt(-1.f) == -1);
};
} // namespace LaneLayoutTests
