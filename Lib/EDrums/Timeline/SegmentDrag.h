#pragma once

#include "SegmentHitTest.h"

#include <string>

namespace EDrums
{
// A drag of one part of a segment: moving its body, trimming an edge or
// stretching a fade, by however far the pointer has moved since the press.
// Applied to the edit as it was when the drag began, so the result depends only
// on where the pointer is now, never on the path it took.
struct SegmentDrag
{
    EditList original;
    SegmentHit hit;
    FrameCount pressFrame = 0;
};

// The edit with the drag applied for a pointer now at `frame`. The original
// unchanged when the drag hit nothing.
EditList applyDrag(const SegmentDrag& drag, FrameCount frame);

// What the drag does, for the undo history: "Move segment", "Trim start", ...
std::string describeDrag(SegmentPart part);
} // namespace EDrums
