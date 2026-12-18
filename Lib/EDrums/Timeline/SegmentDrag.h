#pragma once

#include "SegmentHitTest.h"

#include <EDrums/Timing/Grid.h>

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

// The pointer frame that puts what the drag moves on the grid line nearest to
// where `frame` would put it: a moved segment's start, or the trimmed edge.
// Fades are not snapped, so their drags keep `frame`.
FrameCount
    snapDragFrame(const SegmentDrag& drag, FrameCount frame, const Grid& grid);

// Where the dragged segment is in the edit the drag gave, which a move may have
// re-sorted: -1 when it is not there.
int findDraggedSegment(const SegmentDrag& drag, const EditList& result);

// What the drag does, for the undo history: "Move segment", "Trim start", ...
std::string describeDrag(SegmentPart part);
} // namespace EDrums
