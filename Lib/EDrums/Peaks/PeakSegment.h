#pragma once

#include "PeakCache.h"

namespace EDrums
{
// A stretch of a source placed on the timeline: the source frames in `source`
// play from timeline frame `timelineStart` on.
struct PeakSegment
{
    FrameRange source;
    FrameCount timelineStart = 0;
};

FrameRange getTimelineRange(const PeakSegment& segment) noexcept;

// Adds the segment's peaks into every timeline column that shows any of it,
// merged with what the column already holds, so segments placed side by side
// share their boundary columns. Start from empty peaks; `peaks` holds
// timeline.numPixels.
void addSegmentPeaks(const PeakCache& cache,
                     int channel,
                     const PeakSegment& segment,
                     const PixelColumns& timeline,
                     Span<Peak> peaks) noexcept;
} // namespace EDrums
