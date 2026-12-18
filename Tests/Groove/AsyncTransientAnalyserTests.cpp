#include <TestSupport/GrooveTestKit.h>

#include <NanoTest/NanoTest.h>

#include <algorithm>
#include <optional>

using namespace nano;
using namespace EDrums;
using namespace EDrums::GrooveTesting;
using namespace eacp::Threads;

namespace AsyncTransientAnalyserTests
{
constexpr auto bound = eacp::Time::MS {60000};

// A kit hit on every beat at 120 bpm, kick and snare in turn.
TestKit makeBeatKit(double seconds)
{
    auto kicks = Vector<int>();
    auto snares = Vector<int>();
    auto beat = toFrames(0.5);

    for (auto position = beat; position + beat < toFrames(seconds); position += beat)
        (kicks.size() == snares.size() ? kicks : snares).add(position);

    return makeKit(kicks, snares, toFrames(seconds));
}

Vector<TrackToAnalyse> getTracksToAnalyse(const TestKit& kit)
{
    return HitMap(drumSampleRate, kit.tracks).getTracksToAnalyse(kit.audio);
}

Vector<FrameCount> getPositions(const Vector<Hit>& hits)
{
    return EA::Vectors::transform(hits, [](const Hit& hit) { return hit.position; });
}

auto tMatchesSync = test("AsyncTransientAnalyser/analysesLikeTheBlockingCall") = []
{
    auto tracks = getTracksToAnalyse(makeBeatKit(4.0));
    auto analyser = AsyncTransientAnalyser();
    auto analysed = std::optional<TransientAnalysis>();
    auto analysedOnMain = false;

    analyser.onAnalysed = [&](const TransientAnalysis& analysis)
    {
        analysed = analysis;
        analysedOnMain = isMainThread();
    };

    analyser.analyse(tracks);

    check(analyser.isAnalysing());
    check(runEventLoopUntil([&] { return analysed.has_value(); }, bound));
    check(analysedOnMain);
    check(!analyser.isAnalysing());

    auto expected = analyseTransients(tracks);
    check(analysed->hits.size() == 6);
    check(getPositions(analysed->hits) == getPositions(expected.hits));
    check(analysed->tracks[2].delay == overheadDelay);
};

auto tProgress =
    test("AsyncTransientAnalyser/reportsProgressOnTheMessageThread") = []
{
    auto analyser = AsyncTransientAnalyser();
    auto fractions = Vector<double>();
    auto allOnMain = true;
    auto done = false;

    analyser.onProgress = [&](double fraction)
    {
        fractions.add(fraction);
        allOnMain = allOnMain && isMainThread();
    };
    analyser.onAnalysed = [&](const TransientAnalysis&) { done = true; };

    analyser.analyse(getTracksToAnalyse(makeBeatKit(2.0)));

    check(runEventLoopUntil([&] { return done; }, bound));
    check(flushMessageThread(bound));
    check(allOnMain);
    check(!fractions.empty());
    check(std::ranges::is_sorted(fractions));
    check(fractions.back() == 1.0);
};

auto tCancel = test("AsyncTransientAnalyser/cancelledAnalysisNeverCallsBack") = []
{
    auto analyser = AsyncTransientAnalyser();
    auto calls = 0;

    analyser.onProgress = [&](double) { ++calls; };
    analyser.onAnalysed = [&](const TransientAnalysis&) { ++calls; };
    analyser.onTrackRedetected = [&](int, const Vector<Onset>&) { ++calls; };

    auto kit = makeBeatKit(20.0);
    analyser.redetectTrack(0, {.audio = kit.audio[0]});
    analyser.analyse(getTracksToAnalyse(kit));
    analyser.cancel();
    analyser.redetectTrack(1, {.audio = kit.audio[1]});
    analyser.cancel();

    check(!analyser.isBusy());
    runEventLoopFor(eacp::Time::MS {300});
    check(calls == 0);
};

auto tReplace =
    test("AsyncTransientAnalyser/aNewAnalysisReplacesTheOneInFlight") = []
{
    auto analyser = AsyncTransientAnalyser();
    auto delivered = Vector<int>();

    analyser.onAnalysed = [&](const TransientAnalysis& analysis)
    { delivered.add(analysis.hits.size()); };

    analyser.analyse(getTracksToAnalyse(makeBeatKit(20.0)));
    analyser.analyse(getTracksToAnalyse(makeBeatKit(2.0)));

    check(runEventLoopUntil([&] { return !delivered.empty(); }, bound));
    runEventLoopFor(eacp::Time::MS {300});
    check(delivered == Vector<int> {2});
};

auto tRedetect = test("AsyncTransientAnalyser/redetectsOneTrackWithNewSettings") = []
{
    auto kit = makeBeatKit(4.0);
    auto analyser = AsyncTransientAnalyser();
    auto quiet = OnsetSettings {.sensitivity = 0.f};
    auto redetected = Vector<int>();
    auto onsets = Vector<Onset>();

    analyser.onTrackRedetected = [&](int track, const Vector<Onset>& found)
    {
        redetected.add(track);
        onsets = found;
    };

    analyser.redetectTrack(
        1, {.audio = kit.audio[1], .role = DrumRole::Snare, .onsets = quiet});

    check(analyser.isBusy());
    check(!analyser.isAnalysing());
    check(runEventLoopUntil([&] { return !redetected.empty(); }, bound));
    check(!analyser.isBusy());
    check(redetected == Vector<int> {1});
    check(onsets.size() == detectOnsets(*kit.audio[1], quiet).size());
    check(onsets.size() == 3);
};

auto tRedetectReplaces = test(
    "AsyncTransientAnalyser/aRedetectionReplacesOnlyItsOwnTracksEarlierOne") = []
{
    auto longKit = makeBeatKit(20.0);
    auto shortKit = makeBeatKit(2.0);
    auto analyser = AsyncTransientAnalyser();
    auto found = Vector<std::pair<int, int>>();

    analyser.onTrackRedetected = [&](int track, const Vector<Onset>& onsets)
    { found.add({track, onsets.size()}); };

    analyser.redetectTrack(0, {.audio = longKit.audio[0]});
    analyser.redetectTrack(1, {.audio = shortKit.audio[1]});
    analyser.redetectTrack(0, {.audio = shortKit.audio[0]});

    check(runEventLoopUntil([&] { return found.size() == 2; }, bound));
    runEventLoopFor(eacp::Time::MS {300});
    std::ranges::sort(found);
    check(found == Vector<std::pair<int, int>> {{0, 1}, {1, 1}});
};

auto tRedetectDuringAnalysis =
    test("AsyncTransientAnalyser/aRedetectionDuringAnAnalysisRestartsIt") = []
{
    auto kit = makeBeatKit(8.0);
    auto tracks = getTracksToAnalyse(kit);
    auto analyser = AsyncTransientAnalyser();
    auto analysed = Vector<TransientAnalysis>();
    auto redetections = 0;

    analyser.onAnalysed = [&](const TransientAnalysis& analysis)
    { analysed.add(analysis); };
    analyser.onTrackRedetected = [&](int, const Vector<Onset>&) { ++redetections; };

    analyser.analyse(tracks);
    analyser.redetectTrack(1, {.role = DrumRole::Snare});

    check(runEventLoopUntil([&] { return !analysed.empty(); }, bound));
    runEventLoopFor(eacp::Time::MS {300});
    check(analysed.size() == 1);
    check(redetections == 0);
    check(!analysed[0].tracks[0].onsets.empty());
    check(analysed[0].tracks[1].onsets.empty());
};

auto tDestroyed =
    test("AsyncTransientAnalyser/destroyingTheAnalyserAbandonsItsAnalysis") = []
{
    auto calls = 0;

    {
        auto analyser = AsyncTransientAnalyser();
        analyser.onProgress = [&](double) { ++calls; };
        analyser.onAnalysed = [&](const TransientAnalysis&) { ++calls; };
        analyser.analyse(getTracksToAnalyse(makeBeatKit(20.0)));
        runEventLoopFor(eacp::Time::MS {5});
        calls = 0;
    }

    runEventLoopFor(eacp::Time::MS {300});
    check(calls == 0);
};
} // namespace AsyncTransientAnalyserTests
