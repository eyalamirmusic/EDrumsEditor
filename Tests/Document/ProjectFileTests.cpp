#include <EDrums/Document/Document.h>

#include <eacp/Core/Utils/TemporaryFile.h>

#include <NanoTest/NanoTest.h>

using namespace nano;
using namespace EDrums;

namespace ProjectFileTests
{
ProjectDocument makeFullDocument()
{
    auto document = ProjectDocument();
    auto projectFile = FilePath("/Songs/One/One.edrums");

    document.sampleRate = 48000.0;

    document.tracks.add(toDocument(Track {.name = "Kick",
                                          .kind = TrackKind::Drum,
                                          .file = "/Songs/One/Audio/Kick.wav",
                                          .mix = {.gainDecibels = -2.f}},
                                   DrumRole::Kick,
                                   {.sensitivity = 0.7f},
                                   projectFile));

    document.tracks.add(toDocument(Track {.name = "Guide",
                                          .kind = TrackKind::Guide,
                                          .file = "/Songs/One/Audio/Guide.wav",
                                          .mix = {.muted = true}},
                                   DrumRole::Other,
                                   {},
                                   projectFile));

    auto list = EditList(96000);
    list.split(40000);
    list.moveSegment(1, 1200);
    document.edit = toDocument(list);

    document.tempo = toDocument(TempoMap::fixed(132.0, {3, 4}),
                                FileReference {.relativePath = "tempo.mid"});
    document.grid = {.division = GridDivision::Eighth, .swing = 0.25};
    document.transients =
        toDocument(TransientSettings {.maxAmbientDelaySeconds = 0.02});

    document.hits.add(toDocument(
        Hit {.triggerTrack = Hit::noTrigger, .position = 2400, .cutPoint = 2304}));

    auto quantize = getDefaultQuantizeSettings(48000.0);
    quantize.strength = 0.75;
    document.quantize = toDocument(quantize);

    return document;
}

auto tRoundTrip = test("ProjectFile/wholeDocumentSurvivesSaveAndLoad") = []
{
    auto file = eacp::TemporaryFile(".edrums");
    auto document = makeFullDocument();

    check(saveProjectFile(document, file.path()).succeeded());
    auto loaded = loadProjectFile(file.path());

    check(loaded.succeeded());
    check(loaded.document == document);
};

auto tSaveReplaces = test("ProjectFile/savingAgainReplacesTheFile") = []
{
    auto file = eacp::TemporaryFile(".edrums");
    auto first = makeFullDocument();
    auto second = ProjectDocument();

    saveProjectFile(first, file.path());
    check(saveProjectFile(second, file.path()).succeeded());

    check(loadProjectFile(file.path()).document == second);
};

auto tTextIsJSON = test("ProjectFile/writesVersionedJSON") = []
{
    auto text = toJSONText(ProjectDocument());

    auto json = Miro::Json::parse(text);

    check(json["version"].asInteger() == currentDocumentVersion);
};

auto tMissingFile = test("ProjectFile/missingFileIsReported") = []
{
    auto file = eacp::TemporaryFile(".edrums");

    auto loaded = loadProjectFile(file.path());

    check(!loaded.succeeded());
    check(eacp::Strings::contains(loaded.error, "could not be found"));
};

auto tCorrupt = test("ProjectFile/corruptJSONIsReported") = []
{
    auto loaded =
        parseProjectDocument(R"({"version": 1, "tracks": [)", "One.edrums");

    check(!loaded.succeeded());
    check(eacp::Strings::contains(loaded.error, "One.edrums"));
    check(eacp::Strings::contains(loaded.error, "not a valid project file"));
};

auto tCorruptFile = test("ProjectFile/corruptFileOnDiskIsReported") = []
{
    auto file = eacp::TemporaryFile(".edrums");
    eacp::Files::writeFile(file.path(), std::string_view("not json at all"));

    auto loaded = loadProjectFile(file.path());

    check(!loaded.succeeded());
    check(eacp::Strings::contains(loaded.error, file.path().fileName()));
};

auto tNoVersion = test("ProjectFile/jsonWithoutAVersionIsNotAProject") = []
{
    auto loaded = parseProjectDocument(R"({"tracks": []})", "One.edrums");

    check(!loaded.succeeded());
    check(eacp::Strings::contains(loaded.error, "not an EDrums project"));
};

auto tNotAnObject = test("ProjectFile/aJSONArrayIsNotAProject") = []
{ check(!parseProjectDocument("[1, 2]", "One.edrums").succeeded()); };

auto tNewer = test("ProjectFile/newerVersionIsRefusedWithAClearMessage") = []
{
    auto loaded = parseProjectDocument(R"({"version": 99})", "One.edrums");

    check(!loaded.succeeded());
    check(eacp::Strings::contains(loaded.error, "newer version"));
    check(eacp::Strings::contains(loaded.error, "99"));
};

auto tZeroVersion = test("ProjectFile/versionBelowOneIsRefused") = []
{ check(!parseProjectDocument(R"({"version": 0})", "One.edrums").succeeded()); };

auto tDefaults = test("ProjectFile/missingFieldsKeepTheirDefaults") = []
{
    auto loaded = parseProjectDocument(R"({"version": 1})", "One.edrums");

    check(loaded.succeeded());
    check(loaded.document == ProjectDocument());
};
} // namespace ProjectFileTests
