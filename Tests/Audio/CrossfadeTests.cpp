#include <EDrums/Audio/Audio.h>

#include <NanoTest/NanoTest.h>

using namespace nano;
using namespace EDrums;

namespace CrossfadeTests
{
constexpr auto crossfadeLength = 4;

auto tIdle = test("Crossfade/givesTheNewSignalFullWeightWhenIdle") = []
{
    auto crossfade = Crossfade();
    crossfade.setLength(crossfadeLength);
    auto weights = Array<float, 2> {};

    crossfade.fill(weights);

    check(!crossfade.isActive());
    check(weights[0] == 1.f);
    check(weights[1] == 1.f);
};

auto tRises = test("Crossfade/risesLinearlyThenStaysAtFullWeight") = []
{
    auto crossfade = Crossfade();
    crossfade.setLength(crossfadeLength);
    auto weights = Array<float, crossfadeLength + 1> {};

    crossfade.start();
    check(crossfade.isActive());
    crossfade.fill(weights);

    check(weights[0] == 0.125f);
    check(weights[1] == 0.375f);
    check(weights[3] == 0.875f);
    check(weights[4] == 1.f);
    check(!crossfade.isActive());
};

auto tFinishes = test("Crossfade/finishesOnRequest") = []
{
    auto crossfade = Crossfade();
    crossfade.setLength(crossfadeLength);

    crossfade.start();
    crossfade.finish();

    check(!crossfade.isActive());
};
} // namespace CrossfadeTests
