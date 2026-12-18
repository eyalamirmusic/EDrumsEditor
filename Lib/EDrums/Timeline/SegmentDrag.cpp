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
