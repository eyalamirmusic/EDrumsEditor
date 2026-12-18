#include "PeakCache.h"

namespace EDrums
{
namespace
{
FrameCount divideRoundingUp(FrameCount numerator, FrameCount denominator) noexcept
{
    return (numerator + denominator - 1) / denominator;
}
} // namespace

PeakCache::PeakCache(SourceAudio sourceToUse, Vector<PeakChannelLevels> levelsToUse)
    : source(std::move(sourceToUse))
    , levels(std::move(levelsToUse))
{
}

FrameCount PeakCache::getNumFrames() const noexcept
{
    return source != nullptr ? (FrameCount) source->getNumFrames() : 0;
}

int PeakCache::getNumLevels() const noexcept
{
    return levels.empty() ? 0 : levels.front().size();
}

const PeakLevel& PeakCache::getLevel(int channel, int level) const noexcept
{
    return levels[channel][level];
}

Peak PeakCache::getPeak(int channel, FrameRange range) const noexcept
{
    if (channel < 0 || channel >= getNumChannels())
        return {};

    auto sourceRange = getIntersection(range, makeFrameRange(0, getNumFrames()));
    return summarise(channel, getNumLevels() - 1, sourceRange);
}

void PeakCache::fillColumnPeaks(int channel,
                                const PixelColumns& columns,
                                Span<Peak> peaks) const noexcept
{
    auto numColumns = std::min(peaks.size(), columns.numPixels);

    for (auto column = 0; column < numColumns; ++column)
        peaks[column] = getPeak(channel, getColumnFrames(columns, column));
}

Vector<Peak> PeakCache::getColumnPeaks(int channel,
                                       const PixelColumns& columns) const
{
    auto peaks = Vector<Peak>(std::max(columns.numPixels, 0));
    fillColumnPeaks(channel, columns, peaks);
    return peaks;
}

Peak PeakCache::summarise(int channel, int level, FrameRange range) const noexcept
{
    if (range.empty())
        return {};

    if (level < 0)
        return summariseSourceSamples(channel, range);

    auto& peakLevel = levels[channel][level];
    auto framesPerBucket = peakLevel.framesPerBucket;
    auto firstBucket = divideRoundingUp(range.start, framesPerBucket);
    auto endBucket = std::min(range.end() / framesPerBucket,
                              (FrameCount) peakLevel.buckets.size());

    if (firstBucket >= endBucket)
        return summarise(channel, level - 1, range);

    auto firstFrame = firstBucket * framesPerBucket;
    auto endFrame = endBucket * framesPerBucket;

    auto peak =
        summarise(channel, level - 1, makeFrameRange(range.start, firstFrame));
    peak.add(summariseBuckets(peakLevel, firstBucket, endBucket));
    peak.add(summarise(channel, level - 1, makeFrameRange(endFrame, range.end())));

    return peak;
}

Peak PeakCache::summariseBuckets(const PeakLevel& level,
                                 FrameCount firstBucket,
                                 FrameCount endBucket) const noexcept
{
    auto peak = Peak();

    for (auto bucket = firstBucket; bucket < endBucket; ++bucket)
        peak.add(toPeak(level.buckets[(int) bucket], level.framesPerBucket));

    return peak;
}

Peak PeakCache::summariseSourceSamples(int channel, FrameRange range) const noexcept
{
    auto samples = source->getAudio().getChannelPointer(channel);
    return summariseSamples(samples + range.start, range.length);
}
} // namespace EDrums
