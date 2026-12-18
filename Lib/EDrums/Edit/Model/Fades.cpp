#include "Fades.h"

#include <cmath>
#include <numbers>

namespace EDrums
{
namespace
{
double getFadeAngle(FrameCount position, FrameCount length) noexcept
{
    auto fraction = ((double) position + 0.5) / (double) length;
    return std::clamp(fraction, 0.0, 1.0) * 0.5 * std::numbers::pi;
}
} // namespace

float getFadeInGain(FrameCount position, FrameCount length) noexcept
{
    if (length <= 0)
        return 1.f;

    return (float) std::sin(getFadeAngle(position, length));
}

float getFadeOutGain(FrameCount position, FrameCount length) noexcept
{
    if (length <= 0)
        return 1.f;

    return (float) std::cos(getFadeAngle(position, length));
}
} // namespace EDrums
