#include "HitEditsDocument.h"

namespace EDrums
{
namespace
{
int remapTriggerTrack(int track, Span<const int> trackIndices) noexcept
{
    if (track < 0 || track >= (int) trackIndices.size())
        return Hit::noTrigger;

    auto index = trackIndices[(std::size_t) track];
    return index < 0 ? Hit::noTrigger : index;
}
} // namespace

HitChangeDocument toDocument(const HitChange& change) noexcept
{
    return {.key = change.key,
            .isRemoved = change.isRemoved,
            .triggerTrack = change.triggerTrack,
            .nudge = change.nudge};
}

HitChange fromDocument(const HitChangeDocument& document) noexcept
{
    return {.key = document.key,
            .isRemoved = document.isRemoved,
            .triggerTrack = document.triggerTrack,
            .nudge = document.nudge};
}

bool hasDetectedHits(const HitMap& hits) noexcept
{
    for (auto& track: hits.getTrackOnsets())
        if (!track.onsets.empty())
            return true;

    return false;
}

HitEditsDocument toDocument(const HitMap& hits)
{
    return {.detected = hasDetectedHits(hits),
            .changes = hits.getChanges().transform([](const HitChange& change)
                                                   { return toDocument(change); }),
            .addedHits = hits.getAddedHits()};
}

void restoreHitEdits(HitMap& hits,
                     const HitEditsDocument& document,
                     Span<const int> trackIndices)
{
    auto toChange = [trackIndices](const HitChangeDocument& saved)
    {
        auto change = fromDocument(saved);
        change.triggerTrack = remapTriggerTrack(change.triggerTrack, trackIndices);
        return change;
    };

    hits.setEdits(document.changes.transform(toChange), document.addedHits);
}
} // namespace EDrums
