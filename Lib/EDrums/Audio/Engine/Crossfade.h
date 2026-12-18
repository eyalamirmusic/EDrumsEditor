#pragma once

#include <EDrums/Core/Core.h>

namespace EDrums
{
// A linear crossfade from an old signal to a new one over a fixed number of
// frames. Equal gain (the two weights always sum to 1), so material both share,
// such as the untouched parts of two edits of one recording, passes through at
// its own level instead of swelling as it would under an equal-power curve.
//
// Audio thread: never allocates, locks or throws.
class Crossfade
{
public:
    // Ends any crossfade in progress. Zero frames makes every crossfade instant.
    void setLength(FrameCount frames) noexcept;

    void start() noexcept { progress = 0; }
    void finish() noexcept { progress = length; }
    bool isActive() const noexcept { return progress < length; }

    // The new signal's weight for each of the next frames, advancing; 1 once the
    // crossfade is over.
    void fill(Span<float> newWeights) noexcept;

private:
    FrameCount length = 0;
    FrameCount progress = 0;
};
} // namespace EDrums
