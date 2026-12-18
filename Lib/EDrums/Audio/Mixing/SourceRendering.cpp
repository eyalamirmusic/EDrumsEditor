#include "SourceRendering.h"

namespace EDrums
{
int getSourceChannelFor(int outputChannel, int numSourceChannels) noexcept
{
    if (numSourceChannels == 1)
        return 0;

    return outputChannel < numSourceChannels ? outputChannel : -1;
}

bool isSilent(const MS::Smoother& gain) noexcept
{
    return !gain.isSmoothing() && gain.getCurrent() == 0.f;
}

void fillGains(MS::Smoother& gain,
               Span<const float> envelope,
               Span<float> gains) noexcept
{
    for (auto frame = 0; frame < gains.size(); ++frame)
        gains[frame] = gain.next() * envelope[frame];
}

void addWithGains(Span<const float> audio,
                  Span<const float> gains,
                  Span<float> output) noexcept
{
    for (auto frame = 0; frame < output.size(); ++frame)
        output[frame] += audio[frame] * gains[frame];
}

void crossfadeInto(Span<const float> from,
                   Span<const float> newWeights,
                   Span<float> to) noexcept
{
    for (auto frame = 0; frame < to.size(); ++frame)
        to[frame] = from[frame] + (to[frame] - from[frame]) * newWeights[frame];
}
} // namespace EDrums
