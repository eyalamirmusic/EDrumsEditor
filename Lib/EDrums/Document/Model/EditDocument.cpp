#include "EditDocument.h"

namespace EDrums
{
SegmentDocument toDocument(const Segment& segment) noexcept
{
    return {.sourceStart = segment.source.start,
            .sourceLength = segment.source.length,
            .timelineStart = segment.timelineStart,
            .fadeIn = segment.fadeIn,
            .fadeOut = segment.fadeOut};
}

Segment fromDocument(const SegmentDocument& document) noexcept
{
    return {
        .source = {.start = document.sourceStart, .length = document.sourceLength},
        .timelineStart = document.timelineStart,
        .fadeIn = document.fadeIn,
        .fadeOut = document.fadeOut};
}

EditDocument toDocument(const EditList& list)
{
    return {.sourceLength = list.getSourceLength(),
            .segments = list.getSegments().transform(
                [](const Segment& segment) { return toDocument(segment); })};
}

std::optional<EditList> fromDocument(const EditDocument& document)
{
    return EditList::fromSegments(
        document.sourceLength,
        document.segments.transform([](const SegmentDocument& segment)
                                    { return fromDocument(segment); }));
}
} // namespace EDrums
