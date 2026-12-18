#include <EDrums/Timing/Timing.h>

#include <NanoTest/NanoTest.h>

using namespace nano;
using namespace EDrums;

namespace BarFormatTests
{
constexpr auto sampleRate = 48000.0;

auto tStart = test("BarFormat/theStartIsBarOneBeatOne") = []
{ check(formatBarPosition({}, {}) == "1.1.1"); };

auto tBarBeatSixteenth = test("BarFormat/formatsBarBeatAndSixteenth") = []
{
    check(formatBarPosition({.bar = 11, .beat = 2.25}, {4, 4}) == "12.3.2");
    check(formatBarPosition({.bar = 0, .beat = 3.99}, {4, 4}) == "1.4.4");
};

auto tCompoundMeter = test("BarFormat/countsEighthsIn6_8") = []
{
    check(formatBarPosition({.bar = 1, .beat = 3.5}, {6, 8}) == "2.4.2");
    check(formatBarPosition({.bar = 0, .beat = 1.0}, {3, 2}) == "1.2.1");
};

auto tFrames = test("BarFormat/formatsAFramePosition") = []
{
    auto map = TempoMap::fixed(120.0);
    auto frames = map.quarterNotesToFrames(46.25, sampleRate);

    check(formatFramesAsBarPosition(map, frames, sampleRate) == "12.3.2");
    check(formatFramesAsBarPosition(map, 95999, sampleRate) == "1.4.4");
    check(formatFramesAsBarPosition(map, 96000, sampleRate) == "2.1.1");
};

auto tRoundedFrames = test("BarFormat/aBarLineRoundedToAFrameShowsItsBar") = []
{
    auto map = TempoMap::fixed(133.0, {7, 8});

    for (auto bar = 0; bar < 200; ++bar)
    {
        auto frames = map.quarterNotesToFrames(map.getBarStart(bar), sampleRate);
        auto expected = eacp::Strings::format("{}.1.1", bar + 1);

        check(formatFramesAsBarPosition(map, frames, sampleRate) == expected);
    }
};
} // namespace BarFormatTests
