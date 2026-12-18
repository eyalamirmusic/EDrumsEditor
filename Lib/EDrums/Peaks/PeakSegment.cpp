#include "PeakSegment.h"

namespace EDrums
{
FrameRange getTimelineRange(const PeakSegment& segment) noexcept
{
    return {.start = segment.timelineStart, .length = segment.source.length};
}

void addSegmentPeaks(const PeakCache& cache,
                     int channel,
                     const PeakSegment& segment,
                     const PixelColumns& timeline,
                     Span<Peak> peaks) noexcept
{
    auto segmentFrames = getTimelineRange(segment);
    auto timelineToSource = segment.source.start - segment.timelineStart;
    auto columns = getColumnsShowing(timeline, segmentFrames);
    auto endColumn = std::min(columns.end(), peaks.size());

    for (auto column = columns.start; column < endColumn; ++column)
    {
        auto shown =
            getIntersection(getColumnFrames(timeline, column), segmentFrames);
        peaks[column].add(cache.getPeak(channel, shifted(shown, timelineToSource)));
    }
}
} // namespace EDrums
