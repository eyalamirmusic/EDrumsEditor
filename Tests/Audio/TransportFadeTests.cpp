#include <EDrums/Audio/Audio.h>

#include <eacp/Core/Maths/Constants.h>

#include <NanoTest/NanoTest.h>

using namespace nano;
using namespace EDrums;

namespace TransportFadeTests
{
constexpr auto fadeLength = 8;

using Gains = Array<float, fadeLength>;

TransportFade makeFade(bool open)
{
    auto fade = TransportFade();
    fade.setLength(fadeLength);
    fade.reset(open);
    return fade;
}

float getNextGain(TransportFade& fade)
{
    auto gain = 0.f;
    fade.fill(Span<float>(&gain, 1));
    return gain;
}

bool isRising(const Gains& gains)
{
    for (auto index = 1; index < fadeLength; ++index)
        if (gains[index] <= gains[index - 1])
            return false;

    return true;
}

auto tFadesIn = test("TransportFade/risesFromSilenceToFullGain") = []
{
    auto fade = makeFade(false);
    auto gains = Gains();

    check(fade.isSilent());
    check(getNextGain(fade) == 0.f);

    fade.fadeIn();
    check(fade.getFramesLeft() == fadeLength);
    fade.fill(gains);

    check(gains[0] > 0.f);
    check(gains[fadeLength - 1] < 1.f);
    check(isRising(gains));
    check(fade.getFramesLeft() == 0);
    check(getNextGain(fade) == 1.f);
};

auto tFadesOut = test("TransportFade/fallsToSilenceAndStaysThere") = []
{
    auto fade = makeFade(true);
    auto gains = Gains();

    fade.fadeOut();
    fade.fill(gains);

    check(gains[0] < 1.f);
    check(gains[fadeLength - 1] > 0.f);
    check(fade.isSilent());
    check(getNextGain(fade) == 0.f);
};

auto tTurnsAround = test("TransportFade/turnsAroundFromTheGainReached") = []
{
    auto fade = makeFade(true);

    fade.fadeOut();
    getNextGain(fade);
    getNextGain(fade);
    auto lastFalling = getNextGain(fade);

    fade.fadeIn();
    auto firstRising = getNextGain(fade);

    check(eacp::Maths::nearlyEqual(firstRising, lastFalling));
    check(fade.getFramesLeft() == 2);
};

auto tInstant = test("TransportFade/isInstantWithNoLength") = []
{
    auto fade = TransportFade();

    fade.fadeIn();
    check(getNextGain(fade) == 1.f);

    fade.fadeOut();
    check(fade.isSilent());
};
} // namespace TransportFadeTests
