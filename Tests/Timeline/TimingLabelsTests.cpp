#include <EDrums/Timeline/Timeline.h>

#include <NanoTest/NanoTest.h>

using namespace nano;
using namespace EDrums;

namespace TimingLabelsTests
{
auto tParseBpm = test("TimingLabels/parsesATempoInRange") = []
{
    check(parseBpm("120") == 120.0);
    check(parseBpm(" 92.5 ") == 92.5);
    check(parseBpm("20") == minBpm);
    check(parseBpm("400") == maxBpm);
};

auto tRefuseBpm = test("TimingLabels/refusesAnythingElse") = []
{
    check(!parseBpm("").has_value());
    check(!parseBpm("fast").has_value());
    check(!parseBpm("120bpm").has_value());
    check(!parseBpm("19.9").has_value());
    check(!parseBpm("401").has_value());
    check(!parseBpm("-120").has_value());
};

auto tFormatBpm = test("TimingLabels/formatsATempo") = []
{
    check(formatBpm(120.0) == "120");
    check(formatBpm(92.5) == "92.50");
};

auto tSignatures = test("TimingLabels/formatsTimeSignatures") = []
{
    check(formatTimeSignature({6, 8}) == "6/8");
    check(getCommonTimeSignatures()[getTimeSignatureIndex({4, 4})]
          == TimeSignature {4, 4});
    check(getTimeSignatureIndex({11, 16}) == -1);
};

auto tFixedTempo = test("TimingLabels/tellsAFixedTempoFromAMap") = []
{
    auto changing = TempoMap(
        {{.quarterNotes = 0.0, .bpm = 100.0}, {.quarterNotes = 16.0, .bpm = 120.0}},
        {});

    check(isFixedTempo(TempoMap(), defaultBpm, {}));
    check(isFixedTempo(TempoMap::fixed(90.0, {6, 8}), 90.0, {6, 8}));
    check(!isFixedTempo(TempoMap::fixed(90.0, {6, 8}), 90.0, {3, 4}));
    check(!isFixedTempo(changing, 100.0, {}));
};

auto tDivisions = test("TimingLabels/namesEveryDivision") = []
{
    auto& divisions = getGridDivisions();

    check(divisions.size() == 8);
    check(getDivisionName(GridDivision::Sixteenth) == "1/16");
    check(getDivisionName(GridDivision::EighthTriplet) == "1/8T");

    for (auto index = 0; index < divisions.size(); ++index)
    {
        check(!getDivisionName(divisions[index]).empty());
        check(getDivisionIndex(divisions[index]) == index);
    }
};
} // namespace TimingLabelsTests
