#include <EDrums/Timeline/Timeline.h>
#include <TestSupport/TestAudio.h>

#include <NanoTest/NanoTest.h>

using namespace nano;
using namespace EDrums;

namespace LanePeaksTests
{
constexpr auto numFrames = 1000;

// Channel 0 holds 0.5 throughout and channel 1 -0.25.
PeakCachePtr makeCache()
{
    auto buffer = Testing::makeBuffer(
        2, numFrames, [](int channel, int) { return channel == 0 ? 0.5f : -0.25f; });
    auto source = MS::MSampler::makeSample(std::move(buffer), 48000.0);

    return std::make_shared<const PeakCache>(buildPeakCache(source).value());
}

// Twenty columns of a hundred frames each.
PixelColumns makeColumns(FrameCount start = 0)
{
    return {.frames = {start, 2000}, .numPixels = 20};
}

Vector<int> getFilledColumns(const Vector<Peak>& peaks)
{
    auto filled = Vector<int>();

    for (auto column = 0; column < peaks.size(); ++column)
        if (!peaks[column].isEmpty())
            filled.add(column);

    return filled;
}

auto tFromEdit = test("LanePeaks/drumLanesDrawTheEditsSegments") = []
{
    auto edit = EditList(numFrames);
    edit.split(400);
    edit.moveSegment(1, 600);

    auto segments = toPeakSegments(edit);

    check(segments.size() == 2);
    check(segments[1].source == FrameRange {400, 600});
    check(segments[1].timelineStart == 1000);
};

auto tWholeSource = test("LanePeaks/guideLanesDrawTheWholeSource") = []
{
    auto segments = getWholeSourceSegments(numFrames);

    check(segments.size() == 1);
    check(segments[0].source == FrameRange {0, numFrames});
    check(segments[0].timelineStart == 0);
    check(getWholeSourceSegments(0).empty());
};

auto tMergedChannels = test("LanePeaks/mergesEveryChannel") = []
{
    auto peaks =
        getLanePeaks(*makeCache(), getWholeSourceSegments(numFrames), makeColumns());

    check(peaks.size() == 20);
    check(getFilledColumns(peaks).size() == 10);
    check(peaks[0].max == 0.5f);
    check(peaks[0].min == -0.25f);
};

auto tPlaced = test("LanePeaks/segmentsDrawWhereTheyArePlaced") = []
{
    auto segments =
        Vector<PeakSegment> {{.source = {0, 500}, .timelineStart = 1000}};
    auto peaks = getLanePeaks(*makeCache(), segments, makeColumns());

    check(getFilledColumns(peaks) == Vector<int> {10, 11, 12, 13, 14});
};

auto tCached = test("LanePeaks/recomputesOnlyWhenTheInputsChange") = []
{
    auto cache = makeCache();
    auto segments = getWholeSourceSegments(numFrames);
    auto lane = LanePeaks();

    check(lane.update(nullptr, segments, makeColumns()).empty());
    check(getFilledColumns(lane.update(cache, segments, makeColumns())).size()
          == 10);
    check(getFilledColumns(lane.update(cache, segments, makeColumns(500))).size()
          == 5);
    check(getFilledColumns(lane.getPeaks()).size() == 5);
};
} // namespace LanePeaksTests
