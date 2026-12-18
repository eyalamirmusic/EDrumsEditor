#include "CrossCorrelation.h"
#include "FFT.h"

#include <algorithm>
#include <cmath>

namespace EDrums::Spectral
{
namespace
{
constexpr auto minimumFFTSize = 8192;

Span<const float> getBlock(Span<const float> signal, int start, int length)
{
    auto clampedStart = std::min(start, signal.size());
    return signal.subspan(clampedStart,
                          std::min(length, signal.size() - clampedStart));
}
} // namespace

Vector<float> crossCorrelate(Span<const float> reference,
                             Span<const float> delayed,
                             int maxLag)
{
    auto fft = FFT(std::max(FFT::getSizeFor(4 * (maxLag + 1)), minimumFFTSize));
    auto size = fft.getSize();
    auto blockSize = size - maxLag;

    auto referenceSpectrum = Vector<float>(size);
    auto delayedSpectrum = Vector<float>(size);
    auto sum = Vector<float>(size);

    for (auto start = 0; start < reference.size(); start += blockSize)
    {
        fft.forward(getBlock(reference, start, blockSize), referenceSpectrum);
        fft.forward(getBlock(delayed, start, blockSize + maxLag), delayedSpectrum);
        addConjugateProduct(referenceSpectrum, delayedSpectrum, sum);
    }

    auto correlation = Vector<float>(size);
    fft.inverse(sum, correlation);
    correlation.resize(maxLag + 1);

    for (auto& value: correlation)
        value /= (float) size;

    return correlation;
}

int getIndexOfLargestMagnitude(Span<const float> values) noexcept
{
    auto largest =
        std::max_element(values.begin(),
                         values.end(),
                         [](float a, float b) { return std::abs(a) < std::abs(b); });

    return largest == values.end() ? 0 : (int) (largest - values.begin());
}
} // namespace EDrums::Spectral
