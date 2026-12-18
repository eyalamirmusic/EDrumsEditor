#pragma once

#include <EDrums/Core/Core.h>

namespace EDrums
{
// Where a lane sits vertically: its top, in the view's points, and its height.
struct LaneSpan
{
    float top = 0.f;
    float height = 0.f;

    float getBottom() const noexcept { return top + height; }
    bool contains(float y) const noexcept { return y >= top && y < getBottom(); }

    bool operator==(const LaneSpan&) const = default;
};

// The timeline's vertical view: one lane per track, stacked in track order at
// one height, scrolled within a view of a given height. Never scrolls past the
// last lane's bottom or above the first lane's top.
//
// A value type with no threads of its own.
class LaneLayout
{
public:
    static constexpr float defaultLaneHeight = 72.f;

    void setNumLanes(int newNumLanes) noexcept;
    int getNumLanes() const noexcept { return numLanes; }

    void setLaneHeight(float newHeight) noexcept;
    float getLaneHeight() const noexcept { return laneHeight; }

    void setViewHeight(float newHeight) noexcept;
    float getViewHeight() const noexcept { return viewHeight; }

    float getContentHeight() const noexcept;

    float getScroll() const noexcept { return scroll; }
    void scrollTo(float newScroll) noexcept;
    void scrollBy(float points) noexcept;

    // Empty for a lane outside [0, getNumLanes()).
    LaneSpan getLane(int lane) const noexcept;

    // The lane under y, or -1 when there is none.
    int getLaneAt(float y) const noexcept;

    bool operator==(const LaneLayout&) const = default;

private:
    float getMaxScroll() const noexcept;

    int numLanes = 0;
    float laneHeight = defaultLaneHeight;
    float viewHeight = 0.f;
    float scroll = 0.f;
};
} // namespace EDrums
