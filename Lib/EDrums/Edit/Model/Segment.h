#pragma once

#include <EDrums/Core/Core.h>

namespace EDrums
{
// One piece of the drum group's edit: the frames `source` of the original files,
// played from `timelineStart`. The fades lie inside the segment, the fade-in on
// its first `fadeIn` frames and the fade-out on its last `fadeOut` frames.
struct Segment
{
    FrameCount getLength() const noexcept { return source.length; }
    FrameCount getTimelineEnd() const noexcept
    {
        return timelineStart + getLength();
    }

    FrameRange getTimelineRange() const noexcept
    {
        return {.start = timelineStart, .length = getLength()};
    }

    bool containsTimelineFrame(FrameCount frame) const noexcept
    {
        return getTimelineRange().contains(frame);
    }

    // Timeline and source positions differ by this many frames throughout the
    // segment.
    FrameCount getSourceOffset() const noexcept
    {
        return source.start - timelineStart;
    }

    FrameCount getSourceFrameAt(FrameCount timelineFrame) const noexcept
    {
        return timelineFrame + getSourceOffset();
    }

    // The fade gain at a timeline frame inside the segment: 1 outside its fades.
    float getGainAt(FrameCount timelineFrame) const noexcept;

    bool operator==(const Segment& other) const = default;

    FrameRange source;
    FrameCount timelineStart = 0;
    FrameCount fadeIn = 0;
    FrameCount fadeOut = 0;
};

// A segment the edit list can hold: not empty, inside source frames
// [0, sourceLength), at or after timeline frame 0, and with fades that fit in
// it together.
bool isValid(const Segment& segment, FrameCount sourceLength) noexcept;

// The segment with each fade clamped into it, the fade-out to what the fade-in
// leaves.
Segment withFadesClamped(Segment segment) noexcept;

// The segment's frames before a timeline frame inside it. It keeps its fade-in,
// shortened to fit, and loses its fade-out, so the cut adds no fade.
Segment getHeadUpTo(Segment segment, FrameCount timelineFrame) noexcept;

// The segment's frames from a timeline frame inside it. It keeps its fade-out,
// shortened to fit, and loses its fade-in, so the cut adds no fade.
Segment getTailFrom(Segment segment, FrameCount timelineFrame) noexcept;

// The segment ending at a timeline frame, playing more or less of its source
// from the same start: limited to the source there is and to at least one frame.
Segment withTimelineEnd(Segment segment,
                        FrameCount timelineEnd,
                        FrameCount sourceLength) noexcept;
} // namespace EDrums
