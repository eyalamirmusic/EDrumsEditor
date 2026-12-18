#pragma once

#include <EDrums/Core/Core.h>

namespace EDrums
{
// Which source channel feeds an output channel: a mono source feeds every
// output channel; otherwise channel c feeds channel c. -1 when the source has no
// channel for it.
int getSourceChannelFor(int outputChannel, int numSourceChannels) noexcept;

// True when the smoother sits at 0 and is going nowhere, so a channel playing
// through it adds nothing.
bool isSilent(const MS::Smoother& gain) noexcept;

// Each frame's gain: the smoother's next value, which advances once per frame,
// times the envelope's value at that frame. `envelope` and `gains` are the same
// size.
void fillGains(MS::Smoother& gain,
               Span<const float> envelope,
               Span<float> gains) noexcept;

// Adds every frame of `audio`, scaled by its gain, into `output`. All three are
// the same size. Audio thread safe, like everything here.
void addWithGains(Span<const float> audio,
                  Span<const float> gains,
                  Span<float> output) noexcept;

// Blends `from` into `to` frame by frame, `to` weighted by `newWeights` and
// `from` by what is left: to = from + (to - from) * weight. All three are the
// same size.
void crossfadeInto(Span<const float> from,
                   Span<const float> newWeights,
                   Span<float> to) noexcept;
} // namespace EDrums
