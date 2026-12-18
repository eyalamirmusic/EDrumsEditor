#include "HitEditing.h"

#include <algorithm>

namespace EDrums
{
namespace
{
bool isValidIndex(const Vector<Hit>& hits, int index) noexcept
{
    return index >= 0 && index < hits.size();
}

void placeHit(Hit& hit, FrameCount position, FrameCount preRoll) noexcept
{
    hit.position = std::max(FrameCount {0}, position);
    hit.cutPoint = getCutPoint(hit.position, preRoll);
}

Vector<Hit> sortedByPosition(Vector<Hit> hits)
{
    hits.stableSort([](const Hit& a, const Hit& b)
                    { return a.position < b.position; });
    return hits;
}

const HitOnset* findEarliestOnset(const Hit& hit, int track) noexcept
{
    return hit.onsets.findIf([track](const HitOnset& onset)
                             { return onset.track == track; });
}
} // namespace

Vector<Hit> addHit(const Vector<Hit>& hits, FrameCount position, FrameCount preRoll)
{
    auto edited = hits;
    placeHit(edited.create(), position, preRoll);
    return sortedByPosition(std::move(edited));
}

Vector<Hit> removeHit(const Vector<Hit>& hits, int index)
{
    auto edited = hits;

    if (isValidIndex(hits, index))
        edited.removeAt(index);

    return edited;
}

Vector<Hit> nudgeHit(const Vector<Hit>& hits,
                     int index,
                     FrameCount offset,
                     FrameCount preRoll)
{
    if (!isValidIndex(hits, index))
        return hits;

    auto edited = hits;
    placeHit(edited[index], edited[index].position + offset, preRoll);
    return sortedByPosition(std::move(edited));
}

Vector<Hit> setTriggerTrack(const Vector<Hit>& hits,
                            int index,
                            int track,
                            FrameCount preRoll)
{
    if (!isValidIndex(hits, index))
        return hits;

    auto* onset = findEarliestOnset(hits[index], track);

    if (onset == nullptr)
        return hits;

    auto edited = hits;
    edited[index].triggerTrack = track;
    placeHit(edited[index], onset->alignedPosition, preRoll);
    return sortedByPosition(std::move(edited));
}

int findNearestHit(const Vector<Hit>& hits, FrameCount position) noexcept
{
    auto distanceTo = [position](const Hit& hit)
    { return std::abs(hit.cutPoint - position); };

    auto nearest = std::ranges::min_element(hits, {}, distanceTo);
    return nearest == hits.end() ? -1 : (int) (nearest - hits.begin());
}
} // namespace EDrums
