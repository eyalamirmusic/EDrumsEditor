#include "LaneLayout.h"

namespace EDrums
{
void LaneLayout::setNumLanes(int newNumLanes) noexcept
{
    numLanes = std::max(newNumLanes, 0);
    scrollTo(scroll);
}

void LaneLayout::setLaneHeight(float newHeight) noexcept
{
    laneHeight = std::max(newHeight, 1.f);
    scrollTo(scroll);
}

void LaneLayout::setViewHeight(float newHeight) noexcept
{
    viewHeight = std::max(newHeight, 0.f);
    scrollTo(scroll);
}

float LaneLayout::getContentHeight() const noexcept
{
    return (float) numLanes * laneHeight;
}

void LaneLayout::scrollTo(float newScroll) noexcept
{
    scroll = std::clamp(newScroll, 0.f, getMaxScroll());
}

void LaneLayout::scrollBy(float points) noexcept
{
    scrollTo(scroll + points);
}

LaneSpan LaneLayout::getLane(int lane) const noexcept
{
    if (lane < 0 || lane >= numLanes)
        return {};

    return {.top = (float) lane * laneHeight - scroll, .height = laneHeight};
}

int LaneLayout::getLaneAt(float y) const noexcept
{
    auto lane = (int) std::floor((y + scroll) / laneHeight);
    return lane >= 0 && lane < numLanes ? lane : -1;
}

float LaneLayout::getMaxScroll() const noexcept
{
    return std::max(getContentHeight() - viewHeight, 0.f);
}
} // namespace EDrums
