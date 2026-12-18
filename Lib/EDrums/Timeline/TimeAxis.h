#pragma once

#include <EDrums/Peaks/PixelColumns.h>

namespace EDrums
{
// The timeline's horizontal view: which frames show across a width of points,
// and how far in it is zoomed. x is measured in points from the view's left
// edge; frames before 0 never show.
//
// The view never scrolls past the content's end further than half a width,
// so the content can always be brought back by scrolling left. Zooming is
// limited to [minFramesPerPoint, maxFramesPerPoint].
//
// A value type with no threads of its own.
class TimeAxis
{
public:
    static constexpr double minFramesPerPoint = 1.0 / 16.0;
    static constexpr double maxFramesPerPoint = 65536.0;
    static constexpr double defaultFramesPerPoint = 256.0;

    void setWidth(float newWidth) noexcept;
    float getWidth() const noexcept { return width; }

    void setContentLength(FrameCount newLength) noexcept;
    FrameCount getContentLength() const noexcept { return contentLength; }

    double getFramesPerPoint() const noexcept { return framesPerPoint; }
    double getStart() const noexcept { return start; }

    // The frames from the first one in view up to the last.
    FrameRange getVisibleRange() const noexcept;

    // The view's columns, one a point, starting at getVisibleRange's start,
    // which getColumnsOrigin places on screen.
    PixelColumns getColumns() const noexcept;
    float getColumnsOrigin() const noexcept;

    float frameToX(FrameCount frame) const noexcept;
    float exactFrameToX(double frame) const noexcept;
    double xToExactFrame(float x) const noexcept;

    // The nearest frame to x, never before frame 0.
    FrameCount xToFrame(float x) const noexcept;

    float framesToPoints(FrameCount frames) const noexcept;
    FrameCount pointsToFrames(float points) const noexcept;

    // Multiplies the points a frame takes by `factor` (above 1 zooms in),
    // keeping the frame under `anchorX` where it is.
    void zoomAround(double factor, float anchorX) noexcept;
    void setFramesPerPoint(double newFramesPerPoint, float anchorX = 0.f) noexcept;

    void scrollByPoints(float points) noexcept;
    void scrollTo(double newStart) noexcept;

    // Zooms out to show the whole content, from frame 0.
    void zoomToFit() noexcept;

    // Scrolls a page at a time so the frame shows, as a playhead is followed.
    void scrollToShow(FrameCount frame) noexcept;

    bool operator==(const TimeAxis&) const = default;

private:
    double getVisibleLength() const noexcept;
    double getMaxStart() const noexcept;

    float width = 0.f;
    FrameCount contentLength = 0;
    double framesPerPoint = defaultFramesPerPoint;
    double start = 0.0;
};
} // namespace EDrums
