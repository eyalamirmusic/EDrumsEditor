#include "ChannelSettings.h"

#include <MakeASound/Common/Math.h>

#include <algorithm>

namespace EDrums
{
bool isAnySoloed(Span<const ChannelSettings> channels) noexcept
{
    return std::ranges::any_of(
        channels, [](const ChannelSettings& channel) { return channel.soloed; });
}

float getAudibleGain(const ChannelSettings& channel, bool anySoloed) noexcept
{
    auto silencedBySolo = anySoloed && !channel.soloed;

    if (channel.muted || silencedBySolo)
        return 0.f;

    return MS::Math::decibelsToGain(channel.gainDecibels);
}
} // namespace EDrums
