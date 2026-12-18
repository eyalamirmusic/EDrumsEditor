#pragma once

#include "TimeAxis.h"

#include <EDrums/Edit/Edit.h>
#include <EDrums/Transients/Hits/Hit.h>

#include <optional>

namespace EDrums
{
// One hit where the timeline shows it: its cut and its onset at the timeline
// frames the edit plays them, and the track that triggers it.
struct HitMarker
{
    int hit = 0;
    FrameCount cut = 0;
    FrameCount onset = 0;
    int triggerTrack = Hit::noTrigger;

    bool operator==(const HitMarker&) const = default;
};

// Where the edit plays the hit's onset: in the segment that starts at the hit's
// cut, when there is one (as quantize leaves it), else in the latest-starting
// segment that plays it. Empty when no segment does.
std::optional<FrameCount> findHitOnsetFrame(const EditList& edit,
                                            const Hit& hit) noexcept;

// A marker for each hit the edit plays, in the hits' order.
Vector<HitMarker> placeHitMarkers(const Vector<Hit>& hits, const EditList& edit);

// The hit whose marker's onset is nearest x, within `tolerance` points of it;
// -1 when none is.
int findHitMarkerAt(const Vector<HitMarker>& markers,
                    const TimeAxis& axis,
                    float x,
                    float tolerance) noexcept;
} // namespace EDrums
