#include <EDrums/Timeline/Timeline.h>

#include <NanoTest/NanoTest.h>

using namespace nano;
using namespace EDrums;

namespace SegmentHitTestTests
{
constexpr auto sourceLength = FrameCount {100'000};

// Ten frames a point from frame 0, so a frame's x is a tenth of it.
TimeAxis makeAxis()
{
    auto axis = TimeAxis();
    axis.setWidth(1000.f);
    axis.setContentLength(sourceLength);
    axis.setFramesPerPoint(10.0);
    return axis;
}

// Points 100 to 500 with handles at 120 and 460, and points 600 to 900.
EditList makeEdit()
{
    return *EditList::fromSegments(
        sourceLength,
        {{.source = {0, 4000}, .timelineStart = 1000, .fadeIn = 200, .fadeOut = 400},
         {.source = {5000, 3000}, .timelineStart = 6000}});
}

SegmentHit hitAt(float x, float y, const EditList& edit = makeEdit())
{
    return hitTestSegments(edit, makeAxis(), x, y);
}

auto tBody = test("SegmentHitTest/findsTheBodyUnderThePoint") = []
{
    check(hitAt(300.f, 40.f) == SegmentHit {0, SegmentPart::Body});
    check(hitAt(700.f, 40.f) == SegmentHit {1, SegmentPart::Body});
    check(!hitAt(550.f, 40.f).isHit());
    check(!hitAt(50.f, 40.f).isHit());
};

auto tEdges = test("SegmentHitTest/findsEdgesWithinTheTolerance") = []
{
    check(hitAt(103.f, 40.f) == SegmentHit {0, SegmentPart::StartEdge});
    check(hitAt(497.f, 40.f) == SegmentHit {0, SegmentPart::EndEdge});
    check(hitAt(503.f, 40.f) == SegmentHit {0, SegmentPart::EndEdge});
    check(hitAt(106.f, 40.f) == SegmentHit {0, SegmentPart::Body});
};

auto tFadeHandles = test("SegmentHitTest/findsFadeHandlesAlongTheTop") = []
{
    check(hitAt(121.f, 3.f) == SegmentHit {0, SegmentPart::FadeIn});
    check(hitAt(458.f, 2.f) == SegmentHit {0, SegmentPart::FadeOut});
    check(hitAt(121.f, 40.f) == SegmentHit {0, SegmentPart::Body});
};

auto tHandlesFirst = test("SegmentHitTest/handlesComeBeforeEdges") = []
{
    check(hitAt(601.f, 2.f) == SegmentHit {1, SegmentPart::FadeIn});
    check(hitAt(899.f, 2.f) == SegmentHit {1, SegmentPart::FadeOut});
    check(hitAt(601.f, 40.f) == SegmentHit {1, SegmentPart::StartEdge});
};

auto tLatestWins = test("SegmentHitTest/latestStartingOverlappingSegmentWins") = []
{
    auto edit =
        *EditList::fromSegments(sourceLength,
                                {{.source = {0, 2000}, .timelineStart = 1000},
                                 {.source = {10'000, 2000}, .timelineStart = 2000}});

    check(hitAt(250.f, 40.f, edit) == SegmentHit {1, SegmentPart::Body});
    check(hitAt(150.f, 40.f, edit) == SegmentHit {0, SegmentPart::Body});
};

auto tHandleX = test("SegmentHitTest/fadeHandlesSitWhereTheFadesEnd") = []
{
    auto edit = makeEdit();
    auto& segment = edit.getSegments()[0];

    check(getFadeInHandleX(segment, makeAxis()) == 120.f);
    check(getFadeOutHandleX(segment, makeAxis()) == 460.f);
};
} // namespace SegmentHitTestTests
