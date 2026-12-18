#include "LanePeaks.h"

namespace EDrums
{
namespace
{
bool areSame(const PeakSegment& a, const PeakSegment& b) noexcept
{
    return a.source == b.source && a.timelineStart == b.timelineStart;
}

bool areSame(const Vector<PeakSegment>& a, const Vector<PeakSegment>& b) noexcept
{
    if (a.size() != b.size())
        return false;

    for (auto index = 0; index < a.size(); ++index)
        if (!areSame(a[index], b[index]))
            return false;

    return true;
}

bool areSame(const PixelColumns& a, const PixelColumns& b) noexcept
{
    return a.frames == b.frames && a.numPixels == b.numPixels;
}
} // namespace

Vector<PeakSegment> toPeakSegments(const EditList& edit)
{
    auto segments = Vector<PeakSegment>();

    for (auto& segment: edit.getSegments())
        segments.add(
            {.source = segment.source, .timelineStart = segment.timelineStart});

    return segments;
}

Vector<PeakSegment> getWholeSourceSegments(FrameCount sourceLength)
{
    if (sourceLength <= 0)
        return {};

    return {{.source = {0, sourceLength}, .timelineStart = 0}};
}

Vector<Peak> getLanePeaks(const PeakCache& cache,
                          const Vector<PeakSegment>& segments,
                          const PixelColumns& columns)
{
    auto peaks = Vector<Peak>(std::max(columns.numPixels, 0));

    for (auto channel = 0; channel < cache.getNumChannels(); ++channel)
        for (auto& segment: segments)
            addSegmentPeaks(cache, channel, segment, columns, peaks);

    return peaks;
}

const Vector<Peak>& LanePeaks::update(const PeakCachePtr& newCache,
                                      const Vector<PeakSegment>& newSegments,
                                      const PixelColumns& newColumns)
{
    if (isCurrent(newCache, newSegments, newColumns))
        return peaks;

    cache = newCache;
    segments = newSegments;
    columns = newColumns;
    peaks =
        cache != nullptr ? getLanePeaks(*cache, segments, columns) : Vector<Peak>();

    return peaks;
}

bool LanePeaks::isCurrent(const PeakCachePtr& newCache,
                          const Vector<PeakSegment>& newSegments,
                          const PixelColumns& newColumns) const noexcept
{
    return cache == newCache && areSame(segments, newSegments)
           && areSame(columns, newColumns);
}
} // namespace EDrums
