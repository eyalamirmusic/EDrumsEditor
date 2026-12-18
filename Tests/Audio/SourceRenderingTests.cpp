#include <EDrums/Audio/Audio.h>
#include <TestSupport/TestAudio.h>

#include <NanoTest/NanoTest.h>

using namespace nano;
using namespace EDrums;
using namespace EDrums::Testing;

namespace SourceRenderingTests
{
MS::Smoother makeSteadyGain(float gain)
{
    auto smoother = MS::Smoother();
    smoother.reset(gain);
    return smoother;
}

float sampleAt(const MS::Buffer& buffer, int channel, int frame)
{
    return buffer.getChannel(channel)[(std::size_t) frame];
}

auto tMapsChannels =
    test("SourceRendering/mapsMonoToEveryChannelAndStereoThrough") = []
{
    check(getSourceChannelFor(0, 1) == 0);
    check(getSourceChannelFor(1, 1) == 0);
    check(getSourceChannelFor(1, 2) == 1);
    check(getSourceChannelFor(2, 2) == -1);
};

auto tAddsMonoToBothSides = test("SourceRendering/addsAMonoSourceToBothSides") = []
{
    auto source = makeConstantBuffer(1, 16, 0.5f);
    auto output = makeConstantBuffer(2, 8, 0.25f);
    auto gain = makeSteadyGain(1.f);

    addSourceToOutput(source, 0, output, gain);

    check(sampleAt(output, 0, 0) == 0.75f);
    check(sampleAt(output, 1, 7) == 0.75f);
};

auto tReadsFromStart = test("SourceRendering/readsFromTheStartFrameWithGain") = []
{
    auto source = makeBuffer(2, 32, getRampSample);
    auto output = makeConstantBuffer(2, 4, 0.f);
    auto gain = makeSteadyGain(0.5f);

    addSourceToOutput(source, 10, output, gain);

    check(sampleAt(output, 0, 0) == 0.5f * getRampSample(0, 10));
    check(sampleAt(output, 1, 3) == 0.5f * getRampSample(1, 13));
};

auto tSilentPastTheEnd = test("SourceRendering/addsNothingPastTheSourceEnd") = []
{
    auto source = makeConstantBuffer(1, 4, 1.f);
    auto output = makeConstantBuffer(2, 8, 0.f);
    auto gain = makeSteadyGain(1.f);

    addSourceToOutput(source, 2, output, gain);

    check(sampleAt(output, 0, 1) == 1.f);
    check(sampleAt(output, 0, 2) == 0.f);
    check(sampleAt(output, 1, 7) == 0.f);
};
} // namespace SourceRenderingTests
