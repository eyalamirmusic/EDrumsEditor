#include <EDrums/Audio/Audio.h>
#include <TestSupport/TestAudio.h>

#include <eacp/Core/Maths/Constants.h>

#include <NanoTest/NanoTest.h>

#include <cmath>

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
constexpr auto maxStepWithoutClick = 0.01f;

const auto fadeLength =
    (int) secondsToFrames(MultitrackPlayer::transportFadeSeconds, sampleRate);
const auto blocksPastFade = fadeLength / blockSize + 1;

SourceAudio makeSourceAudio(MS::Buffer buffer)
{
    return MS::MSampler::makeSample(std::move(buffer), sampleRate);
}

PlayerSource makeConstantSource(float value, int numFrames = sourceLength)
{
    return {.audio = makeSourceAudio(makeConstantBuffer(1, numFrames, value))};
}

PlayerSource makeRampSource(int numFrames, bool followsEdit)
{
    return {.audio = makeSourceAudio(makeBuffer(1, numFrames, getRampSample)),
            .followsEdit = followsEdit};
}

// The 3000-frame source split at 1000 and its second half moved 500 frames
// later: a gap from 1000 to 1500, then source frame 1000 onwards.
constexpr auto editedSourceLength = 3000;
constexpr auto splitFrame = 1000;
constexpr auto moveOffset = 500;

EditList makeSplitAndMovedList()
{
    auto list = EditList(editedSourceLength);
    list.split(splitFrame);
    list.moveSegment(1, moveOffset);
    return list;
}

float getEditedSample(int timelineFrame)
{
    if (timelineFrame < splitFrame)
        return getRampSample(0, timelineFrame);

    if (timelineFrame < splitFrame + moveOffset)
        return 0.f;

    return getRampSample(0, timelineFrame - moveOffset);
}

