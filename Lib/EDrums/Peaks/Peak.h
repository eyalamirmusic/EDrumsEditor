#pragma once

#include "../Core/Core.h"

namespace EDrums
{
// The extremes and energy of a run of frames of one channel. Default
// constructed it covers no frames; add() merges two runs as if they were one.
struct Peak
{
    bool isEmpty() const noexcept { return numFrames == 0; }
    float getRms() const noexcept;

    void add(const Peak& other) noexcept;

    bool operator==(const Peak& other) const = default;

    float min = 0.f;
    float max = 0.f;
    double sumOfSquares = 0.0;
    FrameCount numFrames = 0;
};

// A peak stored in a cache level, where every bucket covers the same number of
// frames, so the count is the level's rather than the bucket's.
struct PeakBucket
{
    bool operator==(const PeakBucket& other) const = default;

    float min = 0.f;
    float max = 0.f;
    float sumOfSquares = 0.f;
};

Peak summariseSamples(const float* samples, FrameCount numFrames) noexcept;

Peak toPeak(const PeakBucket& bucket, FrameCount framesPerBucket) noexcept;
PeakBucket toBucket(const Peak& peak) noexcept;
} // namespace EDrums
