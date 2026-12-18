#include <EDrums/Document/Document.h>
#include <TestSupport/TestAudio.h>

#include <NanoTest/NanoTest.h>

using namespace nano;
using namespace EDrums;
using namespace EDrums::Testing;

namespace TrackLoadingTests
{
// A project folder, "Song", in a temporary directory, its WAV files in Audio.
struct ProjectFolder
{
    FilePath getFolder() const { return root.path() / "Song"; }
    FilePath getProjectFile() const { return getFolder() / "Song.edrums"; }
    FilePath getAudioFile(std::string_view name) const
    {
        return getFolder() / "Audio" / name;
    }

    FilePath addWav(std::string_view name, double sampleRate) const
    {
        auto wav = writeConstantWav(sampleRate);
        auto file = getAudioFile(name);

        eacp::Files::createDirectories(file.parentDirectory());
        eacp::Files::copyFile(wav.path(), file);

        return file;
    }

    eacp::TemporaryFile root;
};

TrackDocument makeTrack(const ProjectFolder& folder,
                        std::string_view name,
                        TrackKind kind,
                        ChannelSettings mix = {})
{
    auto track = Track {.name = std::string(name),
                        .kind = kind,
                        .file = folder.getAudioFile(name),
                        .mix = mix};

    return toDocument(track, folder.getProjectFile());
}

auto tLoadsTracks = test("TrackLoading/loadsEveryTrackWithItsMix") = []
{
    auto folder = ProjectFolder();
    folder.addWav("kick.wav", 48000.0);
    folder.addWav("guide.wav", 48000.0);

    auto document = ProjectDocument();
    document.sampleRate = 48000.0;
    document.tracks.add(makeTrack(folder, "kick.wav", TrackKind::Drum, {-4.f}));
    document.tracks.add(
        makeTrack(folder, "guide.wav", TrackKind::Guide, {.muted = true}));

    auto loaded = loadTracks(document, folder.getProjectFile());

    check(loaded.problems.empty());
    check(loaded.project.getNumTracks() == 2);
    check(loaded.project.getSampleRate() == 48000.0);
    check(loaded.trackIndices == Vector<int> {0, 1});
    check(loaded.project.getTracks()[0].mix.gainDecibels == -4.f);
    check(loaded.project.getTracks()[1].mix.muted);
    check(loaded.project.getTracks()[1].kind == TrackKind::Guide);
};

auto tTrackSettings =
    test("TrackLoading/restoresEachTracksNameRoleAndOnsetSettings") = []
{
    auto folder = ProjectFolder();
    folder.addWav("kick.wav", 48000.0);

    auto track = makeTrack(folder, "kick.wav", TrackKind::Drum);
    track.name = "Bass Drum";
    track.role = DrumRole::Kick;
    track.onsets.sensitivity = 0.8f;

    auto document = ProjectDocument();
    document.tracks.add(track);

    auto loaded = loadTracks(document, folder.getProjectFile());
    auto& restored = loaded.project.getTracks()[0];

    check(restored.name == "Bass Drum");
    check(restored.role == DrumRole::Kick);
    check(restored.onsets.sensitivity == 0.8f);
};

auto tMovedFolder =
    test("TrackLoading/findsTheWavsWhenTheProjectFolderMovesWithThem") = []
{
    auto folder = ProjectFolder();
    folder.addWav("kick.wav", 44100.0);

    auto document = ProjectDocument();
    document.tracks.add(makeTrack(folder, "kick.wav", TrackKind::Drum));
    check(saveProjectFile(document, folder.getProjectFile()).succeeded());

    auto movedFolder = folder.root.path() / "Moved";
    check(eacp::Files::moveFile(folder.getFolder(), movedFolder));
    auto movedProjectFile = movedFolder / "Song.edrums";

    auto reopened = loadProjectFile(movedProjectFile);
    auto loaded = loadTracks(reopened.document, movedProjectFile);

    check(loaded.problems.empty());
    check(loaded.project.getNumTracks() == 1);
    check(eacp::Files::isSameFile(loaded.project.getTracks()[0].file,
                                  movedFolder / "Audio" / "kick.wav"));
};

auto tMissing = test("TrackLoading/reportsAMissingFileAndLoadsTheRest") = []
{
    auto folder = ProjectFolder();
    folder.addWav("snare.wav", 48000.0);

    auto document = ProjectDocument();
    document.tracks.add(makeTrack(folder, "kick.wav", TrackKind::Drum));
    document.tracks.add(makeTrack(folder, "snare.wav", TrackKind::Drum));

    auto loaded = loadTracks(document, folder.getProjectFile());

    check(loaded.problems.size() == 1);
    check(eacp::Strings::contains(loaded.problems[0], "kick.wav"));
    check(eacp::Strings::contains(loaded.problems[0], "could not be found"));
    check(loaded.trackIndices == Vector<int> {trackNotLoaded, 0});
    check(loaded.project.getNumTracks() == 1);
};

auto tRateMismatch =
    test("TrackLoading/reportsAFileNoLongerAtTheProjectSampleRate") = []
{
    auto folder = ProjectFolder();
    folder.addWav("kick.wav", 44100.0);

    auto document = ProjectDocument();
    document.sampleRate = 48000.0;
    document.tracks.add(makeTrack(folder, "kick.wav", TrackKind::Drum));

    auto loaded = loadTracks(document, folder.getProjectFile());

    check(loaded.problems.size() == 1);
    check(loaded.problems[0]
          == describeSampleRateMismatch("kick.wav", 44100.0, 48000.0));
    check(loaded.project.isEmpty());
};

auto tMixedRates = test("TrackLoading/filesThatDisagreeOnTheRateAreReported") = []
{
    auto folder = ProjectFolder();
    folder.addWav("kick.wav", 48000.0);
    folder.addWav("snare.wav", 96000.0);

    auto document = ProjectDocument();
    document.tracks.add(makeTrack(folder, "kick.wav", TrackKind::Drum));
    document.tracks.add(makeTrack(folder, "snare.wav", TrackKind::Drum));

    auto loaded = loadTracks(document, folder.getProjectFile());

    check(loaded.problems.size() == 1);
    check(eacp::Strings::contains(loaded.problems[0], "snare.wav"));
    check(loaded.project.getSampleRate() == 48000.0);
};

auto tGuideOrder = test("TrackLoading/indicesFollowTheProjectsTrackOrder") = []
{
    auto folder = ProjectFolder();
    folder.addWav("guide.wav", 48000.0);
    folder.addWav("kick.wav", 48000.0);

    auto document = ProjectDocument();
    document.tracks.add(makeTrack(folder, "guide.wav", TrackKind::Guide));
    document.tracks.add(makeTrack(folder, "kick.wav", TrackKind::Drum));

    auto loaded = loadTracks(document, folder.getProjectFile());

    check(loaded.trackIndices == Vector<int> {1, 0});
    check(loaded.project.getTracks()[0].kind == TrackKind::Drum);
};

auto tRemapHits = test("TrackLoading/hitsFollowTheirTracksAndLoseMissingOnes") = []
{
    auto onsetOn = [](int track)
    { return HitOnset {.track = track, .onset = {.position = 100}}; };

    auto hits = Vector<Hit> {
        {.onsets = {onsetOn(0), onsetOn(1), onsetOn(2)}, .triggerTrack = 2},
        {.onsets = {onsetOn(0)}, .triggerTrack = 0, .position = 300},
    };

    auto trackIndices = Vector<int> {trackNotLoaded, 0, 1};

    auto remapped = remapHitTracks(hits, trackIndices);

    check(remapped[0].onsets.size() == 2);
    check(remapped[0].onsets[0].track == 0);
    check(remapped[0].onsets[1].track == 1);
    check(remapped[0].triggerTrack == 1);
    check(remapped[1].onsets.empty());
    check(remapped[1].triggerTrack == Hit::noTrigger);
    check(remapped[1].position == 300);
};
} // namespace TrackLoadingTests
