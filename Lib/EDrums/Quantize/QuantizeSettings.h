#pragma once

#include <EDrums/Core/Core.h>

#include <limits>

namespace EDrums
{
// A length no limit reaches.
constexpr auto unlimitedFrames = std::numeric_limits<FrameCount>::max();

// How quantize moves hits and joins what it moved. The grid itself (division,
// swing) is passed alongside as a Grid. Lengths are in frames at the project's
// sample rate.
struct QuantizeSettings
{
    // How far each hit moves toward its grid line: 0 leaves it, 1 puts it on it.
    double strength = 1.0;

    // Only hits whose onset lies at most this far from their nearest line move.
    FrameCount captureWindow = unlimitedFrames;

    // The equal-power crossfade at every join quantize makes. It ends at or
    // before the next hit's onset, so it is shortened to fit that hit's pre-roll.
    FrameCount crossfadeLength = 0;

    // The most a segment's tail is lengthened to close a gap. A longer gap is
    // left open, with the tail faded out.
    FrameCount maxFillLength = unlimitedFrames;

    // Moving hits never brings one closer than this to the previous one, nor
    // closer than they were to begin with.
    FrameCount minSegmentLength = 0;
};

// Full strength, any distance, 5 ms crossfades, fills up to 100 ms and
// segments of at least 20 ms, at the sample rate.
QuantizeSettings getDefaultQuantizeSettings(double sampleRate) noexcept;
} // namespace EDrums
