#pragma once

#include "TimeAxis.h"

#include <EDrums/Edit/Edit.h>

namespace EDrums
{
// The part of a segment a point on a drum lane lands on: a fade handle, an
// edge or the body.
enum class SegmentPart
{
    None,
    Body,
    StartEdge,
    EndEdge,
    FadeIn,
    FadeOut
};

struct SegmentHit
{
    int segment = -1;
    SegmentPart part = SegmentPart::None;

    bool isHit() const noexcept { return part != SegmentPart::None; }
    bool operator==(const SegmentHit&) const = default;
};

// How large the grabbable parts are, in points. A fade handle is a square of
// fadeHandleSize along the lane's top edge, centred where its fade ends; an edge
// is grabbed within edgeTolerance of it.
struct SegmentHitSizes
{
    float fadeHandleSize = 8.f;
    float edgeTolerance = 4.f;
};

// The x of the handles of a segment's fades: where the fade-in ends and the
// fade-out starts.
float getFadeInHandleX(const Segment& segment, const TimeAxis& axis) noexcept;
float getFadeOutHandleX(const Segment& segment, const TimeAxis& axis) noexcept;

// What a point at `x`, `yInLane` points below a drum lane's top, lands on. Fade
// handles come before edges and edges before bodies; of overlapping segments
// the latest-starting wins, as it does when one is played.
SegmentHit hitTestSegments(const EditList& edit,
                           const TimeAxis& axis,
                           float x,
                           float yInLane,
                           const SegmentHitSizes& sizes = {});
} // namespace EDrums
