#include "ExportTestSignals.h"

#include <NanoTest/NanoTest.h>

using namespace nano;
using namespace EDrums;
using namespace EDrums::ExportTesting;
using namespace eacp::Threads;

namespace AsyncStemExporterTests
{
constexpr auto bound = eacp::Time::MS {20000};

// Long enough that an export is still running when the test acts on it.
StemExportRequest makeLongRequest(const FilePath& folder)
{
    auto sources = Vector<StemSource>();

    for (auto track = 0; track < 4; ++track)
        sources.add(
            makeDrum("Track " + std::to_string(track), makeSource(2, 48000 * 60)));

    return makeRequest(sources, makeEditedList(48000 * 60), folder);
}

// A stem the export finished before it was cancelled may stay, complete; no
// partial file may.
bool leftNoPartialStem(const TemporaryFolder& folder)
{
    auto length = makeEditedList(48000 * 60).getTimelineLength();

    for (auto& file: folder.listFiles())
    {
        auto format = readWavFormat(file);

        if (!file.hasExtension(".wav") || !format || format->numFrames != length)
            return false;
    }

    return true;
}

auto tFinishes = test("AsyncStemExporter/finishesOnTheMessageThread") = []
{
    auto folder = TemporaryFolder();
    auto exporter = AsyncStemExporter();
    auto results = Vector<StemResult>();
    auto fractions = Vector<double>();
    auto allOnMain = true;
    auto finished = false;

    exporter.onProgress = [&](double fraction)
    {
        fractions.add(fraction);
        allOnMain = allOnMain && isMainThread();
    };
    exporter.onFinished = [&](const Vector<StemResult>& finishedResults)
    {
        results = finishedResults;
        allOnMain = allOnMain && isMainThread();
        finished = true;
    };

    exporter.start(makeRequest({makeDrum("Kick", makeSource(1, 200000)),
                                makeDrum("Snare", makeSource(2, 200000))},
                               makeEditedList(200000),
                               folder.path()));

    check(exporter.isExporting());
    check(runEventLoopUntil([&] { return finished; }, bound));
    check(flushMessageThread(bound));
    check(allOnMain);
    check(!exporter.isExporting());
    check(results.size() == 2);
    check(results[0].succeeded() && results[1].succeeded());
    check(std::is_sorted(fractions.begin(), fractions.end()));
    check(fractions.back() == 1.0);
    check(folder.listFiles().size() == 2);
};

auto tCancel =
    test("AsyncStemExporter/cancelledExportNeverCallsBackNorLeavesFiles") = []
{
    auto folder = TemporaryFolder();
    auto exporter = AsyncStemExporter();
    auto calls = 0;

    exporter.onProgress = [&](double)
    {
        if (calls++ == 0)
            exporter.cancel();
    };
    exporter.onFinished = [&](const Vector<StemResult>&) { calls += 100; };

    exporter.start(makeLongRequest(folder.path()));

    check(runEventLoopUntil([&] { return calls > 0; }, bound));
    check(!exporter.isExporting());
    check(ThreadPool::shared().waitUntilIdleFor(bound));
    runEventLoopFor(eacp::Time::MS {100});
    check(calls == 1);
    check(leftNoPartialStem(folder));
};

auto tReplace = test("AsyncStemExporter/aNewExportReplacesTheOneInFlight") = []
{
    auto firstFolder = TemporaryFolder();
    auto secondFolder = TemporaryFolder();
    auto exporter = AsyncStemExporter();
    auto delivered = Vector<Vector<StemResult>>();

    exporter.onFinished = [&](const Vector<StemResult>& results)
    { delivered.add(results); };

    exporter.start(makeLongRequest(firstFolder.path()));
    exporter.start(makeRequest({makeDrum("Kick", makeSource(1, 1000))},
                               EditList(1000),
                               secondFolder.path()));

    check(runEventLoopUntil([&] { return !delivered.empty(); }, bound));
    check(ThreadPool::shared().waitUntilIdleFor(bound));
    runEventLoopFor(eacp::Time::MS {100});
    check(delivered.size() == 1);
    check(delivered.front()[0].file.parentDirectory() == secondFolder.path());
    check(leftNoPartialStem(firstFolder));
};
} // namespace AsyncStemExporterTests
