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

HitOnsetDocument toDocument(const HitOnset& onset) noexcept
{
    return {.track = onset.track,
            .position = onset.onset.position,
            .strength = onset.onset.strength,
            .alignedPosition = onset.alignedPosition};
}

HitOnset fromDocument(const HitOnsetDocument& document) noexcept
{
    return {.track = document.track,
            .onset = {.position = document.position, .strength = document.strength},
            .alignedPosition = document.alignedPosition};
}

HitDocument toDocument(const Hit& hit)
{
    return {.onsets = hit.onsets.transform([](const HitOnset& onset)
                                           { return toDocument(onset); }),
            .triggerTrack = hit.triggerTrack,
            .position = hit.position,
            .cutPoint = hit.cutPoint};
}

Hit fromDocument(const HitDocument& document)
{
    return {.onsets = document.onsets.transform([](const HitOnsetDocument& onset)
                                                { return fromDocument(onset); }),
            .triggerTrack = document.triggerTrack,
            .position = document.position,
            .cutPoint = document.cutPoint};
}

Vector<HitDocument> toDocument(const Vector<Hit>& hits)
{
    return hits.transform([](const Hit& hit) { return toDocument(hit); });
}

Vector<Hit> fromDocument(const Vector<HitDocument>& documents)
{
    return documents.transform([](const HitDocument& hit)
                               { return fromDocument(hit); });
}
} // namespace EDrums
