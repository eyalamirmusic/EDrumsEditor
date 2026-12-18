#include "PeakTestSignals.h"

#include <NanoTest/NanoTest.h>

using namespace nano;
using namespace EDrums;
using namespace EDrums::PeakTesting;

namespace PeakCacheTests
{
constexpr auto numScatteredFrames = 70000;

bool allBucketsAre(const PeakLevel& level, float value)
{
    for (auto& bucket: level.buckets)
    {
        auto peak = toPeak(bucket, level.framesPerBucket);

        if (peak.min != value || peak.max != value || peak.getRms() != value)
            return false;
    }

    return true;
}

bool matchesTheSource(const PeakCache& cache, int channel, FrameRange range)
{
    return matches(cache.getPeak(channel, range),
                   getReferencePeak(cache.getSource(), channel, range));
}

auto tMergesPeaks = test("Peak/addMergesTwoRunsAsOne") = []
{
    auto peak = Peak();
    peak.add({.min = -0.5f, .max = 0.25f, .sumOfSquares = 1.0, .numFrames = 4});
    peak.add({});
    peak.add({.min = -0.25f, .max = 0.75f, .sumOfSquares = 3.0, .numFrames = 12});

    check(peak.min == -0.5f);
    check(peak.max == 0.75f);
    check(peak.numFrames == 16);
    check(peak.getRms() == 0.5f);
};

auto tEmptyPeak = test("Peak/emptyPeakHasNoLevel") = []
{
    auto peak = Peak();

    check(peak.isEmpty());
    check(peak.getRms() == 0.f);
};

auto tLevelSizes = test("PeakCache/defaultLevelsGrowFourfoldFrom256Frames") = []
{
    auto cache = buildCache(makeScatteredSource(1, numScatteredFrames));

    check(cache.getNumLevels() == 4);
    check(cache.getLevel(0, 0).framesPerBucket == 256);
    check(cache.getLevel(0, 1).framesPerBucket == 1024);
    check(cache.getLevel(0, 2).framesPerBucket == 4096);
    check(cache.getLevel(0, 3).framesPerBucket == 16384);
    check(cache.getLevel(0, 3).buckets.size() == numScatteredFrames / 16384);
};

auto tConstantExact = test("PeakCache/constantSignalIsExactAtEveryLevel") = []
{
    auto cache =
        buildCache(makeSource(2, 16384 * 3 + 100, [](int, int) { return 0.5f; }));

    for (auto channel = 0; channel < 2; ++channel)
        for (auto level = 0; level < cache.getNumLevels(); ++level)
            check(allBucketsAre(cache.getLevel(channel, level), 0.5f));

    auto whole = cache.getPeak(1, makeFrameRange(0, cache.getNumFrames()));
    check(whole.min == 0.5f && whole.max == 0.5f && whole.getRms() == 0.5f);
    check(whole.numFrames == cache.getNumFrames());
};

auto tBucketBoundaries =
    test("PeakCache/rangesAcrossBucketBoundariesMatchTheSource") = []
{
    auto cache = buildCache(makeScatteredSource(1, numScatteredFrames));
    auto lengths = {1, 2, 255, 256, 257, 1023, 1025, 4097, 16383, 16385, 50000};

    for (auto start = 0; start < numScatteredFrames; start += 977)
        for (auto length: lengths)
            check(matchesTheSource(cache, 0, {.start = start, .length = length}));
};

auto tAlignedRanges = test("PeakCache/rangesAlignedToEveryLevelMatchTheSource") = []
{
    auto cache = buildCache(makeScatteredSource(1, numScatteredFrames));

    check(matchesTheSource(cache, 0, makeFrameRange(0, 256)));
    check(matchesTheSource(cache, 0, makeFrameRange(1024, 4096)));
    check(matchesTheSource(cache, 0, makeFrameRange(16384, 65536)));
    check(matchesTheSource(cache, 0, makeFrameRange(0, numScatteredFrames)));
};

auto tClipsToSource = test("PeakCache/framesOutsideTheSourceAddNothing") = []
{
    auto cache = buildCache(makeScatteredSource(1, numScatteredFrames));

    check(cache.getPeak(0, makeFrameRange(numScatteredFrames, 90000)).isEmpty());
    check(cache.getPeak(0, makeFrameRange(-500, -1)).isEmpty());
    check(cache.getPeak(0, makeFrameRange(69000, 90000)).numFrames == 1000);
    check(matchesTheSource(cache, 0, makeFrameRange(-500, 300)));
};

auto tMultiChannel = test("PeakCache/everyChannelHasItsOwnPeaks") = []
{
    auto source =
        makeSource(2,
                   20000,
                   [](int channel, int frame)
                   { return channel == 0 ? 0.25f : getScatteredSample(1, frame); });
    auto cache = buildCache(source);
    auto range = makeFrameRange(100, 19000);

    check(cache.getNumChannels() == 2);
    check(cache.getPeak(0, range).max == 0.25f);
    check(matchesTheSource(cache, 1, range));
    check(cache.getPeak(2, range).isEmpty());
};

auto tZoomedIn = test("PeakCache/zoomedInColumnsReadSingleSourceSamples") = []
{
    auto source = makeScatteredSource(1, 5000);
    auto cache = buildCache(source);
    auto columns =
        PixelColumns {.frames = makeFrameRange(1000, 1010), .numPixels = 40};
    auto peaks = cache.getColumnPeaks(0, columns);

    for (auto column = 0; column < columns.numPixels; ++column)
    {
        auto frame = 1000 + column / 4;
        auto sample = getScatteredSample(0, frame);

        check(peaks[column].numFrames == 1);
        check(peaks[column].min == sample && peaks[column].max == sample);
    }
};

auto tBelowFinestLevel = test("PeakCache/columnsFinerThanABucketMatchTheSource") = []
{
    auto cache = buildCache(makeScatteredSource(1, 5000));
    auto columns =
        PixelColumns {.frames = makeFrameRange(130, 4130), .numPixels = 1500};
    auto peaks = cache.getColumnPeaks(0, columns);

    for (auto column = 0; column < columns.numPixels; ++column)
        check(matches(peaks[column],
                      getReferencePeak(
                          cache.getSource(), 0, getColumnFrames(columns, column))));
};

auto tZoomedOut = test("PeakCache/zoomedOutColumnsMatchTheSource") = []
{
    auto cache = buildCache(makeScatteredSource(1, numScatteredFrames));
    auto columns = PixelColumns {.frames = makeFrameRange(37, numScatteredFrames),
                                 .numPixels = 333};
    auto peaks = cache.getColumnPeaks(0, columns);

    for (auto column = 0; column < columns.numPixels; ++column)
        check(matches(peaks[column],
                      getReferencePeak(
                          cache.getSource(), 0, getColumnFrames(columns, column))));
};

auto tCustomLevels = test("PeakCache/customLevelsMatchTheSource") = []
{
    auto source = makeScatteredSource(1, 20000);
    auto options =
        PeakCacheOptions {.framesPerBucket = 64, .levelRatio = 2, .numLevels = 6};
    auto cache = buildPeakCache(source, options).value();

    check(cache.getNumLevels() == 6);
    check(cache.getLevel(0, 5).framesPerBucket == 2048);
    check(matchesTheSource(cache, 0, makeFrameRange(63, 19999)));
};

auto tNoLevels = test("PeakCache/withoutLevelsReadsTheSource") = []
{
    auto source = makeScatteredSource(1, 3000);
    auto cache = buildPeakCache(source, {.numLevels = 0}).value();

    check(cache.getNumLevels() == 0);
    check(matchesTheSource(cache, 0, makeFrameRange(10, 2990)));
};

auto tNullSource = test("PeakCache/nullSourceGivesAnEmptyCache") = []
{
    auto cache = buildPeakCache(nullptr).value();

    check(cache.getNumChannels() == 0);
    check(cache.getNumFrames() == 0);
    check(cache.getPeak(0, makeFrameRange(0, 100)).isEmpty());
};

auto tProgress = test("PeakBuilding/reportsRisingProgressEndingAtOne") = []
{
    auto fractions = Vector<double>();
    auto monitor = PeakBuildMonitor {.onProgress = [&](double fraction)
                                     { fractions.add(fraction); }};

    buildPeakCache(makeScatteredSource(2, 300000), {}, monitor);

    check(fractions.size() > 2);
    check(std::is_sorted(fractions.begin(), fractions.end()));
    check(fractions.back() == 1.0);
};

auto tStops = test("PeakBuilding/stopsWhenTheMonitorSaysSo") = []
{
    auto monitor = PeakBuildMonitor {.shouldStop = [] { return true; }};

    check(!buildPeakCache(makeScatteredSource(1, 300000), {}, monitor));
};
} // namespace PeakCacheTests
