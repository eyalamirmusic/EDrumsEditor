#include <EDrums/Project/Project.h>
#include <TestSupport/TestAudio.h>

#include <NanoTest/NanoTest.h>

using namespace nano;
using namespace EDrums;
using namespace EDrums::Testing;

namespace ProjectTests
{
auto tStartsEmpty = test("Project/startsEmptyWithNoSampleRate") = []
{
    auto project = Project();

    check(project.isEmpty());
    check(!project.getSampleRate().has_value());
};

auto tFirstImportSetsRate = test("Project/theFirstImportSetsTheSampleRate") = []
{
    auto project = Project();
    auto kick = writeConstantWav(44100.0);

    auto result = project.importWav(kick.path(), TrackKind::Drum);

    check(result.succeeded());
    check(project.getSampleRate() == 44100.0);
    check(project.getNumTracks() == 1);
    check(project.getTracks()[0].name == kick.path().stem());
    check(project.getTracks()[0].audio != nullptr);
};

auto tAcceptsMatchingRate = test("Project/acceptsFilesAtTheProjectRate") = []
{
    auto project = Project();
    auto kick = writeConstantWav(48000.0);
    auto snare = writeConstantWav(48000.0);

    project.importWav(kick.path(), TrackKind::Drum);
    auto result = project.importWav(snare.path(), TrackKind::Drum);

    check(result.succeeded());
    check(project.getNumTracks() == 2);
};

auto tRefusesOtherRate = test("Project/refusesAFileAtAnotherRate") = []
{
    auto project = Project();
    auto kick = writeConstantWav(48000.0);
    auto snare = writeConstantWav(44100.0);

    project.importWav(kick.path(), TrackKind::Drum);
    auto result = project.importWav(snare.path(), TrackKind::Drum);

    check(!result.succeeded());
    check(eacp::Strings::contains(result.error, snare.path().fileName()));
    check(eacp::Strings::contains(result.error, "44100 Hz"));
    check(project.getNumTracks() == 1);
    check(project.getSampleRate() == 48000.0);
};

auto tGuidesMustMatch = test("Project/guideTracksMustMatchTheRateToo") = []
{
    auto project = Project();
    auto kick = writeConstantWav(48000.0);
    auto guide = writeConstantWav(96000.0);

    project.importWav(kick.path(), TrackKind::Drum);

    check(!project.importWav(guide.path(), TrackKind::Guide).succeeded());
};

auto tRefusesUnreadable =
    test("Project/refusesAnUnreadableFileWithoutSettingTheRate") = []
{
    auto project = Project();
    auto missing = eacp::TemporaryFile(".wav");

    auto result = project.importWav(missing.path(), TrackKind::Drum);

    check(!result.succeeded());
    check(project.isEmpty());
    check(!project.getSampleRate().has_value());
};

auto tReportsEveryRefusal =
    test("Project/importsSeveralFilesReportingEachRefusal") = []
{
    auto project = Project();
    auto kick = writeConstantWav(48000.0);
    auto snare = writeConstantWav(44100.0);
    auto hats = writeConstantWav(48000.0);
    auto room = writeConstantWav(22050.0);

    auto files =
        Vector<FilePath> {kick.path(), snare.path(), hats.path(), room.path()};
    auto errors = project.importWavs(files, TrackKind::Drum);

    check(errors.size() == 2);
    check(project.getNumTracks() == 2);
};

auto tOrdersDrumsBeforeGuides = test("Project/keepsDrumTracksBeforeGuideTracks") = []
{
    auto project = Project();
    auto guide = writeConstantWav(48000.0);
    auto kick = writeConstantWav(48000.0);
    auto snare = writeConstantWav(48000.0);

    project.importWav(guide.path(), TrackKind::Guide);
    project.importWav(kick.path(), TrackKind::Drum);
    project.importWav(snare.path(), TrackKind::Drum);

    auto& tracks = project.getTracks();
    check(tracks[0].file == kick.path());
    check(tracks[1].file == snare.path());
    check(tracks[2].kind == TrackKind::Guide);
};

auto tSourcesFollowTracks =
    test("Project/listsEveryTracksAudioAndTheLongestLength") = []
{
    auto project = Project();
    auto shortFile = writeConstantWav(48000.0, 1, 100);
    auto longFile = writeConstantWav(48000.0, 2, 300);

    project.importWav(shortFile.path(), TrackKind::Drum);
    project.importWav(longFile.path(), TrackKind::Guide);

    check(project.getSources().size() == 2);
    check(project.getLength() == 300);
};

auto tStoresMix = test("Project/storesEachTracksMix") = []
{
    auto project = Project();
    auto kick = writeConstantWav(48000.0);

    project.importWav(kick.path(), TrackKind::Drum);
    project.setTrackMix(0, {.gainDecibels = -6.f, .soloed = true});

    check(project.getTracks()[0].mix
          == ChannelSettings {.gainDecibels = -6.f, .soloed = true});
};

auto tTempoMap = test("Project/storesTheTempoMap") = []
{
    auto project = Project();

    check(project.getTempoMap().getTempoAt(0.0) == defaultBpm);

    project.setTempoMap(TempoMap::fixed(90.0, {6, 8}));

    check(project.getTempoMap().getTempoAt(0.0) == 90.0);
    check(project.getTempoMap().getTimeSignatureAt(0.0) == TimeSignature {6, 8});
};

auto tGuessesRole = test("Project/importGuessesTheRoleFromTheFileName") = []
{
    auto folder = eacp::TemporaryFile();
    auto wav = writeConstantWav(48000.0);
    auto snare = folder.sibling("Snare Top.wav");
    eacp::Files::copyFile(wav.path(), snare);

    auto project = Project();
    project.importWav(snare, TrackKind::Drum);
    eacp::Files::removeFile(snare);

    check(project.getTracks()[0].name == "Snare Top");
    check(project.getTracks()[0].role == DrumRole::Snare);
};

auto tQuantizeDefaults =
    test("Project/quantizeSettingsDefaultToTheProjectRateUntilChosen") = []
{
    auto project = Project();
    auto kick = writeConstantWav(48000.0);
    project.importWav(kick.path(), TrackKind::Drum);

    check(!project.getChosenQuantizeSettings().has_value());
    check(project.getQuantizeSettings().crossfadeLength
          == getDefaultQuantizeSettings(48000.0).crossfadeLength);

    auto chosen = project.getQuantizeSettings();
    chosen.strength = 0.5;
    project.setQuantizeSettings(chosen);

    check(project.getQuantizeSettings().strength == 0.5);
    check(project.getGrid()->getSampleRate() == 48000.0);
};
} // namespace ProjectTests
