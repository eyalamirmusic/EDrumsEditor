#pragma once

#include <eacp/Core/Utils/Range.h>

#include <algorithm>
#include <cmath>
#include <cstdint>

namespace EDrums
{
// A position or a length in sample frames, at the project's sample rate. Every
// position in the model (source ranges, timeline positions, fades, onsets, hits)
// is one of these.
using FrameCount = std::int64_t;

// A half-open span of frames: [start, start + length).
using FrameRange = eacp::Range<FrameCount>;

// The range from `start` up to, not including, `end`; empty when end <= start.
constexpr FrameRange makeFrameRange(FrameCount start, FrameCount end) noexcept
{
    return {.start = start, .length = std::max(end - start, FrameCount {0})};
}

// The frames both ranges hold; empty (at the later start) when they share none.
constexpr FrameRange getIntersection(const FrameRange& a,
                                     const FrameRange& b) noexcept
{
    auto start = std::max(a.start, b.start);
    return makeFrameRange(start, std::max(start, std::min(a.end(), b.end())));
}

constexpr bool overlaps(const FrameRange& a, const FrameRange& b) noexcept
{
    return !getIntersection(a, b).empty();
}

// The range moved by `offset` frames.
constexpr FrameRange shifted(const FrameRange& range, FrameCount offset) noexcept
{
    return {.start = range.start + offset, .length = range.length};
}

// A position clamped into [0, length].
constexpr FrameCount clampPosition(FrameCount position, FrameCount length) noexcept
{
    return std::clamp(position, FrameCount {0}, std::max(length, FrameCount {0}));
}

inline double framesToSeconds(FrameCount frames, double sampleRate) noexcept
{
    return sampleRate > 0.0 ? (double) frames / sampleRate : 0.0;
}

// The nearest whole frame.
inline FrameCount secondsToFrames(double seconds, double sampleRate) noexcept
{
    return (FrameCount) std::llround(seconds * sampleRate);
}
} // namespace EDrums
