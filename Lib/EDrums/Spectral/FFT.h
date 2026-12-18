#pragma once

#include <EDrums/Core/Core.h>

namespace EDrums::Spectral
{
// A forward and inverse real FFT of one fixed size, over its own aligned
// buffers, so callers pass plain spans. Allocates only on construction. One
// object per thread: the transforms write to its buffers.
//
// A spectrum is `size` floats in the ordered layout: [DC, Nyquist, re1, im1,
// re2, im2, ...]. Transforms are unscaled: inverse(forward(x)) == size * x.
class FFT
{
public:
    // Throws std::invalid_argument unless isValidSize(size).
    explicit FFT(int size);

    // A power of two of at least 32.
    static bool isValidSize(int size) noexcept;

    // The smallest valid size that holds `minimumSize` samples.
    static int getSizeFor(int minimumSize) noexcept;

    int getSize() const noexcept;

    // The magnitude bins from DC to Nyquist: size / 2 + 1.
    int getNumBins() const noexcept;

    // `input` holds at most `size` samples, zero-padded to `size`; `spectrum`
    // holds `size` floats.
    void forward(Span<const float> input, Span<float> spectrum) noexcept;

    // `spectrum` and `output` both hold `size` floats.
    void inverse(Span<const float> spectrum, Span<float> output) noexcept;

    // The magnitude of each bin of the (zero-padded) input, into getNumBins()
    // floats.
    void forwardMagnitudes(Span<const float> input, Span<float> magnitudes) noexcept;

    struct Impl;

private:
    eacp::Pimpl<Impl> impl;
};

// The magnitude of each bin of an ordered spectrum, into size / 2 + 1 floats.
void getMagnitudes(Span<const float> spectrum, Span<float> magnitudes) noexcept;

// accumulator += conj(a) * b, bin by bin, on ordered spectra of equal size.
void addConjugateProduct(Span<const float> a,
                         Span<const float> b,
                         Span<float> accumulator) noexcept;
} // namespace EDrums::Spectral
