#include <EDrums/Session/Session.h>
#include <TestSupport/TestAudio.h>

#include <NanoTest/NanoTest.h>

using namespace nano;
using namespace EDrums;
using namespace EDrums::Testing;

namespace SessionProjectFileTests
{
constexpr auto sampleRate = 48000.0;
constexpr auto drumLength = 3000;
constexpr auto guideLength = 4000;

// A session with a kick, a snare and a guide imported, each a WAV file of its
// own, and a project file to save it to.
struct SavedSessionFixture
{
    SavedSessionFixture()
    {
        importWav(kick, TrackKind::Drum);
        importWav(snare, TrackKind::Drum);
        importWav(guide, TrackKind::Guide);
    }

    void importWav(const eacp::TemporaryFile& file, TrackKind kind)
    {
        auto files = Vector<FilePath> {file.path()};
        session.importWavs(files, kind);
    }

    void makeChanges()
    {
        session.setTrackName(0, "Kick In");
        session.setTrackRole(1, DrumRole::Snare);
        session.setTrackOnsetSettings(1, {.sensitivity = 0.9f});
        session.setTrackMix(2, {.gainDecibels = -6.f, .muted = true});
        session.setTempoMap(TempoMap::fixed(96.0, {3, 4}), FilePath("song.mid"));
        session.setGridSettings({.division = GridDivision::Eighth, .swing = 0.5});

        auto quantize = session.getProject().getQuantizeSettings();
        quantize.strength = 0.6;
        session.setQuantizeSettings(quantize);

        session.splitAt(1000);
        auto moved = Array<int, 1> {1};
        session.moveSegments(moved, 200);
    }

    static eacp::TemporaryFile writeRamp(int numFrames)
    {
        return writeWav(makeBuffer(1, numFrames, getRampSample), sampleRate);
    }

    eacp::TemporaryFile kick = writeRamp(drumLength);
    eacp::TemporaryFile snare = writeRamp(drumLength);
    eacp::TemporaryFile guide = writeRamp(guideLength);
    eacp::TemporaryFile projectFile {".edrums"};

    Session session {AudioOutput::None};
};

bool haveSameTracks(const Project& a, const Project& b)
{
    if (a.getNumTracks() != b.getNumTracks())
        return false;

    for (auto index = 0; index < a.getNumTracks(); ++index)
    {
        auto& first = a.getTracks()[index];
        auto& second = b.getTracks()[index];

        if (first.name != second.name || first.kind != second.kind
            || first.role != second.role || !(first.mix == second.mix)
            || first.onsets.sensitivity != second.onsets.sensitivity
            || !eacp::Files::isSameFile(first.file, second.file))
            return false;
    }

    return true;
}

auto tRoundTrip = test("SessionProjectFile/saveAndLoadRestoreTheWholeProject") = []
{
    auto fixture = SavedSessionFixture();
    auto& saved = fixture.session;
    fixture.makeChanges();

    check(saved.saveProject(fixture.projectFile.path()).succeeded());

    auto loaded = Session(AudioOutput::None);
    auto result = loaded.loadProject(fixture.projectFile.path());
    auto& project = loaded.getProject();

    check(result.succeeded());
    check(result.problems.empty());
    check(haveSameTracks(project, saved.getProject()));
    check(project.getSampleRate() == sampleRate);
    check(loaded.getEditList() == saved.getEditList());
    check(loaded.getLength() == saved.getLength());
    check(project.getTempoMap().getTempoAt(0.0) == 96.0);
    check(project.getTempoMap().getTimeSignatureAt(0.0) == TimeSignature {3, 4});
    check(project.getTempoMidiFile().has_value());
    check(project.getGridSettings() == saved.getProject().getGridSettings());
    check(project.getQuantizeSettings().strength == 0.6);
    check(loaded.getProjectFile() == fixture.projectFile.path());
    check(loaded.getProjectName() == fixture.projectFile.path().stem());
};

auto tLoadResetsHistory =
    test("SessionProjectFile/loadingStartsAFreshUndoHistoryWithNoChanges") = []
{
    auto fixture = SavedSessionFixture();
    fixture.makeChanges();
    fixture.session.saveProject(fixture.projectFile.path());

    auto& session = fixture.session;
    session.splitAt(2000);
    check(session.hasUnsavedChanges());

    check(session.loadProject(fixture.projectFile.path()).succeeded());

    check(!session.canUndo());
    check(!session.hasUnsavedChanges());
    check(session.getEditList().getSegments().size() == 2);
};

auto tUnsavedChanges = test("SessionProjectFile/tracksUnsavedChanges") = []
{
    auto fixture = SavedSessionFixture();
    auto& session = fixture.session;

    check(session.hasUnsavedChanges());
    check(session.getProjectName() == "Untitled");

    session.saveProject(fixture.projectFile.path());
    check(!session.hasUnsavedChanges());

    session.splitAt(1000);
    check(session.hasUnsavedChanges());

    session.saveProject(fixture.projectFile.path());
    session.undo();
    check(session.hasUnsavedChanges());

    session.newProject();
    check(!session.hasUnsavedChanges());
    check(session.getProject().isEmpty());
    check(!session.getProjectFile().has_value());
    check(session.getLength() == 0);
};

auto tUnreadable = test("SessionProjectFile/anUnreadableFileChangesNothing") = []
{
    auto fixture = SavedSessionFixture();
    auto& session = fixture.session;
    auto missing = fixture.projectFile.sibling("missing.edrums");

    auto result = session.loadProject(missing);

    check(!result.succeeded());
    check(session.getProject().getNumTracks() == 3);
};

auto tMissingTrack =
    test("SessionProjectFile/aMissingDrumTrackResetsTheEditAndSaysSo") = []
{
    auto fixture = SavedSessionFixture();
    fixture.makeChanges();
    fixture.session.saveProject(fixture.projectFile.path());

    auto shorter = SavedSessionFixture::writeRamp(drumLength / 2);
    eacp::Files::removeFile(fixture.kick.path());
    eacp::Files::removeFile(fixture.snare.path());
    eacp::Files::copyFile(shorter.path(), fixture.snare.path());

    auto loaded = Session(AudioOutput::None);
    auto result = loaded.loadProject(fixture.projectFile.path());

    check(result.succeeded());
    check(result.problems.size() == 2);
    check(result.problems.back() == describeEditReset());
    check(loaded.getEditList() == EditList(drumLength / 2));
    check(loaded.getProject().getNumTracks() == 2);
};

auto tExportRequest =
    test("SessionProjectFile/stemExportTakesEveryTrackAndTheEdit") = []
{
    auto fixture = SavedSessionFixture();
    auto& session = fixture.session;
    fixture.makeChanges();

    auto request = session.makeStemExportRequest({.includeGuides = true});

    check(request.sources.size() == 3);
    check(request.sources[0].name == "Kick In");
    check(!request.sources[0].isGuide);
    check(request.sources[2].isGuide);
    check(request.sources[2].mix.muted);
    check(request.edit == session.getEditList());
    check(request.sampleRate == sampleRate);
    check(request.options.includeGuides);
};
} // namespace SessionProjectFileTests
