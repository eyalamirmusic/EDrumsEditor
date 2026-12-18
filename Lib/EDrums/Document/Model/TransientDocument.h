#pragma once

#include <EDrums/Transients/Transients.h>

#include <Miro/Reflect.h>

namespace EDrums
{
struct HitSettingsDocument
{
    bool operator==(const HitSettingsDocument&) const = default;

    double windowSeconds = HitSettings {}.windowSeconds;
    double preRollSeconds = HitSettings {}.preRollSeconds;
    float confidentStrength = HitSettings {}.confidentStrength;

    MIRO_REFLECT(windowSeconds, preRollSeconds, confidentStrength)
};

HitSettingsDocument toDocument(const HitSettings& settings) noexcept;
HitSettings fromDocument(const HitSettingsDocument& document) noexcept;

struct TransientSettingsDocument
{
    bool operator==(const TransientSettingsDocument&) const = default;

    HitSettingsDocument hits;
    double maxAmbientDelaySeconds = 0.03;

    MIRO_REFLECT(hits, maxAmbientDelaySeconds)
};

TransientSettingsDocument toDocument(const TransientSettings& settings) noexcept;
TransientSettings fromDocument(const TransientSettingsDocument& document) noexcept;
} // namespace EDrums
