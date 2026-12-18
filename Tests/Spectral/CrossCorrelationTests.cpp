#include <EDrums/Spectral/Spectral.h>

#include <NanoTest/NanoTest.h>

#include <cmath>

using namespace nano;
using namespace EDrums;
using namespace EDrums::Spectral;

namespace CrossCorrelationTests
{
constexpr auto signalLength = 20000;

Vector<float> makeNoise(int size, unsigned seed)
{
    auto random = eacp::Random(seed);
    auto noise = Vector<float>(size);

    for (auto& sample: noise)
        sample = random.get(-1.f, 1.f);

    return noise;
}

Vector<float> delayed(const Vector<float>& signal, int delay, float gain)
{
    auto result = Vector<float>(signal.size());

    for (auto index = delay; index < signal.size(); ++index)
        result[index] = signal[index - delay] * gain;

    return result;
}

double getNaiveCorrelation(Span<const float> a, Span<const float> b, int lag)
{
    auto sum = 0.0;

    for (auto index = 0; index + lag < b.size() && index < a.size(); ++index)
        sum += (double) a[index] * b[index + lag];

    return sum;
}

auto tMatchesNaive = test("CrossCorrelation/matchesANaiveSumAcrossBlocks") = []
{
    auto a = makeNoise(signalLength, 1);
    auto b = makeNoise(signalLength, 2);
    auto correlation = crossCorrelate(a, b, 40);

    check(correlation.size() == 41);

    for (auto lag = 0; lag <= 40; ++lag)
    {
        auto expected = getNaiveCorrelation(a, b, lag);
        check(std::abs(correlation[lag] - expected) < 0.5);
    }
};

auto tFindsDelay = test("CrossCorrelation/peaksAtAKnownDelay") = []
{
    auto reference = makeNoise(signalLength, 3);
    auto later = delayed(reference, 123, 0.5f);
    auto correlation = crossCorrelate(reference, later, 400);

    check(getIndexOfLargestMagnitude(correlation) == 123);
    check(correlation[123] > 0.f);
};

auto tInvertedPolarity =
    test("CrossCorrelation/findsADelayWithInvertedPolarity") = []
{
    auto reference = makeNoise(signalLength, 4);
    auto inverted = delayed(reference, 57, -0.7f);
    auto correlation = crossCorrelate(reference, inverted, 400);

    check(getIndexOfLargestMagnitude(correlation) == 57);
    check(correlation[57] < 0.f);
};

auto tEmpty = test("CrossCorrelation/isZeroForSilence") = []
{
    auto silence = Vector<float>(1000);
    auto correlation = crossCorrelate(silence, silence, 10);

    check(correlation.size() == 11);
    check(getIndexOfLargestMagnitude(correlation) == 0);
    check(getIndexOfLargestMagnitude({}) == 0);
};
} // namespace CrossCorrelationTests
