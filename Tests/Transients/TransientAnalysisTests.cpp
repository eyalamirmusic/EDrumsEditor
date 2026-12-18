#include <EDrums/Transients/Transients.h>
#include <TestSupport/SyntheticDrums.h>

#include <NanoTest/NanoTest.h>

using namespace nano;
using namespace EDrums;
using namespace EDrums::Testing;

namespace TransientAnalysisTests
{
constexpr auto overheadDelay = 144;
constexpr auto numBeats = 6;
constexpr auto beatLength = 12000;

int getKickPosition(int beat)
{
    return 6000 + beat * beatLength;
}

int getSnarePosition(int beat)
{
    return getKickPosition(beat) + beatLength / 2 + 37;
}

SourceAudio makeSource(const Vector<float>& audio)
{
    auto buffer = MS::Buffer(1, audio.size());
    std::ranges::copy(audio, buffer.getChannel(0).begin());
    return MS::MSampler::makeSample(std::move(buffer), drumSampleRate);
}

Vector<TrackToAnalyse> makeKit()
{
    auto kick = makeSilence(1.6);
    auto snare = makeSilence(1.6);

    for (auto beat = 0; beat < numBeats; ++beat)
    {
        addThump(kick, getKickPosition(beat), 0.9f);
        addNoiseBurst(snare, getSnarePosition(beat), 0.7f, (unsigned) beat + 1);
    }

    auto overhead = makeSilence(1.6);

    for (auto index = overheadDelay; index < overhead.size(); ++index)
        overhead[index] =
            0.3f * kick[index - overheadDelay] - 0.4f * snare[index - overheadDelay];

    addNoiseFloor(kick, 0.0005f, 11);
    addNoiseFloor(snare, 0.0005f, 12);
    addNoiseFloor(overhead, 0.0005f, 13);

    return {
        {.audio = makeSource(kick), .role = DrumRole::Kick},
        {.audio = makeSource(snare), .role = DrumRole::Snare},
        {.audio = makeSource(overhead), .role = DrumRole::Overhead},
        {.audio = nullptr, .role = DrumRole::Tom},
    };
}

auto tAnalysesKit = test("TransientAnalysis/cutsEachHitAtItsCloseMic") = []
{
    auto kit = makeKit();
    auto analysis = analyseTransients(kit);
    auto preRoll = getPreRollFrames({}, drumSampleRate);

    check(analysis.tracks.size() == 4);
    check(analysis.tracks[0].onsets.size() == numBeats);
    check(analysis.tracks[1].onsets.size() == numBeats);
    check(analysis.tracks[2].delay == overheadDelay);
    check(analysis.tracks[3].onsets.empty());
    check(analysis.tracks[3].role == DrumRole::Tom);
    check(analysis.hits.size() == 2 * numBeats);

    for (auto index = 0; index < analysis.hits.size(); ++index)
    {
        auto& hit = analysis.hits[index];
        auto isKick = index % 2 == 0;
        auto expected =
            isKick ? getKickPosition(index / 2) : getSnarePosition(index / 2);
        auto tolerance = isKick ? toFrames(0.001) : 4;

        check(hit.triggerTrack == (isKick ? 0 : 1));
        check(std::abs(hit.position - expected) <= tolerance);
        check(hit.cutPoint == hit.position - preRoll);

        // The overhead's kick is too faint beside its snare to count as an
        // onset, so only snare hits are heard by two tracks.
        check(hit.onsets.size() == (isKick ? 1 : 2));
    }
};

auto tEmpty = test("TransientAnalysis/handlesNoTracks") = []
{
    auto analysis = analyseTransients({});

    check(analysis.tracks.empty());
    check(analysis.hits.empty());
};
} // namespace TransientAnalysisTests
