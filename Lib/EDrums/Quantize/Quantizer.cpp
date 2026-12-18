#include "Quantizer.h"

#include <algorithm>
#include <cmath>
#include <cstdlib>
#include <optional>

namespace EDrums
{
namespace
{
// An anchor with where the original edit plays it.
struct Hit
{
    FrameCount getPreRoll() const noexcept { return onset - cut; }

    QuantizeAnchor source;
    FrameCount cut = 0;
    FrameCount onset = 0;
};

// The segments from one hit's cut up to the next hit's, which move together.
// The region before the first hit has no hit and stays where it is.
struct Region
{
    FrameCount getStart() const noexcept { return segments.front().timelineStart; }
    FrameCount getOriginalStart() const noexcept { return getStart() - offset; }

    Segment& getHead() noexcept { return segments.front(); }

    Segment& getTail() noexcept
    {
        auto* tail = &segments.front();

        for (auto& segment: segments)
            if (segment.getTimelineEnd() >= tail->getTimelineEnd())
                tail = &segment;

        return *tail;
    }

    void move(FrameCount offsetToApply) noexcept
    {
        offset = offsetToApply;

        for (auto& segment: segments)
            segment.timelineStart += offset;
    }

    Vector<Segment> segments;
    std::optional<Hit> hit;
    FrameCount offset = 0;
};

std::optional<FrameCount> findTimelineFrame(const EditList& list,
                                            FrameCount sourceFrame) noexcept
{
    for (auto& segment: list.getSegments())
        if (segment.source.contains(sourceFrame))
            return sourceFrame - segment.getSourceOffset();

    return std::nullopt;
}

Vector<Hit> placeHits(const EditList& original, Span<const QuantizeAnchor> anchors)
{
    auto hits = Vector<Hit>();

    for (auto& anchor: anchors)
    {
        auto cut = findTimelineFrame(original, anchor.cut);

        if (!cut || (!hits.empty() && *cut <= hits.back().cut))
            continue;

        auto preRoll = std::max(anchor.onset - anchor.cut, FrameCount {0});
        hits.add({.source = anchor, .cut = *cut, .onset = *cut + preRoll});
    }

    return hits;
}

Vector<Segment> sliceAt(Segment segment, const Vector<FrameCount>& cuts)
{
    auto pieces = Vector<Segment>();

    for (auto index = EA::Vectors::upperBoundIndex(cuts, segment.timelineStart);
         index < cuts.size() && cuts[index] < segment.getTimelineEnd();
         ++index)
    {
        pieces.add(getHeadUpTo(segment, cuts[index]));
        segment = getTailFrom(segment, cuts[index]);
    }

    pieces.add(segment);
    return pieces;
}

Vector<Region> sliceIntoRegions(const EditList& original, const Vector<Hit>& hits)
{
    auto cuts = EA::Vectors::transform(hits, [](const Hit& hit) { return hit.cut; });
    auto regions = Vector<Region>(hits.size() + 1);

    for (auto index = 0; index < hits.size(); ++index)
        regions[index + 1].hit = hits[index];

    for (auto& segment: original.getSegments())
        for (auto& piece: sliceAt(segment, cuts))
            regions[EA::Vectors::upperBoundIndex(cuts, piece.timelineStart)]
                .segments.add(piece);

    return EA::Vectors::filter(
        regions, [](const Region& region) { return !region.segments.empty(); });
}

// The smallest offset that keeps the region at or after frame 0, and at least
// the minimum segment length (or its original distance, if that was less) after
// the previous region, which has already moved.
FrameCount getEarliestOffset(const Vector<Region>& regions,
                             int index,
                             const QuantizeSettings& settings) noexcept
{
    auto start = regions[index].getStart();

    if (index == 0)
        return -start;

    auto& previous = regions[index - 1];
    auto originalDistance = start - previous.getOriginalStart();
    auto distance = std::min(settings.minSegmentLength, originalDistance);

    return previous.getStart() + distance - start;
}

void moveRegions(Vector<Region>& regions,
                 const Grid& grid,
                 const QuantizeSettings& settings,
                 Vector<QuantizeWarning>& warnings)
{
    for (auto index = 0; index < regions.size(); ++index)
    {
        auto& region = regions[index];

        if (!region.hit)
            continue;

        auto wanted = getQuantizeOffset(region.hit->onset, grid, settings);
        auto offset = std::max(wanted, getEarliestOffset(regions, index, settings));

        if (offset != wanted)
            warnings.add({.kind = QuantizeWarningKind::HitTooClose,
                          .position = region.hit->onset + offset});

        region.move(offset);
    }
}

void warnIfFillPlaysOnset(const Segment& before,
                          const Segment& after,
                          FrameCount sourceOnset,
                          Vector<QuantizeWarning>& warnings)
{
    auto filled = makeFrameRange(before.source.end(), after.source.end());

    if (filled.contains(sourceOnset))
        warnings.add({.kind = QuantizeWarningKind::DoubleHit,
                      .position = sourceOnset - after.getSourceOffset()});
}

// Lengthens or trims the earlier region's tail to meet the later region's head,
// overlapping it by a crossfade that ends before the later hit's onset. A gap
// longer than the longest fill is left open, the tail faded out.
void joinRegions(Region& earlier,
                 Region& later,
                 FrameCount sourceLength,
                 const QuantizeSettings& settings,
                 Vector<QuantizeWarning>& warnings)
{
    if (earlier.offset == later.offset)
        return;

    auto& tail = earlier.getTail();
    auto& head = later.getHead();
    auto& hit = *later.hit;
    auto unfilledTail = tail;

    auto crossfade = std::min(settings.crossfadeLength, hit.getPreRoll());
    auto joinEnd = head.timelineStart + crossfade;
    auto fillFits = joinEnd - tail.getTimelineEnd() <= settings.maxFillLength;

    if (fillFits)
    {
        tail = withTimelineEnd(tail, joinEnd, sourceLength);
        tail.fadeOut = crossfade;
    }
    else
    {
        tail = withTimelineEnd(
            tail, tail.getTimelineEnd() + settings.maxFillLength, sourceLength);
        tail.fadeOut = settings.crossfadeLength;
        warnings.add({.kind = QuantizeWarningKind::FillTooLong,
                      .position = tail.getTimelineEnd()});
    }

    tail = withFadesClamped(tail);
    head.fadeIn = crossfade;
    head = withFadesClamped(head);

    warnIfFillPlaysOnset(unfilledTail, tail, hit.source.onset, warnings);
}

Vector<Segment> getSegments(const Vector<Region>& regions)
{
    auto segments = Vector<Segment>();

    for (auto& region: regions)
        segments.addFrom(region.segments);

    return segments;
}
} // namespace

FrameCount getQuantizeOffset(FrameCount onset,
                             const Grid& grid,
                             const QuantizeSettings& settings)
{
    auto distance = grid.getNearestLine(onset).position - onset;

    if (std::llabs(distance) > settings.captureWindow)
        return 0;

    auto strength = std::clamp(settings.strength, 0.0, 1.0);
    return (FrameCount) std::llround(strength * (double) distance);
}

QuantizeResult quantize(const EditList& original,
                        Span<const QuantizeAnchor> anchors,
                        const Grid& grid,
                        const QuantizeSettings& settings)
{
    auto result = QuantizeResult {.edit = original};
    auto sourceLength = original.getSourceLength();
    auto regions = sliceIntoRegions(original, placeHits(original, anchors));

    moveRegions(regions, grid, settings, result.warnings);

    for (auto index = 1; index < regions.size(); ++index)
        joinRegions(regions[index - 1],
                    regions[index],
                    sourceLength,
                    settings,
                    result.warnings);

    if (auto edit = EditList::fromSegments(sourceLength, getSegments(regions)))
        result.edit = std::move(*edit);

    std::ranges::stable_sort(result.warnings, {}, &QuantizeWarning::position);
    return result;
}
} // namespace EDrums
