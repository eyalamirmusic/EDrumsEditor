#include "PeakBuilding.h"

namespace EDrums
{
namespace
{
constexpr auto framesPerProgressStep = FrameCount {1} << 16;

PeakLevel makeCoarserLevel(const PeakLevel& finer, int ratio)
{
    auto level = PeakLevel {.framesPerBucket = finer.framesPerBucket * ratio};
    auto numBuckets = finer.buckets.size() / ratio;
    level.buckets.reserve(numBuckets);

    for (auto bucket = 0; bucket < numBuckets; ++bucket)
    {
        auto peak = Peak();

        for (auto index = 0; index < ratio; ++index)
            peak.add(toPeak(finer.buckets[bucket * ratio + index],
                            finer.framesPerBucket));

        level.buckets.add(toBucket(peak));
    }

    return level;
}

class PeakCacheBuild
{
public:
    PeakCacheBuild(SourceAudio sourceToUse,
                   const PeakCacheOptions& options,
                   const PeakBuildMonitor& monitorToUse)
        : source(std::move(sourceToUse))
        , monitor(monitorToUse)
        , framesPerBucket(std::max(options.framesPerBucket, 1))
        , levelRatio(std::max(options.levelRatio, 2))
        , numLevels(std::max(options.numLevels, 0))
        , numFrames(source->getNumFrames())
        , totalFrames(numFrames * source->getNumChannels())
    {
    }

    std::optional<PeakCache> build()
    {
        auto levels = Vector<PeakChannelLevels>();

        for (auto channel = 0; channel < source->getNumChannels(); ++channel)
        {
            auto channelLevels = buildChannel(channel);

            if (!channelLevels)
                return std::nullopt;

            levels.add(std::move(*channelLevels));
        }

        monitor.onProgress(1.0);
        return PeakCache(std::move(source), std::move(levels));
    }

private:
    std::optional<PeakChannelLevels> buildChannel(int channel)
    {
        auto levels = PeakChannelLevels();

        if (numLevels == 0)
            return levels;

        auto finest = buildFinestLevel(channel);

        if (!finest)
            return std::nullopt;

        levels.add(std::move(*finest));

        while (levels.size() < numLevels)
            levels.add(makeCoarserLevel(levels.back(), levelRatio));

        return levels;
    }

    std::optional<PeakLevel> buildFinestLevel(int channel)
    {
        auto samples = source->getAudio().getChannelPointer(channel);
        auto level = PeakLevel {.framesPerBucket = framesPerBucket};
        auto numBuckets = (int) (numFrames / framesPerBucket);
        auto bucketsPerStep =
            (int) std::max(framesPerProgressStep / framesPerBucket, FrameCount {1});

        level.buckets.reserve(numBuckets);

        for (auto bucket = 0; bucket < numBuckets; ++bucket)
        {
            if (bucket % bucketsPerStep == 0 && !reportProgress(channel, bucket))
                return std::nullopt;

            auto start = (FrameCount) bucket * framesPerBucket;
            level.buckets.add(
                toBucket(summariseSamples(samples + start, framesPerBucket)));
        }

        return level;
    }

    bool reportProgress(int channel, int bucket)
    {
        if (monitor.shouldStop())
            return false;

        auto done = (FrameCount) channel * numFrames + bucket * framesPerBucket;
        monitor.onProgress((double) done / (double) totalFrames);
        return true;
    }

    SourceAudio source;
    const PeakBuildMonitor& monitor;
    FrameCount framesPerBucket;
    int levelRatio;
    int numLevels;
    FrameCount numFrames;
    FrameCount totalFrames;
};
} // namespace

std::optional<PeakCache> buildPeakCache(SourceAudio source,
                                        const PeakCacheOptions& options,
                                        const PeakBuildMonitor& monitor)
{
    if (source == nullptr)
    {
        monitor.onProgress(1.0);
        return PeakCache();
    }

    return PeakCacheBuild(std::move(source), options, monitor).build();
}
} // namespace EDrums
