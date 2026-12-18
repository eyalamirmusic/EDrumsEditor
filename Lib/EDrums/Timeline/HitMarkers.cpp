#include "HitMarkers.h"

#include <algorithm>
#include <cmath>

namespace EDrums
{
namespace
{
std::optional<FrameCount> findInLatestSegment(const EditList& edit,
                                              FrameCount sourceFrame) noexcept
{
    auto& segments = edit.getSegments();

    for (auto index = segments.size() - 1; index >= 0; --index)
        if (segments[index].source.contains(sourceFrame))
            return sourceFrame - segments[index].getSourceOffset();

    return std::nullopt;
}

// The edit's segments by where their source starts, to find the one cut at a
// hit without searching them all.
class SegmentsBySourceStart
{
public:
    explicit SegmentsBySourceStart(const EditList& editToUse)
        : edit(editToUse)
    {
        for (auto index = 0; index < edit.getNumSegments(); ++index)
            order.add(index);

        std::ranges::sort(order, {}, [this](int index) { return getStart(index); });
    }

    const Segment* findStartingAt(FrameCount sourceFrame) const noexcept
    {
        auto found = std::ranges::lower_bound(
            order, sourceFrame, {}, [this](int index) { return getStart(index); });

        if (found == order.end() || getStart(*found) != sourceFrame)
            return nullptr;

        return &edit.getSegments()[*found];
    }

private:
    FrameCount getStart(int index) const noexcept
    {
        return edit.getSegments()[index].source.start;
    }

    const EditList& edit;
    Vector<int> order;
};

std::optional<FrameCount> findOnset(const EditList& edit,
                                    const SegmentsBySourceStart& segments,
                                    const Hit& hit) noexcept
{
    auto* cutAtHit = segments.findStartingAt(hit.cutPoint);

    if (cutAtHit != nullptr && cutAtHit->source.contains(hit.position))
        return hit.position - cutAtHit->getSourceOffset();

    return findInLatestSegment(edit, hit.position);
}
} // namespace

std::optional<FrameCount> findHitOnsetFrame(const EditList& edit,
                                            const Hit& hit) noexcept
{
    return findOnset(edit, SegmentsBySourceStart(edit), hit);
}

Vector<HitMarker> placeHitMarkers(const Vector<Hit>& hits, const EditList& edit)
{
    auto segments = SegmentsBySourceStart(edit);
    auto markers = Vector<HitMarker>();

    for (auto index = 0; index < hits.size(); ++index)
    {
        auto& hit = hits[index];

        if (auto onset = findOnset(edit, segments, hit))
            markers.add({.hit = index,
                         .cut = *onset - (hit.position - hit.cutPoint),
                         .onset = *onset,
                         .triggerTrack = hit.triggerTrack});
    }

    return markers;
}

int findHitMarkerAt(const Vector<HitMarker>& markers,
                    const TimeAxis& axis,
                    float x,
                    float tolerance) noexcept
{
    auto nearest = -1;
    auto nearestDistance = tolerance;

    for (auto& marker: markers)
    {
        auto distance = std::abs(axis.frameToX(marker.onset) - x);

        if (distance <= nearestDistance)
        {
            nearest = marker.hit;
            nearestDistance = distance;
        }
    }

    return nearest;
}
} // namespace EDrums
