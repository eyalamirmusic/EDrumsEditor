#include <EDrums/Timeline/Timeline.h>

#include <NanoTest/NanoTest.h>

using namespace nano;
using namespace EDrums;

namespace SegmentDragTests
{
constexpr auto sourceLength = FrameCount {100'000};
constexpr auto splitFrame = FrameCount {40'000};

EditList makeSplitEdit()
{
    auto edit = EditList(sourceLength);
    edit.split(splitFrame);
    return edit;
}

EditList dragTo(int segment, SegmentPart part, FrameCount press, FrameCount frame)
{
    auto drag = SegmentDrag {.original = makeSplitEdit(),
                             .hit = {.segment = segment, .part = part},
                             .pressFrame = press};

    return applyDrag(drag, frame);
}

const Segment& getSegment(const EditList& edit, int index)
{
    return edit.getSegments()[index];
}

auto tMove = test("SegmentDrag/bodyMovesByThePointersTravel") = []
{
    auto edit = dragTo(1, SegmentPart::Body, 50'000, 51'000);

    check(getSegment(edit, 1).timelineStart == splitFrame + 1000);
    check(getSegment(edit, 1).source.start == splitFrame);
    check(getSegment(edit, 0) == getSegment(makeSplitEdit(), 0));
};

auto tFromOriginal = test("SegmentDrag/resultDependsOnlyOnThePointerNow") = []
{
    auto drag = SegmentDrag {.original = makeSplitEdit(),
                             .hit = {.segment = 1, .part = SegmentPart::Body},
                             .pressFrame = 50'000};

    applyDrag(drag, 90'000);

    check(applyDrag(drag, 50'500) == dragTo(1, SegmentPart::Body, 50'000, 50'500));
    check(applyDrag(drag, 50'000) == makeSplitEdit());
};

auto tFadeIn = test("SegmentDrag/fadeInFollowsThePointer") = []
{
    check(getSegment(dragTo(0, SegmentPart::FadeIn, 100, 600), 0).fadeIn == 500);
    check(getSegment(dragTo(0, SegmentPart::FadeIn, 100, 0), 0).fadeIn == 0);
};

auto tFadeOut = test("SegmentDrag/fadeOutGrowsDraggedLeft") = []
{
    auto edit = dragTo(0, SegmentPart::FadeOut, splitFrame, splitFrame - 1000);

    check(getSegment(edit, 0).fadeOut == 1000);
    check(getSegment(dragTo(0, SegmentPart::FadeOut, splitFrame, splitFrame + 50), 0)
              .fadeOut
          == 0);
};

auto tTrimStart = test("SegmentDrag/startEdgeTrimsTheSource") = []
{
    auto edit = dragTo(1, SegmentPart::StartEdge, splitFrame, splitFrame + 5000);

    check(getSegment(edit, 1).timelineStart == splitFrame + 5000);
    check(getSegment(edit, 1).source.start == splitFrame + 5000);
    check(getSegment(edit, 1).getTimelineEnd() == sourceLength);
};

auto tTrimEnd = test("SegmentDrag/endEdgeTrimsTheSource") = []
{
    auto edit = dragTo(0, SegmentPart::EndEdge, splitFrame, splitFrame - 2000);

    check(getSegment(edit, 0).getTimelineEnd() == splitFrame - 2000);
    check(getSegment(edit, 0).timelineStart == 0);
};

auto tNoHit = test("SegmentDrag/aDragOnNothingChangesNothing") = []
{
    check(dragTo(-1, SegmentPart::None, 0, 5000) == makeSplitEdit());
    check(dragTo(7, SegmentPart::Body, 0, 5000) == makeSplitEdit());
};

auto tFindMoved = test("SegmentDrag/findsTheMovedSegmentAfterItIsResorted") = []
{
    auto drag = SegmentDrag {.original = makeSplitEdit(),
                             .hit = {.segment = 0, .part = SegmentPart::Body},
                             .pressFrame = 0};
    auto result = applyDrag(drag, 50'000);

    check(result.getSegments()[1].source.start == 0);
    check(findDraggedSegment(drag, result) == 1);
};

auto tFindTrimmed = test("SegmentDrag/findsTheTrimmedSegment") = []
{
    auto drag = SegmentDrag {.original = makeSplitEdit(),
                             .hit = {.segment = 1, .part = SegmentPart::StartEdge},
                             .pressFrame = splitFrame};

    check(findDraggedSegment(drag, applyDrag(drag, splitFrame + 3000)) == 1);
    check(findDraggedSegment({}, makeSplitEdit()) == -1);
};

auto tDescriptions = test("SegmentDrag/describesEachKindOfDrag") = []
{
    check(describeDrag(SegmentPart::Body) == "Move segment");
    check(describeDrag(SegmentPart::FadeOut) == "Fade out");
    check(describeDrag(SegmentPart::None).empty());
};

// Lines every 24000 frames: quarter notes at 120 bpm and 48 kHz.
Grid makeBeatGrid()
{
    return {TempoMap::fixed(120.0), 48000.0, GridDivision::Beat};
}

FrameCount snapTo(SegmentPart part, FrameCount press, FrameCount frame)
{
    auto drag = SegmentDrag {.original = makeSplitEdit(),
                             .hit = {.segment = 1, .part = part},
                             .pressFrame = press};

    return snapDragFrame(drag, frame, makeBeatGrid());
}

auto tSnapMove = test("SegmentDrag/snapPutsAMovedSegmentsStartOnTheGrid") = []
{
    auto frame = snapTo(SegmentPart::Body, 50'000, 59'000);
    auto edit = dragTo(1, SegmentPart::Body, 50'000, frame);

    check(getSegment(edit, 1).timelineStart == 48'000);
};

auto tSnapEdge = test("SegmentDrag/snapPutsATrimmedEdgeOnTheGrid") = []
{
    auto frame = snapTo(SegmentPart::EndEdge, 99'000, 95'000);
    auto edit = dragTo(1, SegmentPart::EndEdge, 99'000, frame);

    check(getSegment(edit, 1).getTimelineEnd() == 96'000);
};

auto tSnapFade = test("SegmentDrag/fadesAreNotSnapped") = []
{ check(snapTo(SegmentPart::FadeIn, 41'000, 43'210) == 43'210); };
} // namespace SegmentDragTests
