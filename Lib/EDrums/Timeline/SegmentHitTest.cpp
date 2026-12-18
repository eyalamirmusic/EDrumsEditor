#include "SegmentHitTest.h"

namespace EDrums
{
namespace
{
bool isNear(float x, float target, float tolerance) noexcept
{
    return std::abs(x - target) <= tolerance;
}

SegmentPart hitTestFadeHandles(const Segment& segment,
                               const TimeAxis& axis,
                               float x,
                               float yInLane,
                               const SegmentHitSizes& sizes) noexcept
{
    auto halfSize = sizes.fadeHandleSize / 2.f;

    if (yInLane < 0.f || yInLane > sizes.fadeHandleSize)
        return SegmentPart::None;

    if (isNear(x, getFadeOutHandleX(segment, axis), halfSize))
        return SegmentPart::FadeOut;

    if (isNear(x, getFadeInHandleX(segment, axis), halfSize))
        return SegmentPart::FadeIn;

    return SegmentPart::None;
}

SegmentPart hitTestEdges(const Segment& segment,
                         const TimeAxis& axis,
                         float x,
                         const SegmentHitSizes& sizes) noexcept
{
    if (isNear(x, axis.frameToX(segment.getTimelineEnd()), sizes.edgeTolerance))
        return SegmentPart::EndEdge;

    if (isNear(x, axis.frameToX(segment.timelineStart), sizes.edgeTolerance))
        return SegmentPart::StartEdge;

    return SegmentPart::None;
}

bool isOverBody(const Segment& segment, const TimeAxis& axis, float x) noexcept
{
    return x >= axis.frameToX(segment.timelineStart)
           && x < axis.frameToX(segment.getTimelineEnd());
}

template <typename Test>
SegmentHit findLatestSegment(const EditList& edit, Test&& test)
{
    auto& segments = edit.getSegments();

    for (auto index = edit.getNumSegments() - 1; index >= 0; --index)
    {
        auto part = test(segments[index]);

        if (part != SegmentPart::None)
            return {.segment = index, .part = part};
    }

    return {};
}
} // namespace

float getFadeInHandleX(const Segment& segment, const TimeAxis& axis) noexcept
{
    return axis.frameToX(segment.timelineStart + segment.fadeIn);
}

float getFadeOutHandleX(const Segment& segment, const TimeAxis& axis) noexcept
{
    return axis.frameToX(segment.getTimelineEnd() - segment.fadeOut);
}

SegmentHit hitTestSegments(const EditList& edit,
                           const TimeAxis& axis,
                           float x,
                           float yInLane,
                           const SegmentHitSizes& sizes)
{
    auto handle = findLatestSegment(
        edit,
        [&](const Segment& segment)
        { return hitTestFadeHandles(segment, axis, x, yInLane, sizes); });

    if (handle.isHit())
        return handle;

    auto edge = findLatestSegment(edit,
                                  [&](const Segment& segment)
                                  { return hitTestEdges(segment, axis, x, sizes); });

    if (edge.isHit())
        return edge;

    return findLatestSegment(edit,
                             [&](const Segment& segment)
                             {
                                 return isOverBody(segment, axis, x)
                                            ? SegmentPart::Body
                                            : SegmentPart::None;
                             });
}
} // namespace EDrums
