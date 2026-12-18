#include <EDrums/Core/Core.h>

#include <NanoTest/NanoTest.h>

using namespace nano;
using namespace EDrums;

auto tFormatsZero = test("TimeFormat/formatsZero") = []
{ check(formatFramesAsTime(0, 48000.0) == "0:00.000"); };

auto tFormatsMinutesSecondsAndMilliseconds =
    test("TimeFormat/formatsMinutesSecondsAndMilliseconds") = []
{
    auto frames = (FrameCount) (65.25 * 48000.0);
    check(formatFramesAsTime(frames, 48000.0) == "1:05.250");
};

auto tFormatsZeroWithoutARate = test("TimeFormat/formatsZeroWithoutARate") = []
{ check(formatFramesAsTime(48000, 0.0) == "0:00.000"); };

auto tFormatsSampleRate = test("TimeFormat/formatsSampleRateAsWholeHertz") = []
{ check(formatSampleRate(44100.0) == "44100 Hz"); };
