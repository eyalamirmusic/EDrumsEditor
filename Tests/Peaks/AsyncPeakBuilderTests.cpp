#include "PeakTestSignals.h"

#include <NanoTest/NanoTest.h>

using namespace nano;
using namespace EDrums;
using namespace EDrums::PeakTesting;
using namespace eacp::Threads;

namespace AsyncPeakBuilderTests
{
constexpr auto bound = eacp::Time::MS {20000};

bool haveTheSameLevels(const PeakCache& a, const PeakCache& b)
{
    if (a.getNumChannels() != b.getNumChannels()
        || a.getNumLevels() != b.getNumLevels())
        return false;

    for (auto channel = 0; channel < a.getNumChannels(); ++channel)
        for (auto level = 0; level < a.getNumLevels(); ++level)
            if (!(a.getLevel(channel, level) == b.getLevel(channel, level)))
                return false;

    return true;
}

// Long enough that a build is still running when the test acts on it.
SourceAudio makeLongSource()
{
    return makeScatteredSource(2, 48000 * 60);
}

auto tMatchesSync = test("AsyncPeakBuilder/buildsTheSameCacheAsASyncBuild") = []
{
    auto source = makeScatteredSource(2, 200000);
    auto builder = AsyncPeakBuilder();
    auto built = PeakCachePtr();
    auto builtOnMain = false;

    builder.onBuilt = [&](const PeakCachePtr& cache)
    {
        built = cache;
        builtOnMain = isMainThread();
    };

    builder.build(source);

    check(builder.isBuilding());
    check(runEventLoopUntil([&] { return built != nullptr; }, bound));
    check(builtOnMain);
    check(!builder.isBuilding());
    check(built->getSource() == source);
    check(haveTheSameLevels(*built, buildCache(source)));
};

auto tProgress = test("AsyncPeakBuilder/reportsProgressOnTheMessageThread") = []
{
    auto builder = AsyncPeakBuilder();
    auto fractions = Vector<double>();
    auto allOnMain = true;
    auto done = false;

    builder.onProgress = [&](double fraction)
    {
        fractions.add(fraction);
        allOnMain = allOnMain && isMainThread();
    };
    builder.onBuilt = [&](const PeakCachePtr&) { done = true; };

    builder.build(makeScatteredSource(2, 500000));

    check(runEventLoopUntil([&] { return done; }, bound));
    check(flushMessageThread(bound));
    check(allOnMain);
    check(fractions.size() > 2);
    check(std::is_sorted(fractions.begin(), fractions.end()));
    check(fractions.back() == 1.0);
};

auto tCancel = test("AsyncPeakBuilder/cancelledBuildNeverCallsBack") = []
{
    auto builder = AsyncPeakBuilder();
    auto calls = 0;

    builder.onProgress = [&](double) { ++calls; };
    builder.onBuilt = [&](const PeakCachePtr&) { ++calls; };

    builder.build(makeLongSource());
    builder.cancel();

    check(!builder.isBuilding());
    runEventLoopFor(eacp::Time::MS {300});
    check(calls == 0);
};

auto tReplace = test("AsyncPeakBuilder/aNewBuildReplacesTheOneInFlight") = []
{
    auto builder = AsyncPeakBuilder();
    auto second = makeScatteredSource(1, 1000);
    auto delivered = Vector<PeakCachePtr>();

    builder.onBuilt = [&](const PeakCachePtr& cache) { delivered.add(cache); };

    builder.build(makeLongSource());
    builder.build(second);

    check(runEventLoopUntil([&] { return !delivered.empty(); }, bound));
    runEventLoopFor(eacp::Time::MS {300});
    check(delivered.size() == 1);
    check(delivered.front()->getSource() == second);
};

auto tDestroyed = test("AsyncPeakBuilder/destroyingTheBuilderAbandonsItsBuild") = []
{
    auto calls = 0;

    {
        auto builder = AsyncPeakBuilder();
        builder.onProgress = [&](double) { ++calls; };
        builder.onBuilt = [&](const PeakCachePtr&) { ++calls; };
        builder.build(makeLongSource());
        runEventLoopFor(eacp::Time::MS {5});
        calls = 0;
    }

    runEventLoopFor(eacp::Time::MS {300});
    check(calls == 0);
};

auto tTracksInParallel = test("AsyncPeakBuilder/buildersForManyTracksAllFinish") = []
{
    auto builders = OwnedVector<AsyncPeakBuilder>();
    auto finished = 0;

    for (auto track = 0; track < 16; ++track)
    {
        auto& builder = builders.createNew();
        builder.onBuilt = [&](const PeakCachePtr&) { ++finished; };
        builder.build(makeScatteredSource(1, 100000 + track));
    }

    check(runEventLoopUntil([&] { return finished == 16; }, bound));
};
} // namespace AsyncPeakBuilderTests
