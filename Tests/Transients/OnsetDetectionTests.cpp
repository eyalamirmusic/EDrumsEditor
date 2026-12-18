#include <EDrums/Transients/Transients.h>
#include <TestSupport/SyntheticDrums.h>

#include <NanoTest/NanoTest.h>

using namespace nano;
using namespace EDrums;
using namespace EDrums::Testing;

namespace OnsetDetectionTests
{
bool isNear(FrameCount actual, int expected, int tolerance)
{
    return std::abs(actual - (FrameCount) expected) <= tolerance;
}

Vector<float> makeBursts(const Vector<int>& positions,
                         const Vector<float>& amplitudes)
{
    auto audio = makeSilence(2.0);
    addNoiseFloor(audio, 0.0005f, 99);

    for (auto index = 0; index < positions.size(); ++index)
        addNoiseBurst(
            audio, positions[index], amplitudes[index], (unsigned) index + 1);

    return audio;
}

int countOnsets(Span<const float> audio, float sensitivity)
{
    auto settings = OnsetSettings {.sensitivity = sensitivity};
    return detectOnsets(audio, drumSampleRate, settings).size();
}

auto tBursts = test("OnsetDetection/findsNoiseBurstsToTheSample") = []
{
    auto positions = Vector<int> {9600, 30011, 52345, 80000};
    auto audio = makeBursts(positions, Vector<float> {0.8f, 0.5f, 0.9f, 0.7f});
    auto onsets = detectOnsets(audio, drumSampleRate);

    check(onsets.size() == positions.size());

    for (auto index = 0; index < std::min(onsets.size(), positions.size()); ++index)
        check(isNear(onsets[index].position, positions[index], 4));
};

auto tThumps = test("OnsetDetection/findsLowThumpsWithinAMillisecond") = []
{
    auto audio = makeSilence(2.0);
    auto positions = Vector<int> {12000, 40000, 61111};

    for (auto position: positions)
        addThump(audio, position, 0.9f);

    auto onsets = detectOnsets(audio, drumSampleRate);

    check(onsets.size() == positions.size());

    for (auto index = 0; index < std::min(onsets.size(), positions.size()); ++index)
        check(isNear(onsets[index].position, positions[index], toFrames(0.001)));
};

auto tStrengths = test("OnsetDetection/strengthsAreRelativeToTheStrongestHit") = []
{
    auto audio = makeBursts(Vector<int> {10000, 40000, 70000},
                            Vector<float> {0.2f, 0.9f, 0.4f});
    auto onsets = detectOnsets(audio, drumSampleRate);

    check(onsets.size() == 3);

    for (auto index = 0; index < onsets.size(); ++index)
    {
        check(onsets[index].strength > 0.f && onsets[index].strength <= 1.f);

        if (index > 0)
            check(onsets[index].position > onsets[index - 1].position);
    }

    check(onsets.size() == 3 && onsets[1].strength == 1.f);
};

auto tSensitivity = test("OnsetDetection/higherSensitivityFindsQuieterHits") = []
{
    auto audio = makeBursts(Vector<int> {5000, 20000, 35000, 50000, 65000, 80000},
                            Vector<float> {1.f, 0.3f, 0.1f, 0.03f, 0.01f, 0.003f});

    auto few = countOnsets(audio, 0.f);
    auto many = countOnsets(audio, 1.f);

    check(few >= 1);
    check(few < many);
    check(countOnsets(audio, 0.5f) >= few);
    check(countOnsets(audio, 0.5f) <= many);
};

auto tMinInterval = test("OnsetDetection/minimumIntervalDropsDoubleTriggers") = []
{
    auto audio = makeBursts(Vector<int> {20000, 20000 + toFrames(0.012)},
                            Vector<float> {0.6f, 0.9f});

    auto merged = detectOnsets(audio, drumSampleRate);
    auto separate = detectOnsets(
        audio, drumSampleRate, OnsetSettings {.minIntervalSeconds = 0.005});

    check(merged.size() == 1);
    check(merged.size() == 1 && isNear(merged[0].position, 20000, 4));
    check(separate.size() == 2);
    check(separate.size() == 2 && isNear(separate[1].position, 20576, 4));
};

auto tSilence = test("OnsetDetection/findsNothingInSilence") = []
{
    auto silence = makeSilence(0.5);

    check(detectOnsets(silence, drumSampleRate).empty());
    check(detectOnsets(Span<const float>(), drumSampleRate).empty());
};

auto tAttack = test("OnsetDetection/attackStartIsTheFirstLoudSample") = []
{
    auto audio = makeSilence(0.1);

    for (auto index = 1000; index < audio.size(); ++index)
        audio[index] = index % 2 == 0 ? 0.5f : -0.5f;

    check(findAttackStart(audio, makeFrameRange(200, 1800), 48) == 1000);
    check(findAttackStart(audio, makeFrameRange(1200, 1200), 48) == 1200);
};

auto tSource = test("OnsetDetection/mixesASourceToMono") = []
{
    auto left = makeBursts(Vector<int> {30000}, Vector<float> {0.8f});
    auto buffer = MS::Buffer(2, left.size());
    std::ranges::copy(left, buffer.getChannel(0).begin());

    auto source = MS::MSampler::makeSample(std::move(buffer), drumSampleRate);
    auto mono = mixToMono(*source);
    auto onsets = detectOnsets(*source);

    check(mono.size() == left.size());
    check(mono[30100] == left[30100] * 0.5f);
    check(onsets.size() == 1);
    check(onsets.size() == 1 && isNear(onsets[0].position, 30000, 4));
};
} // namespace OnsetDetectionTests
