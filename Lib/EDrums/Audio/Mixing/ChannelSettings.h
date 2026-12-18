#pragma once

#include <EDrums/Core/Core.h>

namespace EDrums
{
// How one channel of the mix is heard: its fader and its mute and solo buttons.
struct ChannelSettings
{
    bool operator==(const ChannelSettings&) const = default;

    float gainDecibels = 0.f;
    bool muted = false;
    bool soloed = false;
};

bool isAnySoloed(Span<const ChannelSettings> channels) noexcept;

// The linear gain a channel plays at. Silent when it is muted, or when another
// channel is soloed and this one is not; mute wins over solo.
float getAudibleGain(const ChannelSettings& channel, bool anySoloed) noexcept;
} // namespace EDrums
