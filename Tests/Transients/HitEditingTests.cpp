#include <EDrums/Transients/Transients.h>

#include <NanoTest/NanoTest.h>

using namespace nano;
using namespace EDrums;

namespace HitEditingTests
{
constexpr auto preRoll = FrameCount {100};

// Two hits: a snare at 1000 heard by the overhead (track 1) at 1010 once
// aligned, and a kick (track 2) alone at 5000.
Vector<Hit> makeHits()
{
    auto tracks = Vector<TrackOnsets> {
        {.role = DrumRole::Snare, .onsets = {{.position = 1000, .strength = 1.f}}},
        {.role = DrumRole::Overhead,
         .onsets = {{.position = 1210, .strength = 1.f}},
         .delay = 200},
        {.role = DrumRole::Kick, .onsets = {{.position = 5000, .strength = 1.f}}},
    };

    return groupIntoHits(tracks, 48000.0, {.preRollSeconds = 100.0 / 48000.0});
}

auto tAdd = test("HitEditing/addsAHitByHandInPositionOrder") = []
{
    auto hits = addHit(makeHits(), 3000, preRoll);

    check(hits.size() == 3);
    check(hits[1].position == 3000);
    check(hits[1].cutPoint == 2900);
    check(hits[1].triggerTrack == Hit::noTrigger);
    check(hits[1].onsets.empty());
};

auto tRemove = test("HitEditing/removesAHit") = []
{
    auto hits = removeHit(makeHits(), 0);

    check(hits.size() == 1);
    check(hits[0].position == 5000);
    check(removeHit(hits, 5).size() == 1);
};

auto tNudge = test("HitEditing/nudgesAHitAndItsCutKeepingTheOrder") = []
{
    auto original = makeHits();
    auto nudged = nudgeHit(original, 0, 20, preRoll);

    check(nudged[0].position == 1020);
    check(nudged[0].cutPoint == 920);
    check(original[0].position == 1000);

    auto reordered = nudgeHit(original, 1, -4500, preRoll);
    check(reordered[0].position == 500);
    check(reordered[0].triggerTrack == 2);

    auto clamped = nudgeHit(original, 0, -5000, preRoll);
    check(clamped[0].position == 0);
    check(clamped[0].cutPoint == 0);
};

auto tTrigger = test("HitEditing/changingTheTriggerTrackMovesTheCut") = []
{
    auto hits = setTriggerTrack(makeHits(), 0, 1, preRoll);

    check(hits[0].triggerTrack == 1);
    check(hits[0].position == 1010);
    check(hits[0].cutPoint == 910);

    auto unchanged = setTriggerTrack(makeHits(), 0, 2, preRoll);
    check(unchanged[0].triggerTrack == 0);
    check(unchanged[0].position == 1000);
};

auto tNearest = test("HitEditing/findsTheNearestHit") = []
{
    auto hits = makeHits();

    check(findNearestHit(hits, 0) == 0);
    check(findNearestHit(hits, 4000) == 1);
    check(findNearestHit({}, 4000) == -1);
};
} // namespace HitEditingTests
