#pragma once

#include <EDrums/Groove/Groove.h>
#include <TestSupport/SyntheticDrums.h>

namespace EDrums::GrooveTesting
{
using namespace EDrums::Testing;

constexpr auto overheadDelay = 144;

// A recorded kit: close kick and snare mics, and an overhead hearing both
// overheadDelay frames later, each with its own noise floor.
struct TestKit
{
    FrameCount getLength() const { return audio.front()->getNumFrames(); }

    Vector<SourceAudio> audio;
    Vector<DrumTrackSettings> tracks;
};

inline TestKit
    makeKit(const Vector<int>& kicks, const Vector<int>& snares, int length)
{
    auto kick = Vector<float>(length);
    auto snare = Vector<float>(length);
    auto overhead = Vector<float>(length);

    for (auto position: kicks)
        addThump(kick, position, 0.9f);

    for (auto index = 0; index < snares.size(); ++index)
        addNoiseBurst(snare, snares[index], 0.7f, (unsigned) index + 1);

    for (auto index = overheadDelay; index < length; ++index)
        overhead[index] =
            0.3f * kick[index - overheadDelay] - 0.4f * snare[index - overheadDelay];

    addNoiseFloor(kick, 0.0005f, 11);
    addNoiseFloor(snare, 0.0005f, 12);
    addNoiseFloor(overhead, 0.0005f, 13);

    return {.audio = {makeDrumSource(kick),
                      makeDrumSource(snare),
                      makeDrumSource(overhead)},
            .tracks = {{.role = DrumRole::Kick},
                       {.role = DrumRole::Snare},
                       {.role = DrumRole::Overhead}}};
}

inline HitMap analyseKit(const TestKit& kit)
{
    auto map = HitMap(drumSampleRate, kit.tracks);
    auto tracks = map.getTracksToAnalyse(kit.audio);
    map.setAnalysis(analyseTransients(tracks));
    return map;
}
} // namespace EDrums::GrooveTesting
