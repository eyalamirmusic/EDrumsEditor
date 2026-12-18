#include <EDrums/Spectral/Spectral.h>

#include <NanoTest/NanoTest.h>

#include <cmath>
#include <complex>
#include <numbers>
#include <stdexcept>

using namespace nano;
using namespace EDrums;
using namespace EDrums::Spectral;

namespace FFTTests
{
Vector<float> makeRandomSignal(int size, unsigned seed)
{
    auto random = eacp::Random(seed);
    auto signal = Vector<float>(size);

    for (auto& sample: signal)
        sample = random.get(-1.f, 1.f);

    return signal;
}

std::complex<double> getNaiveDFTBin(Span<const float> signal, int bin)
{
    auto sum = std::complex<double>();
    auto size = (double) signal.size();

    for (auto index = 0; index < signal.size(); ++index)
        sum += (double) signal[index]
               * std::polar(1.0, -2.0 * std::numbers::pi * bin * index / size);

    return sum;
}

bool matchesNaiveDFT(int size)
{
    auto fft = FFT(size);
    auto signal = makeRandomSignal(size, (unsigned) size);
    auto spectrum = Vector<float>(size);
    fft.forward(signal, spectrum);

    auto isClose = [](double actual, double expected)
    { return std::abs(actual - expected) < 1.e-3 * (1.0 + std::abs(expected)); };

    auto ok = isClose(spectrum[0], getNaiveDFTBin(signal, 0).real())
              && isClose(spectrum[1], getNaiveDFTBin(signal, size / 2).real());

    for (auto bin = 1; bin < size / 2; ++bin)
    {
        auto expected = getNaiveDFTBin(signal, bin);
        ok = ok && isClose(spectrum[2 * bin], expected.real())
             && isClose(spectrum[2 * bin + 1], expected.imag());
    }

    return ok;
}

auto tMatchesDFT = test("FFT/forwardMatchesANaiveDFT") = []
{
    check(matchesNaiveDFT(32));
    check(matchesNaiveDFT(256));
    check(matchesNaiveDFT(1024));
};

auto tRoundTrip = test("FFT/inverseOfForwardIsTheInputTimesSize") = []
{
    constexpr auto size = 512;
    auto fft = FFT(size);
    auto signal = makeRandomSignal(size, 7);
    auto spectrum = Vector<float>(size);
    auto restored = Vector<float>(size);

    fft.forward(signal, spectrum);
    fft.inverse(spectrum, restored);

    for (auto index = 0; index < size; ++index)
        check(std::abs(restored[index] / (float) size - signal[index]) < 1.e-5f);
};

auto tSineMagnitude = test("FFT/aBinCentredSinePeaksAtItsBin") = []
{
    constexpr auto size = 1024;
    constexpr auto bin = 37;
    auto fft = FFT(size);
    auto sine = Vector<float>(size);

    for (auto index = 0; index < size; ++index)
        sine[index] = (float) std::sin(2.0 * std::numbers::pi * bin * index / size);

    auto magnitudes = Vector<float>(fft.getNumBins());
    fft.forwardMagnitudes(sine, magnitudes);

    check(fft.getNumBins() == size / 2 + 1);
    check(std::abs(magnitudes[bin] - size / 2.f) < 0.01f);

    for (auto other = 0; other < magnitudes.size(); ++other)
        if (other != bin)
            check(magnitudes[other] < 0.01f);
};

auto tZeroPads = test("FFT/zeroPadsAShortInput") = []
{
    auto fft = FFT(64);
    auto impulse = Vector<float> {1.f};
    auto magnitudes = Vector<float>(fft.getNumBins());
    fft.forwardMagnitudes(impulse, magnitudes);

    for (auto magnitude: magnitudes)
        check(std::abs(magnitude - 1.f) < 1.e-6f);
};

auto tSizes = test("FFT/acceptsOnlyPowersOfTwoFrom32") = []
{
    check(FFT::isValidSize(32));
    check(FFT::isValidSize(4096));
    check(!FFT::isValidSize(16));
    check(!FFT::isValidSize(96));
    check(FFT::getSizeFor(1) == 32);
    check(FFT::getSizeFor(1000) == 1024);
    check(FFT::getSizeFor(1024) == 1024);

    auto threw = false;

    try
    {
        FFT(100);
    }
    catch (const std::invalid_argument&)
    {
        threw = true;
    }

    check(threw);
};
} // namespace FFTTests
