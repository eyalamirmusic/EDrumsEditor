#include "ExportTestSignals.h"

#include <NanoTest/NanoTest.h>

#include <atomic>
#include <cmath>

using namespace nano;
using namespace EDrums;
using namespace EDrums::ExportTesting;

namespace StemExportTests
{
constexpr auto sourceLength = 20000;

bool allChannelsMatch(const SourceAudio& written, const SourceAudio& expected)
{
    if (written == nullptr
        || written->getNumChannels() != expected->getNumChannels())
        return false;

    for (auto channel = 0; channel < expected->getNumChannels(); ++channel)
        if (getFrames(written, channel) != getFrames(expected, channel))
            return false;

    return true;
}

float getLargestDifference(const Vector<float>& a, const Vector<float>& b)
{
    auto largest = 0.f;

    for (auto frame = 0; frame < a.size(); ++frame)
        largest = std::max(largest, std::abs(a[frame] - b[frame]));

    return largest;
}

bool allHaveStatus(const Vector<StemResult>& results, StemStatus status)
{
    for (auto& result: results)
        if (result.status != status)
            return false;

    return !results.empty();
}

auto tUntouched = test("StemExport/untouchedEditExportsTheSourceBitForBit") = []
{
    auto folder = TemporaryFolder();
    auto source = makeSource(2, sourceLength);
    auto results = exportStems(makeRequest(
        {makeDrum("Kick", source)}, EditList(sourceLength), folder.path()));

    check(results.size() == 1);
    check(results[0].succeeded());
    check(results[0].error.empty());
    check(results[0].file == folder.path() / "Kick (edited).wav");

    auto written = loadWav(results[0].file);
    check(written->getSampleRate() == sampleRate);
    check(allChannelsMatch(written, source));
};

auto tEdited = test("StemExport/editedListExportsWhatTheEditRenders") = []
{
    auto folder = TemporaryFolder();
    auto source = makeSource(2, sourceLength);
    auto edit = makeEditedList(sourceLength);
    auto results =
        exportStems(makeRequest({makeDrum("Snare", source)}, edit, folder.path()));

    check(results[0].succeeded());

    auto written = loadWav(results[0].file);
    check(written->getNumFrames() == edit.getTimelineLength());
    check(getFrames(written, 0) == renderEdit(edit, source, 0));
    check(getFrames(written, 1) == renderEdit(edit, source, 1));
};

auto tInt24 = test("StemExport/int24StaysWithinItsQuantisationStep") = []
{
    auto folder = TemporaryFolder();
    auto source = makeSource(1, sourceLength);
    auto edit = makeEditedList(sourceLength);
    auto results = exportStems(makeRequest(
        {makeDrum("Tom", source)}, edit, folder.path(), StemBitDepth::Int24));

    check(results[0].succeeded());

    auto format = readWavFormat(results[0].file);
    auto written = loadWav(results[0].file);
    auto step = 1.f / (float) (1 << 23);

    check(format->numFrames == edit.getTimelineLength());
    check(getLargestDifference(getFrames(written, 0), renderEdit(edit, source, 0))
          <= step);
};

auto tChannels = test("StemExport/keepsEachSourcesChannelCount") = []
{
    auto folder = TemporaryFolder();
    auto edit = makeEditedList(sourceLength);
    auto sources =
        Vector<StemSource> {makeDrum("Mono", makeSource(1, sourceLength)),
                            makeDrum("Stereo", makeSource(2, sourceLength)),
                            makeDrum("Six", makeSource(6, sourceLength))};
    auto results = exportStems(makeRequest(sources, edit, folder.path()));

    check(results.size() == 3);

    for (auto index = 0; index < 3; ++index)
    {
        auto written = loadWav(results[index].file);
        auto& source = sources[index].audio;

        check(results[index].succeeded());
        check(written->getNumChannels() == source->getNumChannels());

        for (auto channel = 0; channel < source->getNumChannels(); ++channel)
            check(getFrames(written, channel) == renderEdit(edit, source, channel));
    }
};

auto tNaming = test("StemExport/namesEachStemAfterItsTrack") = []
{
    auto options = StemExportOptions {.folder = "/Stems"};

    check(getStemFile(options, "Kick In")
          == FilePath("/Stems/Kick In (edited).wav"));
    check(getStemFile(options, "Snare: Top")
          == FilePath("/Stems/Snare Top (edited).wav"));

    options.nameSuffix = "-v2";
    check(getStemFile(options, "OH") == FilePath("/Stems/OH-v2.wav"));
};

auto tOriginal = test("StemExport/neverWritesOverAnOriginalFile") = []
{
    auto original =
        Testing::writeWav(Testing::makeConstantBuffer(1, 1000, 0.25f), sampleRate);
    auto source = loadWav(original.path());
    auto request = makeRequest({makeDrum(original.path().stem(), source)},
                               EditList(1000),
                               original.path().parentDirectory());

    request.sources[0].originalFile = original.path();
    request.options.nameSuffix = "";
    request.options.overwriteExisting = true;

    auto results = exportStems(request);

    check(results[0].status == StemStatus::Failed);
    check(results[0].file == original.path());
    check(!results[0].error.empty());
    check(allChannelsMatch(loadWav(original.path()), source));
};

auto tExisting = test("StemExport/overwritesAnExistingStemOnlyWhenAllowed") = []
{
    auto folder = TemporaryFolder();
    auto source = makeSource(1, sourceLength);
    auto request =
        makeRequest({makeDrum("Kick", source)}, EditList(1000), folder.path());

    check(exportStems(request)[0].succeeded());

    request.edit = EditList(sourceLength);
    auto refused = exportStems(request);

    check(refused[0].status == StemStatus::Failed);
    check(refused[0].error == "Kick (edited).wav already exists.");
    check(loadWav(refused[0].file)->getNumFrames() == 1000);

    request.options.overwriteExisting = true;
    auto overwritten = exportStems(request);

    check(overwritten[0].succeeded());
    check(allChannelsMatch(loadWav(overwritten[0].file), source));
};

auto tSameTarget = test("StemExport/refusesTwoTracksExportingToOneFile") = []
{
    auto folder = TemporaryFolder();
    auto source = makeSource(1, 1000);
    auto results =
        exportStems(makeRequest({makeDrum("Kick", source), makeDrum("Kick", source)},
                                EditList(1000),
                                folder.path()));

    check(results[0].succeeded());
    check(results[1].status == StemStatus::Failed);
    check(folder.listFiles().size() == 1);
};

auto tRefusedSources = test("StemExport/refusesSourcesItCannotExport") = []
{
    auto folder = TemporaryFolder();
    auto otherRate =
        MS::MSampler::makeSample(Testing::makeConstantBuffer(1, 100, 0.f), 44100.0);
    auto results = exportStems(
        makeRequest({makeDrum("Silent", nullptr), makeDrum("Other", otherRate)},
                    EditList(100),
                    folder.path()));

    check(allHaveStatus(results, StemStatus::Failed));
    check(results[1].error == "Other is at 44100 Hz, not the project's 48000 Hz.");
    check(folder.listFiles().empty());
};

auto tNoFolder = test("StemExport/refusesEveryStemWithoutAFolder") = []
{
    auto results = exportStems(
        makeRequest({makeDrum("Kick", makeSource(1, 100))}, EditList(100), {}));

    check(allHaveStatus(results, StemStatus::Failed));
};

auto tCreatesFolder = test("StemExport/createsTheFolderWhenMissing") = []
{
    auto folder = TemporaryFolder();
    auto stems = folder.path() / "Exports" / "Edited";
    auto results = exportStems(
        makeRequest({makeDrum("Kick", makeSource(1, 100))}, EditList(100), stems));

    check(results[0].succeeded());
    check(eacp::Files::isFile(stems / "Kick (edited).wav"));
};

auto tGuides = test("StemExport/exportsGuidesUntouchedOnlyWhenAsked") = []
{
    auto folder = TemporaryFolder();
    auto guide = makeSource(2, 3000);
    auto sources =
        Vector<StemSource> {makeDrum("Kick", makeSource(1, sourceLength)),
                            {.name = "Click", .audio = guide, .isGuide = true}};
    auto request = makeRequest(sources, makeEditedList(sourceLength), folder.path());

    auto withoutGuides = exportStems(request);
    check(withoutGuides.size() == 1);
    check(withoutGuides[0].name == "Kick");

    request.options.includeGuides = true;
    request.options.overwriteExisting = true;
    auto withGuides = exportStems(request);

    check(withGuides.size() == 2);
    check(withGuides[1].succeeded());
    check(allChannelsMatch(loadWav(withGuides[1].file), guide));
};

auto tMix = test("StemExport/appliesTheMixOnlyWhenAsked") = []
{
    auto folder = TemporaryFolder();
    auto source = MS::MSampler::makeSample(Testing::makeConstantBuffer(1, 100, 0.5f),
                                           sampleRate);
    auto sources =
        Vector<StemSource> {makeDrum("Loud", source), makeDrum("Muted", source)};
    sources[0].mix.gainDecibels = -6.f;
    sources[1].mix.muted = true;

    auto request = makeRequest(sources, EditList(100), folder.path());
    auto raw = exportStems(request);

    check(getFrames(loadWav(raw[0].file), 0)[50] == 0.5f);
    check(getFrames(loadWav(raw[1].file), 0)[50] == 0.5f);

    request.options.applyMix = true;
    request.options.overwriteExisting = true;
    auto mixed = exportStems(request);
    auto expected = 0.5f * getAudibleGain(sources[0].mix, false);

    check(getFrames(loadWav(mixed[0].file), 0)[50] == expected);
    check(getFrames(loadWav(mixed[1].file), 0)[50] == 0.f);
};

auto tProgress = test("StemExport/reportsProgressInOrderUpToOne") = []
{
    auto folder = TemporaryFolder();
    auto fractions = Vector<double>();
    auto monitor = StemExportMonitor {.onProgress = [&](double fraction)
                                      { fractions.add(fraction); }};
    auto request = makeRequest({makeDrum("Kick", makeSource(1, sourceLength)),
                                makeDrum("Snare", makeSource(2, sourceLength))},
                               makeEditedList(sourceLength),
                               folder.path());

    exportStems(request, monitor);

    check(fractions.size() > 4);
    check(std::is_sorted(fractions.begin(), fractions.end()));
    check(fractions.back() == 1.0);
};

auto tCancel = test("StemExport/cancellingLeavesNoFileBehind") = []
{
    auto folder = TemporaryFolder();
    auto stop = std::atomic<bool> {false};
    auto monitor = StemExportMonitor {.onProgress = [&](double) { stop = true; },
                                      .shouldStop = [&] { return stop.load(); }};
    auto sources = Vector<StemSource>();

    for (auto track = 0; track < 8; ++track)
        sources.add(
            makeDrum("Track " + std::to_string(track), makeSource(2, 200000)));

    auto results = exportStems(
        makeRequest(sources, makeEditedList(200000), folder.path()), monitor);

    check(results.size() == 8);
    check(allHaveStatus(results, StemStatus::Cancelled));
    check(results[0].error == "The export was cancelled.");
    check(folder.listFiles().empty());
};
} // namespace StemExportTests
