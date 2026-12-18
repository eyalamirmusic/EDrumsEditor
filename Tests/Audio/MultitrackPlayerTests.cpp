#include <EDrums/Audio/Audio.h>
#include <TestSupport/TestAudio.h>

#include <eacp/Core/Maths/Constants.h>

#include <NanoTest/NanoTest.h>

using namespace nano;
using namespace EDrums;
using namespace EDrums::Testing;

namespace MultitrackPlayerTests
{
constexpr auto sampleRate = 48000.0;
constexpr auto blockSize = 64;
constexpr auto sourceLength = 48000;
constexpr auto blocksPastGainRamp = 32;
constexpr auto mixTolerance = 1e-4f;

SourceAudio makeConstantSource(float value, int numFrames = sourceLength)
{
    return MS::MSampler::makeSample(makeConstantBuffer(1, numFrames, value),
                                    sampleRate);
}

struct PlayerFixture
{
    explicit PlayerFixture(SourceList sources)
    {
        player.prepare({.sampleRate = sampleRate,
                        .maxBlockSize = blockSize,
                        .layout = MS::BusLayout::stereoOut()});
        player.setSources(makeSharedSourceList(std::move(sources)));
    }

    void renderBlocks(int numBlocks)
    {
        for (auto block = 0; block < numBlocks; ++block)
            player.render(output);
    }

    float getLastSample() const
    {
        return output.getChannel(0)[(std::size_t) blockSize - 1];
    }

    bool lastSampleIsNear(float expected) const
    {
        return eacp::Maths::nearlyEqual(getLastSample(), expected, mixTolerance);
    }

    MultitrackPlayer player;
    MS::Buffer output {2, blockSize};
};

auto tSilentWhileStopped = test("MultitrackPlayer/rendersSilenceWhileStopped") = []
{
    auto fixture = PlayerFixture({makeConstantSource(0.5f)});

    fixture.renderBlocks(1);

    check(fixture.getLastSample() == 0.f);
    check(!fixture.player.isPlaying());
    check(fixture.player.getPosition() == 0);
};

auto tSumsTracks = test("MultitrackPlayer/sumsEveryTrackAtUnityGain") = []
{
    auto fixture =
        PlayerFixture({makeConstantSource(0.25f), makeConstantSource(0.5f)});

    fixture.player.play();
    fixture.renderBlocks(1);

    check(fixture.lastSampleIsNear(0.75f));
    check(fixture.player.isPlaying());
    check(fixture.player.getPosition() == blockSize);
};

auto tMutes = test("MultitrackPlayer/leavesAMutedTrackOut") = []
{
    auto fixture =
        PlayerFixture({makeConstantSource(0.25f), makeConstantSource(0.5f)});

    fixture.player.setChannelSettings(1, {.muted = true});
    fixture.player.play();
    fixture.renderBlocks(blocksPastGainRamp);

    check(fixture.lastSampleIsNear(0.25f));
};

auto tSolos = test("MultitrackPlayer/playsOnlyTheSoloedTracks") = []
{
    auto fixture = PlayerFixture({makeConstantSource(0.125f),
                                  makeConstantSource(0.25f),
                                  makeConstantSource(0.5f)});

    fixture.player.setChannelSettings(0, {.soloed = true});
    fixture.player.setChannelSettings(2, {.soloed = true});
    fixture.player.play();
    fixture.renderBlocks(blocksPastGainRamp);

    check(fixture.lastSampleIsNear(0.625f));
};

auto tAppliesGain = test("MultitrackPlayer/appliesEachTracksGain") = []
{
    auto fixture =
        PlayerFixture({makeConstantSource(0.5f), makeConstantSource(0.5f)});

    fixture.player.setChannelSettings(0, {.gainDecibels = -20.f});
    fixture.player.play();
    fixture.renderBlocks(blocksPastGainRamp);

    check(fixture.lastSampleIsNear(0.55f));
};

auto tStopsAtEnd = test("MultitrackPlayer/stopsAtTheEndOfTheLongestTrack") = []
{
    auto fixture = PlayerFixture({makeConstantSource(0.5f, blockSize),
                                  makeConstantSource(0.5f, blockSize * 2)});

    fixture.player.play();
    fixture.renderBlocks(3);

    check(!fixture.player.isPlaying());
    check(fixture.player.getPosition() == blockSize * 2);
    check(fixture.player.getLength() == blockSize * 2);
    check(fixture.getLastSample() == 0.f);
};

auto tRestartsFromEnd = test("MultitrackPlayer/playFromTheEndStartsOver") = []
{
    auto fixture = PlayerFixture({makeConstantSource(0.5f, blockSize)});

    fixture.player.play();
    fixture.renderBlocks(2);
    fixture.player.play();
    fixture.renderBlocks(1);

    check(fixture.player.getPosition() == blockSize);
};

auto tSeeks = test("MultitrackPlayer/movesThePositionOnRequest") = []
{
    auto fixture = PlayerFixture({makeConstantSource(0.5f)});

    fixture.player.setPosition(1000);
    fixture.player.play();
    fixture.renderBlocks(1);
    fixture.player.stop();
    fixture.renderBlocks(1);

    check(!fixture.player.isPlaying());
    check(fixture.player.getPosition() == 1000 + blockSize);
};
} // namespace MultitrackPlayerTests
