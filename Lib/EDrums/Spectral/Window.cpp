#include "Window.h"

#include <cmath>
#include <numbers>

namespace EDrums::Spectral
{
Vector<float> makeHannWindow(int size)
{
    auto window = Vector<float>(size);

    for (auto index = 0; index < size; ++index)
    {
        auto phase = 2.0 * std::numbers::pi * (double) index / (double) size;
        window[index] = (float) (0.5 - 0.5 * std::cos(phase));
    }

    return window;
}

void applyWindow(Span<const float> input,
                 Span<const float> window,
                 Span<float> output) noexcept
{
    for (auto index = 0; index < window.size(); ++index)
        output[index] = index < input.size() ? input[index] * window[index] : 0.f;
}
} // namespace EDrums::Spectral
