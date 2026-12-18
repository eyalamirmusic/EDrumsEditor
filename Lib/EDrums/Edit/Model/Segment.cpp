#include "Segment.h"
#include "Fades.h"

namespace EDrums
{
float Segment::getGainAt(FrameCount timelineFrame) const noexcept
{
    auto position = timelineFrame - timelineStart;
    auto fadeOutStart = getLength() - fadeOut;
    auto gain = 1.f;

    if (position < fadeIn)
        gain *= getFadeInGain(position, fadeIn);

    if (position >= fadeOutStart)
        gain *= getFadeOutGain(position - fadeOutStart, fadeOut);

    return gain;
}

bool isValid(const Segment& segment, FrameCount sourceLength) noexcept
{
    auto& source = segment.source;
    auto fadesFit = segment.fadeIn >= 0 && segment.fadeOut >= 0
                    && segment.fadeIn + segment.fadeOut <= segment.getLength();

    return source.length > 0 && source.start >= 0 && source.end() <= sourceLength
           && segment.timelineStart >= 0 && fadesFit;
}

Segment withFadesClamped(Segment segment) noexcept
{
    segment.fadeIn = clampPosition(segment.fadeIn, segment.getLength());
    segment.fadeOut =
        clampPosition(segment.fadeOut, segment.getLength() - segment.fadeIn);
    return segment;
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

Segment withTimelineEnd(Segment segment,
                        FrameCount timelineEnd,
                        FrameCount sourceLength) noexcept
{
    auto availableSource = sourceLength - segment.source.start;
    auto length = timelineEnd - segment.timelineStart;

    segment.source.length = std::clamp(length, FrameCount {1}, availableSource);
    return withFadesClamped(segment);
}
} // namespace EDrums