float getLargestStep(const Vector<float>& samples)
{
    auto largest = 0.f;

    for (auto index = 1; index < samples.size(); ++index)
        largest = std::max(largest, std::abs(samples[index] - samples[index - 1]));

    return largest;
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

    // Renders block by block, keeping every sample of the left channel.
    void renderBlocks(int numBlocks)
    {
        for (auto block = 0; block < numBlocks; ++block)
        {
            player.render(output);

            for (auto sample: output.getChannel(0))
                rendered.add(sample);
        }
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
    Vector<float> rendered;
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
    fixture.renderBlocks(blocksPastFade);

    check(fixture.lastSampleIsNear(0.75f));
    check(fixture.player.isPlaying());
    check(fixture.player.getPosition() == blocksPastFade * blockSize);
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

auto tMixesEditedTracks = test("MultitrackPlayer/mixesTracksThatFollowTheEdit") = []
{
    auto drum = makeConstantSource(0.5f);
    drum.followsEdit = true;
    auto fixture = PlayerFixture({drum, makeConstantSource(0.25f)});

    fixture.player.setEditList(makeSharedEditList(EditList(sourceLength)));
    fixture.player.setChannelSettings(1, {.muted = true});
    fixture.player.play();
    fixture.renderBlocks(blocksPastGainRamp);

    check(fixture.lastSampleIsNear(0.5f));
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
    fixture.renderBlocks(blocksPastFade);
    fixture.player.stop();
    fixture.renderBlocks(blocksPastFade);

    auto playedFrames = blocksPastFade * blockSize + fadeLength;
    check(!fixture.player.isPlaying());
    check(fixture.player.getPosition() == 1000 + playedFrames);
};

auto tPlaysTheEdit = test("MultitrackPlayer/playsDrumTracksThroughTheEdit") = []
{
    auto fixture = PlayerFixture({makeRampSource(editedSourceLength, true)});
    auto list = makeSplitAndMovedList();

    fixture.player.setEditList(makeSharedEditList(list));
    fixture.player.play();
    fixture.renderBlocks(editedSourceLength / blockSize);

    check(fixture.player.getLength() == list.getTimelineLength());

    for (auto frame = fadeLength; frame < fixture.rendered.size(); ++frame)
        check(fixture.rendered[frame] == getEditedSample(frame));
};

auto tGuidesUnedited = test("MultitrackPlayer/playsGuideTracksAsRecorded") = []
{
    auto fixture = PlayerFixture(
        {makeConstantSource(0.f), makeRampSource(editedSourceLength, false)});
    fixture.player.setEditList(makeSharedEditList(makeSplitAndMovedList()));
    fixture.player.play();
    fixture.renderBlocks(editedSourceLength / blockSize);

    for (auto frame = fadeLength; frame < fixture.rendered.size(); ++frame)
        check(fixture.rendered[frame] == getRampSample(0, frame));
};

auto tLength = test("MultitrackPlayer/playsToTheEndOfTheEditOrTheLongestGuide") = []
{
    auto drum = makeRampSource(editedSourceLength, true);
    auto shortGuide = makeRampSource(editedSourceLength, false);
    auto longGuide = makeRampSource(editedSourceLength * 2, false);
    auto edit = makeSplitAndMovedList();

    check(getPlaybackLength({drum, shortGuide}, &edit) == edit.getTimelineLength());
    check(getPlaybackLength({drum, longGuide}, &edit) == editedSourceLength * 2);
    check(getPlaybackLength({drum}, nullptr) == editedSourceLength);
};

auto tFadesStop = test("MultitrackPlayer/fadesOutOnStopWithoutAClick") = []
{
    auto fixture = PlayerFixture({makeConstantSource(0.5f)});

    fixture.player.play();
    fixture.renderBlocks(blocksPastFade);
    fixture.player.stop();
    fixture.renderBlocks(blocksPastFade);

    check(fixture.rendered.back() == 0.f);
    check(getLargestStep(fixture.rendered) < maxStepWithoutClick);
};

auto tFadesSeek = test("MultitrackPlayer/fadesAcrossAJumpWithoutAClick") = []
{
    auto levels = makeBuffer(1,
                             sourceLength,
                             [](int, int frame)
                             { return frame < sourceLength / 2 ? 0.5f : -0.5f; });
    auto fixture = PlayerFixture({{.audio = makeSourceAudio(std::move(levels))}});

    fixture.player.play();
    fixture.renderBlocks(blocksPastFade);
    fixture.player.setPosition(sourceLength / 2);
    fixture.renderBlocks(blocksPastFade * 2);

    check(fixture.player.getPosition() > sourceLength / 2);
    check(fixture.lastSampleIsNear(-0.5f));
    check(getLargestStep(fixture.rendered) < maxStepWithoutClick);
};

auto tKeepsCommands = test("MultitrackPlayer/keepsCommandsTheQueueHasNoRoomFor") = []
{
    auto fixture = PlayerFixture({makeConstantSource(0.5f)});
    auto numCommands = MultitrackPlayer::commandQueueSize + 10;

    for (auto position = 1; position <= numCommands; ++position)
        fixture.player.setPosition(position);

    check(fixture.player.getNumPendingCommands() > 0);

    fixture.renderBlocks(1);
    fixture.player.sendPendingCommands();
    fixture.renderBlocks(1);

    check(fixture.player.getNumPendingCommands() == 0);
    check(fixture.player.getPosition() == numCommands);
};

auto tCoalesces =
    test("MultitrackPlayer/keepsOnlyTheLatestWaitingCommandOfEachKind") = []
{
    auto drum = makeConstantSource(0.5f);
    drum.followsEdit = true;
    auto fixture = PlayerFixture({drum});
    auto numCommands = MultitrackPlayer::commandQueueSize * 3;

    for (auto index = 1; index <= numCommands; ++index)
    {
        fixture.player.setPosition(index);
        fixture.player.setEditList(makeSharedEditList(EditList(index)));
        fixture.player.setSources(makeSharedSourceList({drum}));
        fixture.player.play();
        fixture.player.stop();
    }

    check(fixture.player.getNumPendingCommands() == 4);

    fixture.renderBlocks(1);
    fixture.player.sendPendingCommands();
    fixture.renderBlocks(blocksPastFade);

    check(fixture.player.getNumPendingCommands() == 0);
    check(fixture.player.getPosition() == numCommands);
    check(fixture.player.getLength() == numCommands);
    check(!fixture.player.isPlaying());
};

auto tCrossfadesEdits =
    test("MultitrackPlayer/crossfadesToANewEditWithoutAClick") = []
{
    constexpr auto half = sourceLength / 2;
    auto levels = makeBuffer(
        1, sourceLength, [](int, int frame) { return frame < half ? 0.5f : -0.5f; });
    auto fixture = PlayerFixture(
        {{.audio = makeSourceAudio(std::move(levels)), .followsEdit = true}});
    auto laterHalfFirst = EditList::fromSegments(
        sourceLength, {{.source = makeFrameRange(half, sourceLength)}});

    fixture.player.setEditList(makeSharedEditList(EditList(sourceLength)));
    fixture.player.play();
    fixture.renderBlocks(blocksPastFade);
    fixture.player.setEditList(makeSharedEditList(*laterHalfFirst));
    fixture.renderBlocks(blocksPastFade * 4);

    check(fixture.player.isPlaying());
    check(fixture.lastSampleIsNear(-0.5f));
    check(getLargestStep(fixture.rendered) < maxStepWithoutClick);
};
} // namespace MultitrackPlayerTests
