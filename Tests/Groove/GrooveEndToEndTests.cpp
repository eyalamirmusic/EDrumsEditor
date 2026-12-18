#include <TestSupport/GrooveTestKit.h>

#include <NanoTest/NanoTest.h>

#include <algorithm>
#include <cmath>
#include <numbers>
#include <optional>

using namespace nano;
using namespace EDrums;
using namespace EDrums::GrooveTesting;

namespace GrooveEndToEndTests
{
constexpr auto eighth = 12000;
constexpr auto firstLine = 2;
constexpr auto numHits = 48;
constexpr auto tolerance = FrameCount {4};

constexpr auto kick = 0;
constexpr auto snare = 1;
constexpr auto overhead = 2;

Grid makeGrid()
{
    return {TempoMap::fixed(120.0), drumSampleRate, GridDivision::Eighth};
}

FrameCount getLine(int hit)
{
    return (firstLine + hit) * eighth;
}

bool isKick(int hit)
{
    return hit % 2 == 0;
}

// A drummer drifting up to 14.5 ms ahead of and behind the grid over the take,
// with up to 0.5 ms of jitter on each hit: never far from the hit before.
Vector<int> makeDriftingTiming()
{
    auto random = eacp::Random(7);
    auto timing = Vector<int>();

    for (auto hit = 0; hit < numHits; ++hit)
    {
        auto drift = std::sin(2.0 * std::numbers::pi * hit / numHits);
        timing.add(toFrames(0.0145 * drift)
                   + toFrames(0.0005 * random.get(-1.f, 1.f)));
    }

    return timing;
}

// Each hit anywhere up to 15 ms off the grid, whatever the one before did.
Vector<int> makeLooseTiming()
{
    auto random = eacp::Random(3);
    auto timing = Vector<int>();

    for (auto hit = 0; hit < numHits; ++hit)
        timing.add(toFrames(0.015 * random.get(-1.f, 1.f)));

    return timing;
}

// Kick and snare in turn on every eighth at 120 bpm, each off its line by the
// timing.
TestKit makeHumanizedKit(const Vector<int>& timing)
{
    auto kicks = Vector<int>();
    auto snares = Vector<int>();

    for (auto hit = 0; hit < numHits; ++hit)
        (isKick(hit) ? kicks : snares).add((int) getLine(hit) + timing[hit]);

    return makeKit(kicks, snares, (int) getLine(numHits + 2));
}

QuantizeResult quantizeKit(const TestKit& kit, const HitMap& map)
{
    return quantizeHits(EditList(kit.getLength()),
                        map.getHits(),
                        makeGrid(),
                        getDefaultQuantizeSettings(drumSampleRate));
}

Vector<HitQuantizePreview> previewKit(const TestKit& kit, const HitMap& map)
{
    return previewQuantize(map.getHits(),
                           EditList(kit.getLength()),
                           makeGrid(),
                           getDefaultQuantizeSettings(drumSampleRate));
}

Vector<float> render(const EditList& edit, const SourceAudio& audio)
{
    auto rendered = Vector<float>((int) edit.getTimelineLength());
    auto reader = BufferSourceReader(audio->getAudio());
    renderChannel(edit, reader, 0, 0, rendered);
    return rendered;
}

Vector<FrameCount> getOnsetPositions(const Vector<float>& audio)
{
    return EA::Vectors::transform(detectOnsets(audio, drumSampleRate),
                                  [](const Onset& onset) { return onset.position; });
}

Vector<FrameCount> getRenderedOnsets(const EditList& edit, const SourceAudio& audio)
{
    return getOnsetPositions(render(edit, audio));
}

// How far each of the track's onsets moved from its source to the render, when
// they pair up one to one.
std::optional<Vector<FrameCount>> getOnsetMoves(const EditList& edit,
                                                const SourceAudio& audio)
{
    auto before = getOnsetPositions(mixToMono(*audio));
    auto after = getRenderedOnsets(edit, audio);

    if (before.size() != after.size())
        return std::nullopt;

    auto moves = Vector<FrameCount>();

    for (auto index = 0; index < before.size(); ++index)
        moves.add(after[index] - before[index]);

    return moves;
}

bool isWithinTolerance(const Vector<FrameCount>& actual,
                       const Vector<FrameCount>& expected)
{
    if (actual.size() != expected.size())
        return false;

    for (auto index = 0; index < actual.size(); ++index)
        if (std::abs(actual[index] - expected[index]) > tolerance)
            return false;

    return true;
}

Vector<FrameCount> getLines(bool kicks)
{
    auto lines = Vector<FrameCount>();

    for (auto hit = 0; hit < numHits; ++hit)
        if (isKick(hit) == kicks)
            lines.add(getLine(hit));

    return lines;
}

// How far quantize plans to move each kick, or each snare.
Vector<FrameCount> getPlannedMoves(const Vector<HitQuantizePreview>& previews,
                                   bool kicks)
{
    auto moves = Vector<FrameCount>();

    for (auto& preview: previews)
        if (isKick(preview.hit) == kicks)
            moves.add(preview.offset);

    return moves;
}

const Segment* findHitSegment(const EditList& edit, const QuantizeAnchor& anchor)
{
    return edit.getSegments().findIf([&anchor](const Segment& segment)
                                     { return segment.source.start == anchor.cut; });
}

auto tEndToEnd =
    test("GrooveEndToEnd/quantizesAHumanizedKitOntoTheGridOnEveryTrack") = []
{
    auto kit = makeHumanizedKit(makeDriftingTiming());
    auto map = analyseKit(kit);
    auto result = quantizeKit(kit, map);
    auto previews = previewKit(kit, map);
    auto& edit = result.edit;

    check(map.getHits().size() == numHits);
    check(map.getTrackOnsets()[overhead].delay == overheadDelay);
    check(previews.size() == numHits);
    check(result.warnings.empty());
    check(isValid(edit));

    check(
        isWithinTolerance(getRenderedOnsets(edit, kit.audio[kick]), getLines(true)));
    check(isWithinTolerance(getRenderedOnsets(edit, kit.audio[snare]),
                            getLines(false)));

    // The overhead hears only the snares clearly enough to find their onsets.
    for (auto track: {kick, snare, overhead})
    {
        auto moves = getOnsetMoves(edit, kit.audio[track]);

        check(moves.has_value());
        check(
            moves
            && isWithinTolerance(*moves, getPlannedMoves(previews, track == kick)));
    }
};

auto tCrossfades = test("GrooveEndToEnd/joinsCrossfadeBeforeEachMovedOnset") = []
{
    auto kit = makeHumanizedKit(makeDriftingTiming());
    auto map = analyseKit(kit);
    auto anchors = toQuantizeAnchors(map.getHits());
    auto edit = quantizeKit(kit, map).edit;
    auto crossfade = getDefaultQuantizeSettings(drumSampleRate).crossfadeLength;
    auto& segments = edit.getSegments();

    check(segments.size() == numHits + 1);

    for (auto index = 1; index < segments.size(); ++index)
        check(segments[index - 1].getTimelineEnd() >= segments[index].timelineStart);

    for (auto& anchor: anchors)
    {
        auto* segment = findHitSegment(edit, anchor);
        check(segment != nullptr);

        auto onset = anchor.onset - segment->getSourceOffset();
        check(onset == makeGrid().getNearestLine(onset).position);
        check(segment->fadeIn == crossfade || segment->fadeIn == 0);
        check(segment->timelineStart + segment->fadeIn < onset);
    }
};

// A hit moving later than the one before by more than the pre-roll less the
// crossfade is filled with the earlier hit's audio past its own onset.
auto tLoose =
    test("GrooveEndToEnd/warnsOfDoubleHitsWhereAFillPassesTheNextOnset") = []
{
    auto kit = makeHumanizedKit(makeLooseTiming());
    auto map = analyseKit(kit);
    auto result = quantizeKit(kit, map);
    auto previews = previewKit(kit, map);
    auto crossfade = getDefaultQuantizeSettings(drumSampleRate).crossfadeLength;
    auto previousOffset = FrameCount {0};
    auto expectedDoubleHits = 0;

    for (auto& preview: previews)
    {
        if (preview.offset - previousOffset + crossfade > map.getPreRoll())
            ++expectedDoubleHits;

        previousOffset = preview.offset;
    }

    auto doubleHits = std::ranges::count(
        result.warnings, QuantizeWarningKind::DoubleHit, &QuantizeWarning::kind);

    check(previews.size() == numHits);
    check(expectedDoubleHits > 0);
    check(doubleHits == expectedDoubleHits);
};
} // namespace GrooveEndToEndTests
