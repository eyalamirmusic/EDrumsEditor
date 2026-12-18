#include "TransientDocument.h"

namespace EDrums
{
HitSettingsDocument toDocument(const HitSettings& settings) noexcept
{
    return {.windowSeconds = settings.windowSeconds,
            .preRollSeconds = settings.preRollSeconds,
            .confidentStrength = settings.confidentStrength};
}

HitSettings fromDocument(const HitSettingsDocument& document) noexcept
{
    return {.windowSeconds = document.windowSeconds,
            .preRollSeconds = document.preRollSeconds,
            .confidentStrength = document.confidentStrength};
}

TransientSettingsDocument toDocument(const TransientSettings& settings) noexcept
{
    return {.hits = toDocument(settings.hits),
            .maxAmbientDelaySeconds = settings.maxAmbientDelaySeconds};
}

TransientSettings fromDocument(const TransientSettingsDocument& document) noexcept
{
    return {.hits = fromDocument(document.hits),
            .maxAmbientDelaySeconds = document.maxAmbientDelaySeconds};
}
} // namespace EDrums
