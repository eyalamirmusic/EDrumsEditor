#pragma once

#include <EDrums/Edit/Edit.h>
#include <EDrums/Peaks/Peaks.h>

namespace EDrums
{
// What a drum track's lane draws: each segment of the shared edit, a stretch of
// the track's own source.
Vector<PeakSegment> toPeakSegments(const EditList& edit);

// What a guide track's lane draws: its whole source, where it was recorded.
Vector<PeakSegment> getWholeSourceSegments(FrameCount sourceLength);

// A peak per column for the segments, every channel merged into one; empty
// peaks where no segment shows.
Vector<Peak> getLanePeaks(const PeakCache& cache,
                          const Vector<PeakSegment>& segments,
                          const PixelColumns& columns);

// One lane's peaks, kept until the cache, the segments or the columns change, so
// a lane repainted for any other reason queries nothing. Message thread only.
class LanePeaks
{
public:
    const Vector<Peak>& update(const PeakCachePtr& cache,
                               const Vector<PeakSegment>& segments,
                               const PixelColumns& columns);

    const Vector<Peak>& getPeaks() const noexcept { return peaks; }

private:
    bool isCurrent(const PeakCachePtr& newCache,
                   const Vector<PeakSegment>& newSegments,
                   const PixelColumns& newColumns) const noexcept;

    PeakCachePtr cache;
    Vector<PeakSegment> segments;
    PixelColumns columns;
    Vector<Peak> peaks;
};
} // namespace EDrums
