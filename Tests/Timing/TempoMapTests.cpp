#include <EDrums/Timing/Timing.h>

#include <eacp/Core/Maths/Constants.h>

#include <NanoTest/NanoTest.h>

using namespace nano;
using namespace EDrums;

namespace TempoMapTests
{
using eacp::Maths::nearlyEqual;

constexpr auto sampleRate = 48000.0;
constexpr auto tolerance = 1e-9;

TempoMap makeTempoChangeAtBar2()
{
    return {
        {{.quarterNotes = 0.0, .bpm = 120.0}, {.quarterNotes = 8.0, .bpm = 60.0}},
        {}};
}

auto tDefault = test("TempoMap/defaultsTo120BpmIn4_4") = []
{
    auto map = TempoMap();

    check(map.getTempoAt(0.0) == 120.0);
    check(map.getTimeSignatureAt(0.0) == TimeSignature {4, 4});
};

auto tFixedFrames = test("TempoMap/fixedTempoConvertsQuarterNotesToFrames") = []
{
    auto map = TempoMap::fixed(120.0);

    check(map.quarterNotesToFrames(1.0, sampleRate) == 24000);
    check(map.quarterNotesToFrames(1000.0, sampleRate) == 24'000'000);
    check(map.framesToQuarterNotes(36000, sampleRate) == 1.5);
    check(map.quarterNotesToSeconds(3.0) == 1.5);
    check(map.secondsToQuarterNotes(1.5) == 3.0);
};

auto tFixedRoundTrip = test("TempoMap/fixedTempoFramesRoundTrip") = []
{
    auto map = TempoMap::fixed(137.0, {7, 8});

    for (auto frames = FrameCount {0}; frames < 10'000'000; frames += 12'345)
        check(map.quarterNotesToFrames(map.framesToQuarterNotes(frames, sampleRate),
                                       sampleRate)
              == frames);
};

auto tTempoChange = test("TempoMap/tempoChangeMidSong") = []
{
    auto map = makeTempoChangeAtBar2();

    check(map.quarterNotesToSeconds(8.0) == 4.0);
    check(map.quarterNotesToSeconds(10.0) == 6.0);
    check(map.secondsToQuarterNotes(6.0) == 10.0);
    check(map.secondsToQuarterNotes(3.0) == 6.0);
    check(map.quarterNotesToFrames(10.0, sampleRate) == 288000);
    check(map.getTempoAt(7.9) == 120.0);
    check(map.getTempoAt(8.0) == 60.0);
};

auto tTempoChangeRoundTrip = test("TempoMap/tempoChangeFramesRoundTrip") = []
{
    auto map = TempoMap({{.quarterNotes = 0.0, .bpm = 97.0},
                         {.quarterNotes = 5.5, .bpm = 143.0},
                         {.quarterNotes = 17.25, .bpm = 71.0}},
                        {});

    for (auto frames = FrameCount {0}; frames < 2'000'000; frames += 997)
        check(map.quarterNotesToFrames(map.framesToQuarterNotes(frames, sampleRate),
                                       sampleRate)
              == frames);
};

auto tNoDrift = test("TempoMap/manyTempoChangesAccumulateNoDrift") = []
{
    auto changes = Vector<TempoChange> {};

    for (auto bar = 0; bar < 2000; ++bar)
        changes.add({.quarterNotes = bar * 4.0, .bpm = bar % 2 == 0 ? 120.0 : 60.0});

    auto map = TempoMap(changes, {});

    check(nearlyEqual(map.quarterNotesToSeconds(8000.0), 6000.0, tolerance));
    check(nearlyEqual(map.secondsToQuarterNotes(6000.0), 8000.0, tolerance));
    check(map.quarterNotesToFrames(8000.0, sampleRate) == 288'000'000);
};

auto tDefaultBeforeFirst = test("TempoMap/playsAt120BeforeTheFirstTempo") = []
{
    auto map = TempoMap({{.quarterNotes = 4.0, .bpm = 60.0}}, {});

    check(map.quarterNotesToSeconds(4.0) == 2.0);
    check(map.quarterNotesToSeconds(5.0) == 3.0);
};

auto tBeforeZero = test("TempoMap/continuesTheFirstTempoBeforeZero") = []
{
    auto map = TempoMap::fixed(120.0);

    check(map.quarterNotesToSeconds(-1.0) == -0.5);
    check(map.secondsToQuarterNotes(-0.5) == -1.0);
};

auto tLastWins = test("TempoMap/theLastChangeAtAPositionWins") = []
{
    auto map = TempoMap({{.quarterNotes = 4.0, .bpm = 90.0},
                         {.quarterNotes = 4.0, .bpm = 60.0},
                         {.quarterNotes = 2.0, .bpm = 0.0}},
                        {});

    check(map.getTempoSegments().size() == 2);
    check(map.getTempoAt(4.0) == 60.0);
    check(map.getTempoAt(2.0) == 120.0);
};

auto tMeterChange = test("TempoMap/meterChangeAtABarLine") = []
{
    auto map = TempoMap({}, {{.signature = {4, 4}}, {8.0, {3, 4}}});

    check(map.getBarStart(2) == 8.0);
    check(map.getBarStart(3) == 11.0);
    check(map.getBarLength(3) == 3.0);
    check(map.getTimeSignatureOfBar(1) == TimeSignature {4, 4});
    check(map.getTimeSignatureOfBar(3) == TimeSignature {3, 4});
    check(map.toBarPosition(12.0) == BarPosition {.bar = 3, .beat = 1.0});
    check(map.toBarPosition(7.0) == BarPosition {.bar = 1, .beat = 3.0});
};

auto tMeterChangeMidBar = test("TempoMap/meterChangeInsideABarCutsItShort") = []
{
    auto map = TempoMap({}, {{6.0, {6, 8}}});

    check(map.getBarLength(1) == 2.0);
    check(map.getBarStart(2) == 6.0);
    check(map.getBarStart(3) == 9.0);
    check(map.toBarPosition(7.5) == BarPosition {.bar = 2, .beat = 3.0});
    check(map.getTimeSignatureAt(5.9) == TimeSignature {4, 4});
};

auto tBarRoundTrip = test("TempoMap/barPositionsRoundTrip") = []
{
    auto map = TempoMap({{.quarterNotes = 3.0, .bpm = 90.0}},
                        {{5.0, {5, 8}}, {20.0, {2, 2}}});

    for (auto quarterNotes = 0.0; quarterNotes < 40.0; quarterNotes += 0.125)
        check(nearlyEqual(map.toQuarterNotes(map.toBarPosition(quarterNotes)),
                          quarterNotes,
                          tolerance));
};

auto tNearlyABar = test("TempoMap/aPositionAHairBeforeABarIsInThatBar") = []
{
    auto map = TempoMap::fixed(120.0);

    check(map.getBarAt(4.0 - 1e-9) == 1);
    check(map.toBarPosition(4.0 - 1e-9).beat == 0.0);
    check(map.getBarAt(4.0 - 1e-3) == 0);
};
} // namespace TempoMapTests
