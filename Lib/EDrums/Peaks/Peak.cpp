#include "Peak.h"

namespace EDrums
{
float Peak::getRms() const noexcept
{
    if (isEmpty())
        return 0.f;

    return (float) std::sqrt(sumOfSquares / (double) numFrames);
}

void Peak::add(const Peak& other) noexcept
{
    if (other.isEmpty())
        return;

    if (isEmpty())
    {
        *this = other;
        return;
    }

    min = std::min(min, other.min);
    max = std::max(max, other.max);
    sumOfSquares += other.sumOfSquares;
    numFrames += other.numFrames;
}

Peak summariseSamples(const float* samples, FrameCount numFrames) noexcept
{
    if (numFrames <= 0)
        return {};

    auto peak = Peak {.min = samples[0], .max = samples[0], .numFrames = numFrames};

    for (auto frame = FrameCount {0}; frame < numFrames; ++frame)
    {
        auto sample = samples[frame];
        peak.min = std::min(peak.min, sample);
        peak.max = std::max(peak.max, sample);
        peak.sumOfSquares += (double) sample * (double) sample;
    }

    return peak;
}

Peak toPeak(const PeakBucket& bucket, FrameCount framesPerBucket) noexcept
{
    return {.min = bucket.min,
            .max = bucket.max,
            .sumOfSquares = (double) bucket.sumOfSquares,
            .numFrames = framesPerBucket};
}

PeakBucket toBucket(const Peak& peak) noexcept
{
    return {
        .min = peak.min, .max = peak.max, .sumOfSquares = (float) peak.sumOfSquares};
}
} // namespace EDrums
