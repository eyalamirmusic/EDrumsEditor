#include <EDrums/Edit/Edit.h>

#include <eacp/Core/Maths/Constants.h>
#include <NanoTest/NanoTest.h>

using namespace nano;
using namespace EDrums;

namespace FadesTests
{
auto tEqualPower = test("Fades/fadeInAndOutKeepConstantPower") = []
{
    constexpr auto length = FrameCount {64};

    for (auto position = FrameCount {0}; position < length; ++position)
    {
        auto in = getFadeInGain(position, length);
        auto out = getFadeOutGain(position, length);

        check(eacp::Maths::nearlyEqual(in * in + out * out, 1.f, 1e-6f));
    }
};

auto tMidpoint = test("Fades/crossAtMinusThreeDecibelsInTheMiddle") = []
{
    auto halfPower = 0.70710678f;

    check(eacp::Maths::nearlyEqual(getFadeInGain(1, 3), halfPower, 1e-6f));
    check(eacp::Maths::nearlyEqual(getFadeOutGain(1, 3), halfPower, 1e-6f));
};

auto tRises = test("Fades/fadeInRisesWithoutReachingZeroOrOne") = []
{
    constexpr auto length = FrameCount {16};
    auto previous = 0.f;

    for (auto position = FrameCount {0}; position < length; ++position)
    {
        auto gain = getFadeInGain(position, length);

        check(gain > previous);
        check(gain < 1.f);
        previous = gain;
    }
};

auto tMirrors = test("Fades/fadeOutMirrorsFadeIn") = []
{
    constexpr auto length = FrameCount {10};

    for (auto position = FrameCount {0}; position < length; ++position)
        check(eacp::Maths::nearlyEqual(getFadeOutGain(position, length),
                                       getFadeInGain(length - 1 - position, length),
                                       1e-6f));
};

auto tNoFade = test("Fades/anEmptyFadeLeavesTheGainAtOne") = []
{
    check(getFadeInGain(0, 0) == 1.f);
    check(getFadeOutGain(0, 0) == 1.f);
};
} // namespace FadesTests
