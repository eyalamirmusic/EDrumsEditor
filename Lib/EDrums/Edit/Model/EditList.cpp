#include "EditList.h"

#include <algorithm>

namespace EDrums
{
namespace
{
bool startsBefore(const Segment& a, const Segment& b) noexcept
{
    if (a.timelineStart != b.timelineStart)
        return a.timelineStart < b.timelineStart;

    return a.source.start < b.source.start;
}

Segment getHeadUpTo(Segment segment, FrameCount timelineFrame) noexcept
{
    segment.source.length = timelineFrame - segment.timelineStart;
    segment.fadeOut = 0;
    return withFadesClamped(segment);
}

Segment getTailFrom(Segment segment, FrameCount timelineFrame) noexcept
{
    auto headLength = timelineFrame - segment.timelineStart;

    segment.source =
        makeFrameRange(segment.source.start + headLength, segment.source.end());
    segment.timelineStart = timelineFrame;
    segment.fadeIn = 0;
    return withFadesClamped(segment);
}

bool isListed(Span<const int> indices, int index) noexcept
{
    return std::ranges::find(indices, index) != indices.end();
}
} // namespace

EditList::EditList(FrameCount sourceLengthToUse)
    : sourceLength(std::max(sourceLengthToUse, FrameCount {0}))
{
    if (sourceLength > 0)
        segments.add({.source = makeFrameRange(0, sourceLength)});
}

std::optional<EditList> EditList::fromSegments(FrameCount sourceLength,
                                               Vector<Segment> segments)
{
    auto list = EditList();
    list.sourceLength = sourceLength;
    list.segments = std::move(segments);
    list.sortSegments();

    if (!isValid(list))
        return std::nullopt;

    return list;
}

bool EditList::isValidIndex(int index) const noexcept
{
    return index >= 0 && index < getNumSegments();
}

FrameCount EditList::getTimelineLength() const noexcept
{
    auto length = FrameCount {0};

    for (auto& segment: segments)
        length = std::max(length, segment.getTimelineEnd());

    return length;
}

int EditList::findSegmentAt(FrameCount timelineFrame) const noexcept
{
    for (auto index = getNumSegments() - 1; index >= 0; --index)
        if (segments[index].containsTimelineFrame(timelineFrame))
            return index;

    return -1;
}

Vector<int> EditList::findSegmentsAt(FrameCount timelineFrame) const
{
    auto found = Vector<int>();

    for (auto index = 0; index < getNumSegments(); ++index)
        if (segments[index].containsTimelineFrame(timelineFrame))
            found.add(index);

    return found;
}

bool EditList::split(FrameCount timelineFrame)
{
    auto result = Vector<Segment>();

    for (auto& segment: segments)
    {
        if (segment.containsTimelineFrame(timelineFrame)
            && segment.timelineStart < timelineFrame)
        {
            result.add(getHeadUpTo(segment, timelineFrame));
            result.add(getTailFrom(segment, timelineFrame));
        }
        else
        {
            result.add(segment);
        }
    }

    auto didSplit = result.size() != segments.size();
    segments = std::move(result);
    sortSegments();
    return didSplit;
}

FrameCount EditList::moveSegments(Span<const int> indices, FrameCount offset)
{
    auto applied = offset;
    auto movesAny = false;

    for (auto index = 0; index < getNumSegments(); ++index)
    {
        if (isListed(indices, index))
        {
            applied = std::max(applied, -segments[index].timelineStart);
            movesAny = true;
        }
    }

    if (!movesAny)
        return 0;

    for (auto index = 0; index < getNumSegments(); ++index)
        if (isListed(indices, index))
            getSegment(index).timelineStart += applied;

    sortSegments();
    return applied;
}

FrameCount EditList::moveSegment(int index, FrameCount offset)
{
    return moveSegments(Span<const int>(&index, 1), offset);
}

void EditList::setFades(int index, FrameCount fadeIn, FrameCount fadeOut)
{
    if (!isValidIndex(index))
        return;

    auto& segment = getSegment(index);
    segment.fadeIn = fadeIn;
    segment.fadeOut = fadeOut;
    segment = withFadesClamped(segment);
}

void EditList::setFadeIn(int index, FrameCount fadeIn)
{
    if (isValidIndex(index))
        setFades(index, fadeIn, segments[index].fadeOut);
}

void EditList::setFadeOut(int index, FrameCount fadeOut)
{
    if (isValidIndex(index))
        setFades(index, segments[index].fadeIn, fadeOut);
}

FrameCount EditList::setTimelineEnd(int index, FrameCount timelineEnd)
{
    if (!isValidIndex(index))
        return 0;

    auto& segment = getSegment(index);
    auto availableSource = sourceLength - segment.source.start;
    auto length = timelineEnd - segment.timelineStart;

    segment.source.length = std::clamp(length, FrameCount {1}, availableSource);
    segment = withFadesClamped(segment);
    return segment.getTimelineEnd();
}

FrameCount EditList::setTimelineStart(int index, FrameCount timelineStart)
{
    if (!isValidIndex(index))
        return 0;

    auto& segment = getSegment(index);
    auto earliestShift = -std::min(segment.source.start, segment.timelineStart);
    auto latestShift = segment.getLength() - 1;
    auto shift = std::clamp(
        timelineStart - segment.timelineStart, earliestShift, latestShift);

    segment.source =
        makeFrameRange(segment.source.start + shift, segment.source.end());
    segment.timelineStart += shift;
    segment = withFadesClamped(segment);

    auto newStart = segment.timelineStart;
    sortSegments();
    return newStart;
}

void EditList::remove(int index)
{
    if (isValidIndex(index))
        segments.removeAt(index);
}

void EditList::sortSegments()
{
    segments.stableSort(startsBefore);
}

bool isValidEditList(Span<const Segment> segments, FrameCount sourceLength) noexcept
{
    for (auto index = 0; index < segments.size(); ++index)
    {
        if (!isValid(segments[index], sourceLength))
            return false;

        if (index > 0
            && segments[index].timelineStart < segments[index - 1].timelineStart)
            return false;
    }

    return true;
}

bool isValid(const EditList& list) noexcept
{
    return isValidEditList(list.getSegments(), list.getSourceLength());
}
} // namespace EDrums
