#include <EDrums/Transients/Transients.h>

#include <NanoTest/NanoTest.h>

using namespace nano;
using namespace EDrums;

namespace HitGroupingTests
{
constexpr auto sampleRate = 48000.0;
constexpr auto preRoll = 480;
constexpr auto overheadDelay = 144;

TrackOnsets makeTrack(DrumRole role, Vector<Onset> onsets, FrameCount delay = 0)
{
    return {.role = role, .onsets = std::move(onsets), .delay = delay};
}

auto tMergesDelayedOverhead =
    test("HitGrouping/mergesACloseMicAndADelayedOverheadIntoOneHit") = []
{
    auto tracks = Vector<TrackOnsets> {
        makeTrack(DrumRole::Snare, {{.position = 10000, .strength = 1.f}}),
        makeTrack(DrumRole::Overhead,
                  {{.position = 10000 + overheadDelay + 3, .strength = 1.f}},
                  overheadDelay),
    };

    auto hits = groupIntoHits(tracks, sampleRate);

    check(hits.size() == 1);
    check(hits[0].onsets.size() == 2);
    check(hits[0].triggerTrack == 0);
    check(hits[0].position == 10000);
    check(hits[0].cutPoint == 10000 - preRoll);
    check(getPreRollFrames({}, sampleRate) == preRoll);
};

auto tWithoutDelay =
    test("HitGrouping/aLateOverheadStillTriggersNothingEarlier") = []
{
    auto tracks = Vector<TrackOnsets> {
        makeTrack(DrumRole::Overhead, {{.position = 5000, .strength = 1.f}}),
        makeTrack(DrumRole::Kick, {{.position = 5300, .strength = 1.f}}),
    };

    auto hits = groupIntoHits(tracks, sampleRate);

    check(hits.size() == 1);
    check(hits[0].triggerTrack == 1);
    check(hits[0].cutPoint == 5300 - preRoll);
};

auto tSeparate = test("HitGrouping/hitsFurtherApartThanTheWindowStaySeparate") = []
{
    auto tracks = Vector<TrackOnsets> {
        makeTrack(DrumRole::Kick,
                  {{.position = 1000, .strength = 1.f},
                   {.position = 1000 + 2880, .strength = 1.f}}),
    };

    auto hits = groupIntoHits(tracks, sampleRate);

    check(hits.size() == 2);
    check(hits.size() == 2 && hits[1].position == 3880);

    auto wide = groupIntoHits(tracks, sampleRate, {.windowSeconds = 0.07});
    check(wide.size() == 1);
};

auto tAmbientOnly = test("HitGrouping/aHitOnlyTheRoomHeardFallsBackToIt") = []
{
    auto tracks = Vector<TrackOnsets> {
        makeTrack(DrumRole::Kick, {}),
        makeTrack(DrumRole::Room, {{.position = 20600, .strength = 0.8f}}, 600),
    };

    auto hits = groupIntoHits(tracks, sampleRate);

    check(hits.size() == 1);
    check(hits[0].triggerTrack == 1);
    check(hits[0].position == 20000);
};

auto tConfident = test("HitGrouping/weakEarlyBleedDoesNotTrigger") = []
{
    auto tracks = Vector<TrackOnsets> {
        makeTrack(DrumRole::Kick, {{.position = 990, .strength = 0.05f}}),
        makeTrack(DrumRole::Snare, {{.position = 1000, .strength = 0.9f}}),
    };

    auto hits = groupIntoHits(tracks, sampleRate);

    check(hits.size() == 1);
    check(hits[0].triggerTrack == 1);
    check(hits[0].cutPoint == 1000 - preRoll);
};

auto tPriority = test("HitGrouping/simultaneousOnsetsGoToTheHigherPriorityRole") = []
{
    auto tracks = Vector<TrackOnsets> {
        makeTrack(DrumRole::HiHat, {{.position = 4000, .strength = 1.f}}),
        makeTrack(DrumRole::Kick, {{.position = 4000, .strength = 1.f}}),
    };

    auto hits = groupIntoHits(tracks, sampleRate);

    check(hits.size() == 1);
    check(hits[0].triggerTrack == 1);
};

auto tCutClamped = test("HitGrouping/theCutNeverGoesBeforeTheStart") = []
{
    auto tracks = Vector<TrackOnsets> {
        makeTrack(DrumRole::Kick, {{.position = 10, .strength = 1.f}})};

    auto hits = groupIntoHits(tracks, sampleRate);

    check(hits.size() == 1);
    check(hits[0].cutPoint == 0);
    check(groupIntoHits({}, sampleRate).empty());
};
} // namespace HitGroupingTests
