#include "Crossfade.h"

namespace EDrums
{
void Crossfade::setLength(FrameCount frames) noexcept
{
    length = std::max(frames, FrameCount {0});
    finish();
}

void Crossfade::fill(Span<float> newWeights) noexcept
{
    for (auto& weight: newWeights)
    {
        if (isActive())
            weight = (float) (((double) progress++ + 0.5) / (double) length);
        else
            weight = 1.f;
    }
}
} // namespace EDrums
