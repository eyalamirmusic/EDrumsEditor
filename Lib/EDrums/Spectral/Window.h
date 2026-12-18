#pragma once

#include <EDrums/Core/Core.h>

namespace EDrums::Spectral
{
// A periodic Hann window, the one that overlaps-adds to a constant at hops of
// size / 2 and below.
Vector<float> makeHannWindow(int size);

// The window applied to the input, sample by sample, into `output`, which holds
// at least as many samples as `window`; missing input samples count as zero.
void applyWindow(Span<const float> input,
                 Span<const float> window,
                 Span<float> output) noexcept;
} // namespace EDrums::Spectral
