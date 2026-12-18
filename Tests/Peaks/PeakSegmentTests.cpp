#include "PeakTestSignals.h"

#include <NanoTest/NanoTest.h>

using namespace nano;
using namespace EDrums;
using namespace EDrums::PeakTesting;

namespace PeakSegmentTests
{
// The peak of the timeline frames in `range`, read one sample at a time from
// whichever segment plays each frame.
Peak getReferenceTimelinePeak(const SourceAudio& source,
                              const Vector<PeakSegment>& segments,
                              FrameRange range)
{
    auto peak = Peak();

    for (auto& segment: segments)
    {
        auto shown = getIntersection(range, getTimelineRange(segment));
        auto sourceFrames =
            shifted(shown, segment.source.start - segment.timelineStart);
        peak.add(getReferencePeak(source, 0, sourceFrames));
    }

    return peak;
}

Vector<Peak> drawSegments(const PeakCache& cache,
                          const Vector<PeakSegment>& segments,
                          const PixelColumns& timeline)
{
    auto peaks = Vector<Peak>(timeline.numPixels);

    for (auto& segment: segments)
        addSegmentPeaks(cache, 0, segment, timeline, peaks);

    return peaks;
}

bool matchesEveryColumn(const PeakCache& cache,
                        const Vector<PeakSegment>& segments,
                        const PixelColumns& timeline)
{
    auto peaks = drawSegments(cache, segments, timeline);

    for (auto column = 0; column < timeline.numPixels; ++column)
    {
        auto frames = getColumnFrames(timeline, column);
        auto expected =
            getReferenceTimelinePeak(cache.getSource(), segments, frames);

        if (!matches(peaks[column], expected))
            return false;
    }

    return true;
}

auto tWholeView =
    test("PeakSegment/aSegmentFillingTheViewMatchesItsSourceColumns") = []
{
    auto cache = buildCache(makeScatteredSource(1, 60000));
    auto segment =
        PeakSegment {.source = makeFrameRange(5000, 45000), .timelineStart = 100000};
    auto timeline =
        PixelColumns {.frames = getTimelineRange(segment), .numPixels = 517};
    auto sourceColumns = PixelColumns {.frames = segment.source, .numPixels = 517};

    check(drawSegments(cache, {segment}, timeline)
          == cache.getColumnPeaks(0, sourceColumns));
};

auto tAdjacent = test("PeakSegment/adjacentSegmentsShareTheirBoundaryColumn") = []
{
    auto cache = buildCache(makeScatteredSource(1, 60000));
    auto segments = Vector<PeakSegment> {
        {.source = makeFrameRange(30000, 41003), .timelineStart = 0},
        {.source = makeFrameRange(1234, 20000), .timelineStart = 11003}};
    auto timeline =
        PixelColumns {.frames = makeFrameRange(-500, 31000), .numPixels = 401};

    check(matchesEveryColumn(cache, segments, timeline));
};

auto tGap = test("PeakSegment/columnsBetweenSegmentsStayEmpty") = []
{
    auto cache = buildCache(makeScatteredSource(1, 60000));
    auto segments = Vector<PeakSegment> {
        {.source = makeFrameRange(0, 1000), .timelineStart = 0},
        {.source = makeFrameRange(0, 1000), .timelineStart = 3000}};
    auto timeline =
        PixelColumns {.frames = makeFrameRange(0, 4000), .numPixels = 40};
    auto peaks = drawSegments(cache, segments, timeline);

    check(!peaks[9].isEmpty());
    check(peaks[10].isEmpty());
    check(peaks[29].isEmpty());
    check(!peaks[30].isEmpty());
    check(matchesEveryColumn(cache, segments, timeline));
};

auto tZoomedIn = test("PeakSegment/zoomedInSegmentsMatchTheSource") = []
{
    auto cache = buildCache(makeScatteredSource(1, 60000));
    auto segments = Vector<PeakSegment> {
        {.source = makeFrameRange(700, 710), .timelineStart = 50},
        {.source = makeFrameRange(9000, 9020), .timelineStart = 60}};
    auto timeline = PixelColumns {.frames = makeFrameRange(45, 75), .numPixels = 97};

    check(matchesEveryColumn(cache, segments, timeline));
};
} // namespace PeakSegmentTests
