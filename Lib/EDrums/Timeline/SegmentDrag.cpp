#include "SegmentDrag.h"

namespace EDrums
{
EditList applyDrag(const SegmentDrag& drag, FrameCount frame)
{
    auto edit = drag.original;
    auto index = drag.hit.segment;

    if (!edit.isValidIndex(index))
        return edit;

    auto& segment = drag.original.getSegments()[index];
    auto offset = frame - drag.pressFrame;

    switch (drag.hit.part)
    {
        case SegmentPart::Body:
            edit.moveSegment(index, offset);
            break;
        case SegmentPart::StartEdge:
            edit.setTimelineStart(index, segment.timelineStart + offset);
            break;
        case SegmentPart::EndEdge:
            edit.setTimelineEnd(index, segment.getTimelineEnd() + offset);
            break;
        case SegmentPart::FadeIn:
            edit.setFadeIn(index, std::max(segment.fadeIn + offset, FrameCount {0}));
            break;
        case SegmentPart::FadeOut:
            edit.setFadeOut(index,
                            std::max(segment.fadeOut - offset, FrameCount {0}));
            break;
        case SegmentPart::None:
            break;
    }

    return edit;
}

namespace
{
std::optional<FrameCount> getSnappedPosition(const Segment& segment,
                                             SegmentPart part) noexcept
{
    switch (part)
    {
        case SegmentPart::Body:
        case SegmentPart::StartEdge:
            return segment.timelineStart;
        case SegmentPart::EndEdge:
            return segment.getTimelineEnd();
        case SegmentPart::FadeIn:
        case SegmentPart::FadeOut:
        case SegmentPart::None:
            break;
    }

    return {};
}
} // namespace

FrameCount snapDragFrame(const SegmentDrag& drag, FrameCount frame, const Grid& grid)
{
    if (!drag.original.isValidIndex(drag.hit.segment))
        return frame;

    auto& segment = drag.original.getSegments()[drag.hit.segment];
    auto position = getSnappedPosition(segment, drag.hit.part);

    if (!position)
        return frame;

    auto moved = *position + frame - drag.pressFrame;
    auto line = grid.getNearestLine(std::max(moved, FrameCount {0}));

    return drag.pressFrame + line.position - *position;
}

int findDraggedSegment(const SegmentDrag& drag, const EditList& result)
{
    if (!drag.original.isValidIndex(drag.hit.segment))
        return -1;

    auto& before = drag.original.getSegments()[drag.hit.segment];

    auto isDragged = [&](const Segment& after)
    {
        auto keepsAudioInPlace = after.getSourceOffset() == before.getSourceOffset();

        switch (drag.hit.part)
        {
            case SegmentPart::Body:
                return after.source == before.source;
            case SegmentPart::StartEdge:
                return keepsAudioInPlace
                       && after.getTimelineEnd() == before.getTimelineEnd();
            case SegmentPart::EndEdge:
            case SegmentPart::FadeIn:
            case SegmentPart::FadeOut:
                return keepsAudioInPlace
                       && after.timelineStart == before.timelineStart;
            case SegmentPart::None:
                break;
        }

        return false;
    };

    for (auto index = 0; index < result.getNumSegments(); ++index)
        if (isDragged(result.getSegments()[index]))
            return index;

    return -1;
}

std::string describeDrag(SegmentPart part)
{
    switch (part)
    {
        case SegmentPart::Body:
            return "Move segment";
        case SegmentPart::StartEdge:
            return "Trim start";
        case SegmentPart::EndEdge:
            return "Trim end";
        case SegmentPart::FadeIn:
            return "Fade in";
        case SegmentPart::FadeOut:
            return "Fade out";
        case SegmentPart::None:
            break;
    }

    return {};
}
} // namespace EDrums
