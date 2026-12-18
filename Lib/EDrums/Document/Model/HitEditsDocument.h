#pragma once

#include <EDrums/Groove/Groove.h>

#include <Miro/Reflect.h>

namespace EDrums
{
struct HitChangeDocument
{
    bool operator==(const HitChangeDocument&) const = default;

    FrameCount key = 0;
    bool isRemoved = false;
    int triggerTrack = Hit::noTrigger;
    FrameCount nudge = 0;

    MIRO_REFLECT(key, isRemoved, triggerTrack, nudge)
};

HitChangeDocument toDocument(const HitChange& change) noexcept;
HitChange fromDocument(const HitChangeDocument& document) noexcept;

// The user's edits to the hits, never the hits themselves: detection runs
// again on the loaded audio, and the HitMap applies these on top, as it does
// after any re-run. `detected` says whether it had run, so loading knows to run
// it again.
struct HitEditsDocument
{
    bool operator==(const HitEditsDocument&) const = default;

    bool detected = false;
    Vector<HitChangeDocument> changes;
    Vector<FrameCount> addedHits;

    MIRO_REFLECT(detected, changes, addedHits)
};

HitEditsDocument toDocument(const HitMap& hits);

// Whether the map holds any detected onsets.
bool hasDetectedHits(const HitMap& hits) noexcept;

// The saved edits applied to the map, each chosen trigger track renumbered
// through `trackIndices` (as LoadedTracks has them); a change whose trigger
// track did not load keeps detection's choice.
void restoreHitEdits(HitMap& hits,
                     const HitEditsDocument& document,
                     Span<const int> trackIndices);
} // namespace EDrums
