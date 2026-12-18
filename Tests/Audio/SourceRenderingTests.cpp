#include <EDrums/Audio/Audio.h>

#include <NanoTest/NanoTest.h>

using namespace nano;
using namespace EDrums;

namespace SourceRenderingTests
{
MS::Smoother makeSteadyGain(float gain)
{
    auto smoother = MS::Smoother();
    smoother.reset(gain);
    return smoother;
}

auto tMapsChannels =
    test("SourceRendering/mapsMonoToEveryChannelAndStereoThrough") = []
{
    check(getSourceChannelFor(0, 1) == 0);
    check(getSourceChannelFor(1, 1) == 0);
    check(getSourceChannelFor(1, 2) == 1);
    check(getSourceChannelFor(2, 2) == -1);
};

auto tSilent = test("SourceRendering/silentOnlyAtASteadyZeroGain") = []
{
    auto gliding = makeSteadyGain(0.f);
    gliding.setSampleRate(48000.0);
    gliding.setRampTime(0.01f);
    gliding.setTarget(1.f);

    check(isSilent(makeSteadyGain(0.f)));
    check(!isSilent(makeSteadyGain(0.5f)));
    check(!isSilent(gliding));
};

auto tFillsGains = test("SourceRendering/fillsTheGainTimesTheEnvelope") = []
{
    auto gain = makeSteadyGain(0.5f);
    auto envelope = Array<float, 3> {1.f, 0.5f, 0.f};
    auto gains = Array<float, 3> {};

    fillGains(gain, envelope, gains);

    check(gains[0] == 0.5f);
    check(gains[1] == 0.25f);
    check(gains[2] == 0.f);
};

auto tAdds = test("SourceRendering/addsEachFrameScaledByItsGain") = []
{
    auto audio = Array<float, 3> {1.f, 2.f, 4.f};
    auto gains = Array<float, 3> {1.f, 0.5f, 0.25f};
    auto output = Array<float, 3> {0.25f, 0.25f, 0.25f};

    addWithGains(audio, gains, output);

    check(output[0] == 1.25f);
    check(output[1] == 1.25f);
    check(output[2] == 1.25f);
};

auto tCrossfades = test("SourceRendering/crossfadesFromOneSignalIntoAnother") = []
{
    auto from = Array<float, 3> {1.f, 1.f, 1.f};
    auto weights = Array<float, 3> {0.f, 0.25f, 1.f};
    auto to = Array<float, 3> {-1.f, -1.f, -1.f};

    crossfadeInto(from, weights, to);

    check(to[0] == 1.f);
    check(to[1] == 0.5f);
    check(to[2] == -1.f);
};
} // namespace SourceRenderingTests
