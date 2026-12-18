#include <TestSupport/GrooveTestKit.h>

#include <NanoTest/NanoTest.h>

using namespace nano;
using namespace EDrums;
using namespace EDrums::GrooveTesting;

namespace HitMapTests
{
constexpr auto sampleRate = 48000.0;
constexpr auto preRoll = FrameCount {480};

constexpr auto kick = 0;
constexpr auto snare = 1;

Onset makeOnset(FrameCount position, float strength = 1.f)
{
    return {.position = position, .strength = strength};
}

// A kick track and a snare track; the snare also hears the kick at 20000, a
// little earlier and weaker.
HitMap makeMap()
{
    auto map =
        HitMap(sampleRate, {{.role = DrumRole::Kick}, {.role = DrumRole::Snare}});
    auto analysis = TransientAnalysis {
        .tracks = {
            {.role = DrumRole::Kick,
             .onsets = {makeOnset(10000), makeOnset(20000), makeOnset(40000)}},
            {.role = DrumRole::Snare,
             .onsets = {makeOnset(19900, 0.1f), makeOnset(30000)}},
        }};

    map.setAnalysis(analysis);
    return map;
}

Vector<FrameCount> getPositions(const HitMap& map)
{
    return EA::Vectors::transform(map.getHits(),
                                  [](const Hit& hit) { return hit.position; });
}

Vector<FrameCount> getOnsetPositions(const Vector<Onset>& onsets)
{
    return EA::Vectors::transform(onsets,
                                  [](const Onset& onset) { return onset.position; });
}

auto tGroups = test("HitMap/groupsTheAnalysedOnsetsIntoHits") = []
{
    auto map = makeMap();

    check(map.getPreRoll() == preRoll);
    check(map.getTrackOnsets().size() == 2);
    check(getPositions(map) == Vector<FrameCount> {10000, 20000, 30000, 40000});
    check(map.getHits()[1].triggerTrack == kick);
    check(map.getHits()[1].cutPoint == 20000 - preRoll);
    check(map.getHits()[1].onsets.size() == 2);
};

auto tEdits = test("HitMap/editsAddRemoveNudgeAndChooseTheTrigger") = []
{
    auto map = makeMap();

    map.addHit(25000);
    check(getPositions(map)
          == Vector<FrameCount> {10000, 20000, 25000, 30000, 40000});
    check(map.getHits()[2].triggerTrack == Hit::noTrigger);
    check(map.getHits()[2].cutPoint == 25000 - preRoll);

    map.removeHit(0);
    map.nudgeHit(2, 50);
    map.setTriggerTrack(0, snare);

    check(getPositions(map) == Vector<FrameCount> {19900, 25000, 30050, 40000});
    check(map.getHits()[0].triggerTrack == snare);
    check(map.getHits()[2].cutPoint == 30050 - preRoll);
};

auto tSurvivesRedetection = test("HitMap/editsSurviveFindingATracksOnsetsAgain") = []
{
    auto map = makeMap();
    map.removeHit(0);
    map.nudgeHit(1, -200);
    map.addHit(35000);

    map.setTrackOnsets(
        kick,
        {makeOnset(10000), makeOnset(20000), makeOnset(40000), makeOnset(50000)});

    check(getPositions(map)
          == Vector<FrameCount> {20000, 29800, 35000, 40000, 50000});
};

auto tSurvivesRegroup = test("HitMap/aNudgeFollowsItsHitWhenRegroupingMovesIt") = []
{
    auto map = makeMap();
    map.nudgeHit(1, 30);
    check(map.getHits()[1].position == 20030);

    map.setHitSettings({.confidentStrength = 0.05f});

    check(map.getHits()[1].triggerTrack == snare);
    check(map.getHits()[1].position == 19930);
    check(map.getHits()[1].cutPoint == 19930 - preRoll);
};

auto tIdleChange = test("HitMap/aChangeToAVanishedHitAppliesWhenItReturns") = []
{
    auto map = makeMap();
    map.removeHit(3);

    map.setTrackOnsets(kick, {makeOnset(10000), makeOnset(20000)});
    check(getPositions(map) == Vector<FrameCount> {10000, 20000, 30000});
    check(map.getChanges().size() == 1);

    map.setTrackOnsets(kick, {makeOnset(10000), makeOnset(20000), makeOnset(40010)});
    check(getPositions(map) == Vector<FrameCount> {10000, 20000, 30000});
};

auto tTriggerFallback =
    test("HitMap/aChosenTriggerFallsBackWhenItsTrackNoLongerHearsTheHit") = []
{
    auto map = makeMap();
    map.setTriggerTrack(1, snare);
    check(map.getHits()[1].position == 19900);

    map.setTrackOnsets(snare, {makeOnset(30000)});

    check(map.getHits()[1].triggerTrack == kick);
    check(map.getHits()[1].position == 20000);
};

auto tInvalid = test("HitMap/editsThatDoNotApplyChangeNothing") = []
{
    auto map = makeMap();
    map.addHit(25000);
    auto before = getPositions(map);

    map.removeHit(-1);
    map.removeHit(5);
    map.nudgeHit(5, 100);
    map.setTriggerTrack(0, snare);
    map.setTriggerTrack(2, kick);
    map.setTrackOnsets(7, {});

    check(getPositions(map) == before);
    check(map.getChanges().empty());
};

auto tNudgeClamp = test("HitMap/nudgingNeverGoesBeforeZero") = []
{
    auto map = makeMap();
    map.nudgeHit(0, -50000);
    check(map.getHits()[0].position == 0);
    check(map.getHits()[0].cutPoint == 0);

    map.nudgeHit(0, 100);
    check(map.getHits()[0].position == 100);
};

auto tSnapshots = test("HitMap/copiesAreIndependentSnapshots") = []
{
    auto original = makeMap();
    auto copy = original;

    copy.removeHit(0);
    copy.setHitSettings({.preRollSeconds = 0.005});

    check(original.getHits().size() == 4);
    check(original.getHits()[0].cutPoint == 10000 - preRoll);
    check(copy.getHits().size() == 3);
    check(copy.getHits()[0].cutPoint == 20000 - 240);
};

auto tSaved = test("HitMap/editsRestoreFromWhatWasSaved") = []
{
    auto edited = makeMap();
    edited.removeHit(0);
    edited.nudgeHit(1, 25);
    edited.addHit(5000);

    auto restored = makeMap();
    restored.setEdits(edited.getChanges(), edited.getAddedHits());

    check(getPositions(restored) == getPositions(edited));
};

auto tToAnalyse = test("HitMap/givesEachTrackItsAudioAndSettings") = []
{
    auto map = HitMap(sampleRate,
                      {{.role = DrumRole::Kick, .onsets = {.sensitivity = 0.7f}},
                       {.role = DrumRole::Room}});
    auto audio = Vector<SourceAudio> {makeDrumSource(makeSilence(0.01))};

    auto tracks = map.getTracksToAnalyse(audio);

    check(tracks.size() == 2);
    check(tracks[0].audio == audio[0]);
    check(tracks[0].onsets.sensitivity == 0.7f);
    check(tracks[1].audio == nullptr);
    check(tracks[1].role == DrumRole::Room);
};

auto tOneTrack = test("HitMap/givesOneTrackWithItsNewSettings") = []
{
    auto map = makeMap();
    auto audio = makeDrumSource(makeSilence(0.01));

    map.setOnsetSettings(snare, {.sensitivity = 0.2f});
    auto track = map.getTrackToAnalyse(snare, audio);

    check(track.audio == audio);
    check(track.role == DrumRole::Snare);
    check(track.onsets.sensitivity == 0.2f);
    check(getOnsetPositions(map.getTrackOnsets()[snare].onsets)
          == Vector<FrameCount> {19900, 30000});
    check(map.getTrackToAnalyse(5, audio).audio == nullptr);
};
} // namespace HitMapTests
