#include "TimeAxis.h"

namespace EDrums
{
void TimeAxis::setWidth(float newWidth) noexcept
{
    width = std::max(newWidth, 0.f);
    scrollTo(start);
}

void TimeAxis::setContentLength(FrameCount newLength) noexcept
{
    contentLength = std::max(newLength, FrameCount {0});
    scrollTo(start);
}

FrameRange TimeAxis::getVisibleRange() const noexcept
{
    auto first = (FrameCount) std::floor(start);
    auto end = (FrameCount) std::ceil(start + getVisibleLength());

    return makeFrameRange(first, end);
}

PixelColumns TimeAxis::getColumns() const noexcept
{
    return {.frames = getVisibleRange(), .numPixels = (int) std::ceil(width)};
}

float TimeAxis::getColumnsOrigin() const noexcept
{
    return frameToX(getVisibleRange().start);
}

float TimeAxis::frameToX(FrameCount frame) const noexcept
{
    return exactFrameToX((double) frame);
}

float TimeAxis::exactFrameToX(double frame) const noexcept
{
    return (float) ((frame - start) / framesPerPoint);
}

double TimeAxis::xToExactFrame(float x) const noexcept
{
    return start + (double) x * framesPerPoint;
}

FrameCount TimeAxis::xToFrame(float x) const noexcept
{
    return std::max((FrameCount) std::llround(xToExactFrame(x)), FrameCount {0});
}

float TimeAxis::framesToPoints(FrameCount frames) const noexcept
{
    return (float) ((double) frames / framesPerPoint);
}

FrameCount TimeAxis::pointsToFrames(float points) const noexcept
{
    return (FrameCount) std::llround((double) points * framesPerPoint);
}

void TimeAxis::zoomAround(double factor, float anchorX) noexcept
{
    if (factor > 0.0)
        setFramesPerPoint(framesPerPoint / factor, anchorX);
}

void TimeAxis::setFramesPerPoint(double newFramesPerPoint, float anchorX) noexcept
{
    auto anchorFrame = xToExactFrame(anchorX);

    framesPerPoint =
        std::clamp(newFramesPerPoint, minFramesPerPoint, maxFramesPerPoint);
    scrollTo(anchorFrame - (double) anchorX * framesPerPoint);
}

void TimeAxis::scrollByPoints(float points) noexcept
{
    scrollTo(start + (double) points * framesPerPoint);
}

void TimeAxis::scrollTo(double newStart) noexcept
{
    start = std::clamp(newStart, 0.0, getMaxStart());
}

void TimeAxis::zoomToFit() noexcept
{
    if (width > 0.f && contentLength > 0)
        framesPerPoint = std::clamp((double) contentLength / (double) width,
                                    minFramesPerPoint,
                                    maxFramesPerPoint);

    start = 0.0;
}

void TimeAxis::scrollToShow(FrameCount frame) noexcept
{
    auto range = getVisibleRange();

    if (frame < range.start || frame >= range.end())
        scrollTo((double) frame);
}

double TimeAxis::getVisibleLength() const noexcept
{
    return (double) width * framesPerPoint;
}

double TimeAxis::getMaxStart() const noexcept
{
    return std::max((double) contentLength - getVisibleLength() / 2.0, 0.0);
}
} // namespace EDrums
