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

struct HitOnsetDocument
{
    bool operator==(const HitOnsetDocument&) const = default;

    int track = 0;
    FrameCount position = 0;
    float strength = 0.f;
    FrameCount alignedPosition = 0;

    MIRO_REFLECT(track, position, strength, alignedPosition)
};

HitOnsetDocument toDocument(const HitOnset& onset) noexcept;
HitOnset fromDocument(const HitOnsetDocument& document) noexcept;

// A hit as the user left it: placed, nudged or retriggered positions are saved
// as they are, never detected again.
struct HitDocument
{
    bool operator==(const HitDocument&) const = default;

    Vector<HitOnsetDocument> onsets;
    int triggerTrack = Hit::noTrigger;
    FrameCount position = 0;
    FrameCount cutPoint = 0;

    MIRO_REFLECT(onsets, triggerTrack, position, cutPoint)
};

HitDocument toDocument(const Hit& hit);
Hit fromDocument(const HitDocument& document);

Vector<HitDocument> toDocument(const Vector<Hit>& hits);
Vector<Hit> fromDocument(const Vector<HitDocument>& documents);
} // namespace EDrums
