#pragma once

#include <EDrums/Edit/Edit.h>

#include <Miro/Reflect.h>

#include <optional>

namespace EDrums
{
struct SegmentDocument
{
    bool operator==(const SegmentDocument&) const = default;

    FrameCount sourceStart = 0;
    FrameCount sourceLength = 0;
    FrameCount timelineStart = 0;
    FrameCount fadeIn = 0;
    FrameCount fadeOut = 0;

    MIRO_REFLECT(sourceStart, sourceLength, timelineStart, fadeIn, fadeOut)
};

SegmentDocument toDocument(const Segment& segment) noexcept;
Segment fromDocument(const SegmentDocument& document) noexcept;

// The drum group's edit list.
struct EditDocument
{
    bool operator==(const EditDocument&) const = default;

    FrameCount sourceLength = 0;
    Vector<SegmentDocument> segments;

    MIRO_REFLECT(sourceLength, segments)
};

EditDocument toDocument(const EditList& list);

// The list through EditList::fromSegments: nothing when a segment is not valid
// against the saved source length.
std::optional<EditList> fromDocument(const EditDocument& document);
} // namespace EDrums
