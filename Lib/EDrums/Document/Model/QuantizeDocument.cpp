#include "QuantizeDocument.h"

namespace EDrums
{
QuantizeSettingsDocument toDocument(const QuantizeSettings& settings) noexcept
{
    return {.strength = settings.strength,
            .captureWindow = settings.captureWindow,
            .crossfadeLength = settings.crossfadeLength,
            .maxFillLength = settings.maxFillLength,
            .minSegmentLength = settings.minSegmentLength};
}

QuantizeSettings fromDocument(const QuantizeSettingsDocument& document) noexcept
{
    return {.strength = document.strength,
            .captureWindow = document.captureWindow,
            .crossfadeLength = document.crossfadeLength,
            .maxFillLength = document.maxFillLength,
            .minSegmentLength = document.minSegmentLength};
}
} // namespace EDrums
