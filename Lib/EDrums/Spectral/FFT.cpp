#include "FFT.h"

#include <eacp/Core/Utils/CDeleter.h>

#include <chowdsp_fft.h>

#include <algorithm>
#include <bit>
#include <cmath>
#include <stdexcept>

namespace EDrums::Spectral
{
namespace fft = chowdsp::fft;

namespace
{
using Setup = eacp::CPtr<void, fft::fft_destroy_setup>;
using AlignedFloats = eacp::CPtr<float, fft::aligned_free>;

AlignedFloats makeAlignedFloats(int size)
{
    auto floats = AlignedFloats(static_cast<float*>(
        fft::aligned_malloc(sizeof(float) * (std::size_t) size)));
    std::fill_n(floats.get(), size, 0.f);
    return floats;
}

int checkedSize(int size)
{
    if (!FFT::isValidSize(size))
        throw std::invalid_argument(
            "FFT size must be a power of two of at least 32");

    return size;
}
} // namespace

struct FFT::Impl
{
    explicit Impl(int sizeToUse)
        : size(checkedSize(sizeToUse))
        , setup(fft::fft_new_setup(size, fft::FFT_REAL))
        , data(makeAlignedFloats(size))
        , work(makeAlignedFloats(size))
    {
    }

    void transform(Span<const float> input,
                   Span<float> output,
                   fft::fft_direction_t direction) noexcept
    {
        auto numToCopy = std::min(input.size(), size);
        std::copy_n(input.data(), numToCopy, data.get());
        std::fill(data.get() + numToCopy, data.get() + size, 0.f);

        fft::fft_transform(
            setup.get(), data.get(), data.get(), work.get(), direction);
        std::copy_n(data.get(), std::min(output.size(), size), output.data());
    }

    int size;
    Setup setup;
    AlignedFloats data;
    AlignedFloats work;
};

FFT::FFT(int size)
    : impl(size)
{
}

bool FFT::isValidSize(int size) noexcept
{
    return size >= 32 && std::has_single_bit((unsigned) size);
}

int FFT::getSizeFor(int minimumSize) noexcept
{
    return (int) std::bit_ceil((unsigned) std::max(minimumSize, 32));
}

int FFT::getSize() const noexcept
{
    return impl->size;
}

int FFT::getNumBins() const noexcept
{
    return impl->size / 2 + 1;
}

void FFT::forward(Span<const float> input, Span<float> spectrum) noexcept
{
    impl->transform(input, spectrum, fft::FFT_FORWARD);
}

void FFT::inverse(Span<const float> spectrum, Span<float> output) noexcept
{
    impl->transform(spectrum, output, fft::FFT_BACKWARD);
}

void FFT::forwardMagnitudes(Span<const float> input, Span<float> magnitudes) noexcept
{
    impl->transform(input, {}, fft::FFT_FORWARD);
    getMagnitudes({impl->data.get(), impl->size}, magnitudes);
}

void getMagnitudes(Span<const float> spectrum, Span<float> magnitudes) noexcept
{
    auto numBins = spectrum.size() / 2 + 1;

    magnitudes[0] = std::abs(spectrum[0]);
    magnitudes[numBins - 1] = std::abs(spectrum[1]);

    for (auto bin = 1; bin < numBins - 1; ++bin)
        magnitudes[bin] = std::hypot(spectrum[2 * bin], spectrum[2 * bin + 1]);
}

void addConjugateProduct(Span<const float> a,
                         Span<const float> b,
                         Span<float> accumulator) noexcept
{
    accumulator[0] += a[0] * b[0];
    accumulator[1] += a[1] * b[1];

    for (auto index = 2; index < accumulator.size(); index += 2)
    {
        auto aRe = a[index];
        auto aIm = a[index + 1];
        auto bRe = b[index];
        auto bIm = b[index + 1];

        accumulator[index] += aRe * bRe + aIm * bIm;
        accumulator[index + 1] += aRe * bIm - aIm * bRe;
    }
}
} // namespace EDrums::Spectral
