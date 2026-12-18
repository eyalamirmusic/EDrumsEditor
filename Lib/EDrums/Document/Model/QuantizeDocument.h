#pragma once

#include <EDrums/Quantize/Quantize.h>

#include <Miro/Reflect.h>

namespace EDrums
{
struct QuantizeSettingsDocument
{
    bool operator==(const QuantizeSettingsDocument&) const = default;

    double strength = 1.0;
    FrameCount captureWindow = unlimitedFrames;
    FrameCount crossfadeLength = 0;
    FrameCount maxFillLength = unlimitedFrames;
    FrameCount minSegmentLength = 0;

    MIRO_REFLECT(
        strength, captureWindow, crossfadeLength, maxFillLength, minSegmentLength)
};

QuantizeSettingsDocument toDocument(const QuantizeSettings& settings) noexcept;
QuantizeSettings fromDocument(const QuantizeSettingsDocument& document) noexcept;
} // namespace EDrums
