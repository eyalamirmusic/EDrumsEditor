#include <EDrums/Edit/Edit.h>

#include <NanoTest/NanoTest.h>

using namespace nano;
using namespace EDrums;

namespace EditListTests
{
const Segment& segmentAt(const EditList& list, int index)
{
    return list.getSegments()[index];
}

// True when the segments' source ranges tile the whole source exactly once.
bool coversSourceOnce(const EditList& list)
{
    auto segments = list.getSegments();
    segments.sort([](auto& a, auto& b) { return a.source.start < b.source.start; });

    auto expectedStart = FrameCount {0};

    for (auto& segment: segments)
    {
        if (segment.source.start != expectedStart)
            return false;

        expectedStart = segment.source.end();
    }

    return expectedStart == list.getSourceLength();
}

EditList makeSplitList(FrameCount sourceLength, FrameCount splitFrame)
{
    auto list = EditList(sourceLength);
    list.split(splitFrame);
    return list;
}

auto tInitial = test("EditList/startsAsOneSegmentOverTheWholeSource") = []
{
    auto list = EditList(1000);

    check(list.getNumSegments() == 1);
    check(segmentAt(list, 0).source == makeFrameRange(0, 1000));
    check(segmentAt(list, 0).timelineStart == 0);
    check(list.getTimelineLength() == 1000);
    check(isValid(list));
    check(coversSourceOnce(list));
};

auto tEmpty = test("EditList/hasNoSegmentsForAnEmptySource") = []
{
    check(EditList(0).getNumSegments() == 0);
    check(EditList().getTimelineLength() == 0);
    check(isValid(EditList()));
};

auto tSplits = test("EditList/splitsASegmentAtATimelineFrame") = []
{
    auto list = EditList(1000);

    check(list.split(400));
    check(list.getNumSegments() == 2);
    check(segmentAt(list, 0).getTimelineRange() == makeFrameRange(0, 400));
    check(segmentAt(list, 1).getTimelineRange() == makeFrameRange(400, 1000));
    check(segmentAt(list, 1).source == makeFrameRange(400, 1000));
    check(isValid(list));
    check(coversSourceOnce(list));
};

auto tSplitEdges = test("EditList/doesNotSplitAtASegmentEdgeOrInAGap") = []
{
    auto list = EditList(1000);

    check(!list.split(0));
    check(!list.split(1000));
    check(!list.split(5000));
    check(list.getNumSegments() == 1);
};

auto tSplitFades = test("EditList/splitKeepsOuterFadesAndAddsNone") = []
{
    auto list = EditList(1000);
    list.setFades(0, 100, 200);
    list.split(500);

    check(segmentAt(list, 0).fadeIn == 100);
    check(segmentAt(list, 0).fadeOut == 0);
    check(segmentAt(list, 1).fadeIn == 0);
    check(segmentAt(list, 1).fadeOut == 200);
};

auto tSplitInsideFade = test("EditList/splitShortensAFadeItCrosses") = []
{
    auto list = EditList(1000);
    list.setFadeIn(0, 300);
    list.split(100);

    check(segmentAt(list, 0).fadeIn == 100);
    check(segmentAt(list, 1).fadeIn == 0);
    check(isValid(list));
};

auto tSplitsOverlapping = test("EditList/splitCutsEverySegmentPlayingTheFrame") = []
{
    auto list = makeSplitList(1000, 500);
    list.moveSegment(1, -100);

    check(list.split(450));
    check(list.getNumSegments() == 4);
    check(isValid(list));
    check(coversSourceOnce(list));
};

auto tMoves = test("EditList/movesASegmentAlongTheTimeline") = []
{
    auto list = makeSplitList(1000, 400);

    check(list.moveSegment(1, 250) == 250);
    check(segmentAt(list, 1).timelineStart == 650);
    check(segmentAt(list, 1).source == makeFrameRange(400, 1000));
    check(list.getTimelineLength() == 1250);
    check(isValid(list));
};

auto tMoveKeepsCoverage = test("EditList/splitAndMoveKeepEverySourceFrameOnce") = []
{
    auto list = EditList(1000);
    list.split(200);
    list.split(500);
    list.split(800);
    list.moveSegment(2, 37);
    list.moveSegment(0, 90);
    list.moveSegment(3, -150);

    check(list.getNumSegments() == 4);
    check(isValid(list));
    check(coversSourceOnce(list));
};

auto tMoveClamps = test("EditList/limitsAMoveToTimelineFrameZero") = []
{
    auto list = makeSplitList(1000, 400);
    list.moveSegment(1, 100);
    auto indices = Vector<int> {0, 1};

    check(list.moveSegments(indices, 50) == 50);
    check(list.moveSegments(indices, -500) == -50);
    check(segmentAt(list, 0).timelineStart == 0);
    check(segmentAt(list, 1).timelineStart == 500);
};

auto tMoveResorts = test("EditList/keepsSegmentsSortedAfterAMove") = []
{
    auto list = makeSplitList(1000, 400);
    list.moveSegment(0, 2000);

    check(segmentAt(list, 0).source.start == 400);
    check(segmentAt(list, 1).source.start == 0);
    check(segmentAt(list, 1).timelineStart == 2000);
    check(isValid(list));
};

auto tMoveOnce = test("EditList/movesARepeatedIndexOnce") = []
{
    auto list = makeSplitList(1000, 400);
    auto indices = Vector<int> {1, 1, 1};

    check(list.moveSegments(indices, 10) == 10);
    check(segmentAt(list, 1).timelineStart == 410);
};

auto tMoveNothing = test("EditList/ignoresAMoveOfNoSegment") = []
{
    auto list = EditList(1000);
    auto before = list;
    auto indices = Vector<int> {-1, 7};

    check(list.moveSegments(indices, 10) == 0);
    check(list == before);
};

auto tFades = test("EditList/clampsFadesToTheSegment") = []
{
    auto list = makeSplitList(1000, 400);

    list.setFades(0, 100, 50);
    check(segmentAt(list, 0).fadeIn == 100);
    check(segmentAt(list, 0).fadeOut == 50);

    list.setFadeOut(0, 1000);
    check(segmentAt(list, 0).fadeOut == 300);

    list.setFadeIn(0, 1000);
    check(segmentAt(list, 0).fadeIn == 400);
    check(segmentAt(list, 0).fadeOut == 0);
    check(isValid(list));
};

auto tExtendsTail = test("EditList/extendsATailWithMoreOfItsSource") = []
{
    auto list = makeSplitList(1000, 400);
    list.moveSegment(1, 100);

    check(list.setTimelineEnd(0, 500) == 500);
    check(segmentAt(list, 0).source == makeFrameRange(0, 500));
    check(segmentAt(list, 0).timelineStart == 0);
    check(isValid(list));
};

auto tTrimsTail = test("EditList/trimsATailAndItsFadeOut") = []
{
    auto list = EditList(1000);
    list.setFades(0, 100, 300);

    check(list.setTimelineEnd(0, 250) == 250);
    check(segmentAt(list, 0).source == makeFrameRange(0, 250));
    check(segmentAt(list, 0).fadeIn == 100);
    check(segmentAt(list, 0).fadeOut == 150);
};

auto tTailLimits = test("EditList/limitsATailToTheSourceAndOneFrame") = []
{
    auto list = makeSplitList(1000, 400);
    list.moveSegment(1, 100);

    check(list.setTimelineEnd(1, 5000) == 1100);
    check(list.setTimelineEnd(1, 0) == 501);
};

auto tExtendsHead = test("EditList/extendsAHeadKeepingItsAudioInPlace") = []
{
    auto list = makeSplitList(1000, 400);
    list.moveSegment(1, 100);

    check(list.setTimelineStart(1, 350) == 350);
    check(segmentAt(list, 1).source == makeFrameRange(250, 1000));
    check(segmentAt(list, 1).getSourceFrameAt(500) == 400);
    check(segmentAt(list, 1).getTimelineEnd() == 1100);
    check(isValid(list));
};

auto tTrimsHead = test("EditList/trimsAHead") = []
{
    auto list = EditList(1000);

    check(list.setTimelineStart(0, 300) == 300);
    check(segmentAt(list, 0).source == makeFrameRange(300, 1000));
    check(segmentAt(list, 0).getSourceFrameAt(300) == 300);
};

auto tHeadLimits = test("EditList/limitsAHeadToTheSourceTimelineAndOneFrame") = []
{
    auto list = makeSplitList(1000, 400);
    list.moveSegment(1, 1000);

    check(list.setTimelineStart(1, 0) == 1000);
    check(segmentAt(list, 1).source == makeFrameRange(0, 1000));

    list.moveSegment(0, -1000);
    check(list.setTimelineStart(0, 5000) == 399);
};

auto tHeadAtZero = test("EditList/limitsAHeadToTimelineFrameZero") = []
{
    auto list = makeSplitList(1000, 400);
    list.moveSegment(1, -300);

    check(list.setTimelineStart(1, -100) == 0);
    check(segmentAt(list, 1).source == makeFrameRange(300, 1000));
    check(isValid(list));
};

auto tRemoves = test("EditList/removesASegment") = []
{
    auto list = makeSplitList(1000, 400);
    list.remove(0);

    check(list.getNumSegments() == 1);
    check(segmentAt(list, 0).source.start == 400);
    check(list.findSegmentAt(100) == -1);

    list.remove(5);
    check(list.getNumSegments() == 1);
};

auto tFinds = test("EditList/findsTheSegmentsPlayingAFrame") = []
{
    auto list = makeSplitList(1000, 400);
    list.moveSegment(1, -100);

    check(list.findSegmentAt(100) == 0);
    check(list.findSegmentAt(350) == 1);
    check(list.findSegmentsAt(350) == Vector<int> {0, 1});
    check(list.findSegmentsAt(-1).empty());
    check(list.findSegmentAt(900) == -1);
};

auto tTimelineLength = test("EditList/measuresTheTimelineToTheLatestEnd") = []
{
    auto list = makeSplitList(1000, 400);
    list.moveSegment(0, 2000);

    check(list.getTimelineLength() == 2400);
};

auto tFromSegments = test("EditList/buildsASortedListFromValidSegments") = []
{
    auto segments =
        Vector<Segment> {{.source = makeFrameRange(500, 1000), .timelineStart = 800},
                         {.source = makeFrameRange(0, 500), .timelineStart = 0}};

    auto list = EditList::fromSegments(1000, segments);

    check(list.has_value());
    check(segmentAt(*list, 0).timelineStart == 0);
    check(segmentAt(*list, 1).timelineStart == 800);
};

auto tRejectsInvalid = test("EditList/refusesSegmentsOutsideTheSource") = []
{
    auto pastTheEnd = Vector<Segment> {{.source = makeFrameRange(500, 1001)}};
    auto fadesTooLong = Vector<Segment> {
        {.source = makeFrameRange(0, 10), .fadeIn = 6, .fadeOut = 5}};

    check(!EditList::fromSegments(1000, pastTheEnd).has_value());
    check(!EditList::fromSegments(1000, fadesTooLong).has_value());
};

auto tUnsorted = test("EditList/validationNeedsSegmentsSortedByTimeline") = []
{
    auto segments =
        Vector<Segment> {{.source = makeFrameRange(0, 10), .timelineStart = 50},
                         {.source = makeFrameRange(10, 20), .timelineStart = 0}};

    check(!isValidEditList(segments, 100));
    segments.stableSort([](auto& a, auto& b)
                        { return a.timelineStart < b.timelineStart; });
    check(isValidEditList(segments, 100));
};

auto tValueType = test("EditList/copiesAsAnIndependentSnapshot") = []
{
    auto list = EditList(1000);
    auto snapshot = list;
    list.split(500);

    check(snapshot.getNumSegments() == 1);
    check(snapshot != list);
};

auto tSourceFrame = test("EditList/findsTheSourceFramePlayedAtATimelineFrame") = []
{
    auto list = EditList(1000);
    list.split(400);
    list.moveSegment(1, 100);

    check(findSourceFrame(list, 50) == FrameCount {50});
    check(findSourceFrame(list, 550) == FrameCount {450});
    check(!findSourceFrame(list, 450).has_value());
    check(!findSourceFrame(list, 1100).has_value());
};
} // namespace EditListTests
