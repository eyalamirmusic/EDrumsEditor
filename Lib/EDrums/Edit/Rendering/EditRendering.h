#pragma once

#include "SourceReader.h"
#include "../Model/EditList.h"

namespace EDrums
{
// Overwrites `output` with one channel of a track as the edit plays it, for
// timeline frames [timelineStart, timelineStart + output.size()): every segment
// there reads its source through `reader`, scaled by its fades, and overlapping
// segments are summed, so their fades crossfade. Gaps are silent. The result is
// the same whatever the block boundaries, and an untouched segment renders its
// source bit for bit.
//
// Audio thread safe: never allocates, locks or throws. To play the edit, call
// it per output channel in place of addSourceToOutput's plain read, then apply
// the channel's gain to what it rendered.
void renderChannel(const EditList& list,
                   SourceReader& reader,
                   int channel,
                   FrameCount timelineStart,
                   Span<float> output) noexcept;
} // namespace EDrums
