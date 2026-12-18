#include "QuantizeSettings.h"

namespace EDrums
{
QuantizeSettings getDefaultQuantizeSettings(double sampleRate) noexcept
{
    return {.crossfadeLength = secondsToFrames(0.005, sampleRate),
            .maxFillLength = secondsToFrames(0.1, sampleRate),
            .minSegmentLength = secondsToFrames(0.02, sampleRate)};
}
} // namespace EDrums
