#include <EDrums/Transients/Transients.h>
#include <TestSupport/SyntheticDrums.h>

#include <NanoTest/NanoTest.h>

using namespace nano;
using namespace EDrums;
using namespace EDrums::Testing;

namespace AmbientDelayTests
{
constexpr auto delay = 144;
const auto maxDelay = (FrameCount) toFrames(0.03);

Vector<float> makeSnareTrack()
{
    auto snare = makeSilence(2.0);

    for (auto hit = 0; hit < 8; ++hit)
        addNoiseBurst(snare, 4000 + hit * 11000, 0.8f, (unsigned) hit + 10);

    return snare;
}

Vector<float> makeKickTrack()
{
    auto kick = makeSilence(2.0);

    for (auto hit = 0; hit < 8; ++hit)
        addThump(kick, 9000 + hit * 11000, 0.9f);

    return kick;
}

void addDelayed(Vector<float>& target,
                const Vector<float>& source,
                int frames,
                float gain)
{
    for (auto index = frames; index < target.size(); ++index)
        target[index] += source[index - frames] * gain;
}

auto tFindsDelay = test("AmbientDelay/findsAnOverheadsDelayBehindTheCloseMics") = []
{
    auto snare = makeSnareTrack();
    auto overhead = makeSilence(2.0);
    addDelayed(overhead, snare, delay, 0.3f);
    addNoiseFloor(overhead, 0.01f, 5);

    auto closeMics = Vector<Span<const float>> {snare};
    check(estimateAmbientDelay(closeMics, overhead, maxDelay) == delay);
};

auto tInverted = test("AmbientDelay/findsTheDelayWithInvertedPolarity") = []
{
    auto snare = makeSnareTrack();
    auto overhead = makeSilence(2.0);
    addDelayed(overhead, snare, delay, -0.3f);

    auto closeMics = Vector<Span<const float>> {snare};
    check(estimateAmbientDelay(closeMics, overhead, maxDelay) == delay);
};

auto tMixedPolarity = test("AmbientDelay/closeMicsOfOppositePolarityAgree") = []
{
    auto snare = makeSnareTrack();
    auto kick = makeKickTrack();
    auto room = makeSilence(2.0);
    addDelayed(room, snare, 600, 0.2f);
    addDelayed(room, kick, 600, -0.2f);

    auto closeMics = Vector<Span<const float>> {snare, kick};
    check(estimateAmbientDelay(closeMics, room, maxDelay) == 600);
};

auto tNoCloseMics = test("AmbientDelay/isZeroWithoutCloseMics") = []
{
    auto overhead = makeSnareTrack();
    check(estimateAmbientDelay({}, overhead, maxDelay) == 0);
};
} // namespace AmbientDelayTests
