#pragma once

#include "Segment.h"

#include <optional>

namespace EDrums
{
// The edit every drum track shares: which source frames play where on the
// timeline. One list drives the whole drum group, so every edit moves all drum
// tracks together and they stay phase-coherent by construction.
//
// A value type: copying it is a cheap, complete snapshot, which is what undo
// keeps. The segments always satisfy isValidEditList: sorted by timeline start,
// each one valid against the source length. Segments may overlap on the
// timeline; where they do, rendering sums them, so overlapping fades crossfade.
//
// Indices refer to getSegments() as it is before the call; an edit that moves a
// segment re-sorts the list. An out-of-range index leaves the list unchanged.
// Not thread safe: build edits on one thread and hand the audio thread copies.
class EditList
{
public:
    EditList() = default;

    // One segment playing the whole source from timeline frame 0.
    explicit EditList(FrameCount sourceLengthToUse);

    // The segments, sorted, as a list; empty when any of them is not valid
    // against the source length.
    static std::optional<EditList> fromSegments(FrameCount sourceLength,
                                                Vector<Segment> segments);

    FrameCount getSourceLength() const noexcept { return sourceLength; }
    const Vector<Segment>& getSegments() const noexcept { return segments; }
    int getNumSegments() const noexcept { return (int) segments.size(); }
    bool isValidIndex(int index) const noexcept;

    // Where the last segment ends; 0 when there are none.
    FrameCount getTimelineLength() const noexcept;

    // The latest-starting segment that plays the frame, or -1 when none does.
    int findSegmentAt(FrameCount timelineFrame) const noexcept;

    // Every segment that plays the frame, in list order.
    Vector<int> findSegmentsAt(FrameCount timelineFrame) const;

    // Cuts every segment that plays the frame and starts before it in two, the
    // second starting at the frame. The cut itself adds no fade, so an unmoved
    // split renders exactly as before; a fade the cut crosses is shortened to
    // fit its part. False when no segment was cut.
    bool split(FrameCount timelineFrame);

    // Moves the segments along the timeline, each index once however often it
    // is listed. The offset is limited so none starts before frame 0; overlaps
    // are allowed. Returns the offset applied.
    FrameCount moveSegments(Span<const int> indices, FrameCount offset);
    FrameCount moveSegment(int index, FrameCount offset);

    // Fades are clamped to fit the segment: the fade-in first, then the
    // fade-out within what the fade-in leaves.
    void setFades(int index, FrameCount fadeIn, FrameCount fadeOut);
    void setFadeIn(int index, FrameCount fadeIn);
    void setFadeOut(int index, FrameCount fadeOut);

    // Moves the segment's end to the timeline frame, playing more or less of
    // its source; its start and its audio stay where they are. Limited to the
    // source there is, and to at least one frame. Returns the end it got.
    FrameCount setTimelineEnd(int index, FrameCount timelineEnd);

    // Moves the segment's start to the timeline frame, playing more or less of
    // the source before its current start; its end and its audio stay where
    // they are. Limited to the source there is, to timeline frame 0 and to at
    // least one frame. Returns the start it got.
    FrameCount setTimelineStart(int index, FrameCount timelineStart);

    void remove(int index);

    bool operator==(const EditList& other) const = default;

private:
    Segment& getSegment(int index) noexcept { return segments[index]; }
    void sortSegments();

    FrameCount sourceLength = 0;
    Vector<Segment> segments;
};

// True when the segments are sorted by timeline start and each one is valid
// against the source length.
bool isValidEditList(Span<const Segment> segments, FrameCount sourceLength) noexcept;
bool isValid(const EditList& list) noexcept;

// Where the edit plays a source frame: in the earliest segment that holds it;
// empty when no segment does.
std::optional<FrameCount> findTimelineFrame(const EditList& list,
                                            FrameCount sourceFrame) noexcept;

// The source frame the edit plays at a timeline frame: from the latest-starting
// segment there (findSegmentAt); empty in a gap.
std::optional<FrameCount> findSourceFrame(const EditList& list,
                                          FrameCount timelineFrame) noexcept;
} // namespace EDrums
