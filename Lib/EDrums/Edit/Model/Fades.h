#pragma once

#include <EDrums/Core/Core.h>

namespace EDrums
{
// Equal-power fade curves, sampled at frame centres. Frame `position` of a fade
// `length` frames long; a fade-in and a fade-out of the same length laid over the
// same frames keep constant power: in^2 + out^2 == 1 at every frame. Neither ever
// reaches exactly 0 or 1, so a fade is never a dropped or an untouched frame.
float getFadeInGain(FrameCount position, FrameCount length) noexcept;
float getFadeOutGain(FrameCount position, FrameCount length) noexcept;
} // namespace EDrums
