#include <EDrums/Session/Session.h>
#include <TestSupport/GrooveTestKit.h>
#include <TestSupport/TestAudio.h>

#include <NanoTest/NanoTest.h>

#include <cstdlib>

using namespace nano;
using namespace EDrums;
using namespace EDrums::GrooveTesting;

namespace SessionHitsTests
{
constexpr auto beat = 24000;
constexpr auto numHits = 8;
constexpr auto bound = eacp::Time::MS {60000};

// A hit on every beat at 120 bpm, kick and snare in turn, each a little early
// or late.
TestKit makeLooseKit()
{
    auto kicks = Vector<int>();
    auto snares = Vector<int>();

    for (auto hit = 0; hit < numHits; ++hit)
    {
        auto position = (hit + 1) * beat + (hit % 2 == 0 ? -250 : 300);
        (hit % 2 == 0 ? kicks : snares).add(position);
    }

    return makeKit(kicks, snares, (numHits + 2) * beat);
}

// A session with the loose kit's kick, snare and overhead imported from WAV
// files, a fixed 120 bpm and a grid on the beat.
struct KitSession
{
    KitSession()
    {
        auto paths = Vector<FilePath>();

        for (auto& audio: kit.audio)
        {
            files.add(writeWav(audio->getAudio(), drumSampleRate));
            paths.add(files.back().path());
        }

        session.importWavs(paths, TrackKind::Drum);

        for (auto track = 0; track < kit.tracks.size(); ++track)
            session.setTrackRole(track, kit.tracks[track].role);

        session.setTempoMap(TempoMap::fixed(120.0));
        session.setGridSettings({.division = GridDivision::Beat});
    }

    bool detect()
    {
        session.detectHits();
        return waitForDetection(session);
    }

    static bool waitForDetection(Session& session)
    {
        return eacp::Threads::runEventLoopUntil(
            [&] { return !session.isDetectingHits(); }, bound);
    }

    TestKit kit = makeLooseKit();
    Vector<eacp::TemporaryFile> files;
    Session session {AudioOutput::None};
};

// Where the quantized edit plays the hit: the segment quantize cut at the hit
// starts its pre-roll before the onset.
std::optional<FrameCount> findHitOnset(const EditList& edit, const Hit& hit)
{
    for (auto& segment: edit.getSegments())
        if (segment.source.start == hit.cutPoint)
            return segment.timelineStart + hit.position - hit.cutPoint;

    return {};
}

Vector<FrameCount> getPositions(const Vector<Hit>& hits)
{
    return hits.transform([](const Hit& hit) { return hit.position; });
}

auto tDetects = test("SessionHits/detectsHitsInTheBackgroundAsOneUndoStep") = []
{
    auto fixture = KitSession();
    auto& session = fixture.session;
    auto detected = 0;
    session.onHitsDetected = [&] { ++detected; };

    check(fixture.detect());
    check(detected == 1);
    check(session.getHits().size() == numHits);
    check(session.getUndoDescription() == "Detect hits");

    check(session.undo());
    check(session.getHits().empty());

    check(session.redo());
    check(session.getHits().size() == numHits);
};

auto tHitEdits = test("SessionHits/everyHitEditIsAnUndoStep") = []
{
    auto fixture = KitSession();
    auto& session = fixture.session;
    fixture.detect();

    auto detected = getPositions(session.getHits());

    check(session.removeHit(0));
    check(session.getHits().size() == numHits - 1);

    check(session.nudgeHit(0, 48));
    check(session.getHits()[0].position == detected[1] + 48);

    check(session.addHit(100));
    check(session.getHits().size() == numHits);
    check(session.getHits()[0].position == 100);

    check(!session.removeHit(numHits));

    for (auto step = 0; step < 3; ++step)
        check(session.undo());

    check(getPositions(session.getHits()) == detected);
};

auto tRedetects = test("SessionHits/newOnsetSettingsFindThatTracksOnsetsAgain") = []
{
    auto fixture = KitSession();
    auto& session = fixture.session;
    fixture.detect();

    auto settings = session.getProject().getTracks()[0].onsets;
    settings.sensitivity = 0.9f;
    session.setTrackOnsetSettings(0, settings);

    check(session.isDetectingHits());
    check(KitSession::waitForDetection(session));
    check(session.getHitMap().getTracks()[0].onsets.sensitivity == 0.9f);
    check(session.getHits().size() >= numHits);
};

auto tQuantize = test("SessionHits/quantizePutsTheHitsOnTheGridAsOneUndoStep") = []
{
    auto fixture = KitSession();
    auto& session = fixture.session;
    fixture.detect();

    auto unquantized = session.getEditList();
    auto preview = session.previewQuantize();

    check(preview.size() == numHits);
    check(std::llabs(preview[0].offset) >= 200);

    check(session.quantize());
    check(session.getUndoDescription() == "Quantize");
    check(session.isQuantized());
    check(session.getEditToQuantize() == unquantized);
    check(session.previewQuantize() == preview);

    auto fullStrength = session.getEditList();
    auto settings = session.getProject().getQuantizeSettings();
    settings.strength = 0.5;
    session.setQuantizeSettings(settings);

    check(session.quantize());
    check(session.getEditToQuantize() == unquantized);
    check(session.undo());
    check(session.getEditList() == fullStrength);

    for (auto& hit: session.getHits())
    {
        auto onset = findHitOnset(session.getEditList(), hit);
        check(onset.has_value());
        check(std::llabs(*onset - (*onset + beat / 2) / beat * beat) <= 1);
    }

    check(session.undo());
    check(session.getEditList() == unquantized);
    check(session.getQuantizeWarnings().empty());
};

auto tSaveLoad = test("SessionHits/saveAndLoadKeepHitEditsAndQuantizeSettings") = []
{
    auto fixture = KitSession();
    auto& saved = fixture.session;
    fixture.detect();

    saved.removeHit(2);
    saved.nudgeHit(0, 96);
    saved.addHit(1000);

    auto quantize = saved.getProject().getQuantizeSettings();
    quantize.strength = 0.5;
    saved.setQuantizeSettings(quantize);
    saved.quantize();

    auto projectFile = eacp::TemporaryFile(".edrums");
    check(saved.saveProject(projectFile.path()).succeeded());

    auto loaded = Session(AudioOutput::None);
    check(loaded.loadProject(projectFile.path()).succeeded());
    check(loaded.isDetectingHits());
    check(KitSession::waitForDetection(loaded));

    check(getPositions(loaded.getHits()) == getPositions(saved.getHits()));
    check(loaded.getEditList() == saved.getEditList());
    check(loaded.isQuantized());
    check(loaded.getEditToQuantize() == saved.getEditToQuantize());
    check(loaded.getProject().getQuantizeSettings().strength == 0.5);
    check(!loaded.canUndo());
    check(!loaded.hasUnsavedChanges());
};
} // namespace SessionHitsTests
