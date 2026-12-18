#include <EDrums/Groove/Groove.h>

#include <NanoTest/NanoTest.h>

using namespace nano;
using namespace EDrums;

namespace QuantizePreviewTests
{
constexpr auto sampleRate = 48000.0;
constexpr auto sixteenth = FrameCount {6000};
constexpr auto sourceLength = FrameCount {64 * sixteenth};
constexpr auto preRoll = FrameCount {480};

Grid makeGrid()
{
    return {TempoMap::fixed(120.0), sampleRate, GridDivision::Sixteenth};
}

Vector<Hit> makeHits(const Vector<FrameCount>& positions)
{
    return EA::Vectors::transform(
        positions,
        [](FrameCount position)
        { return Hit {.position = position, .cutPoint = position - preRoll}; });
}

auto tOffsets = test("QuantizePreview/plansEachHitsMoveTowardItsLine") = []
{
    auto hits = makeHits({sixteenth + 300, 2 * sixteenth - 120, 4 * sixteenth});
    auto settings = QuantizeSettings {.strength = 0.5};

    auto previews =
        previewQuantize(hits, EditList(sourceLength), makeGrid(), settings);

    check(previews.size() == 3);
    check(previews[0].hit == 0);
    check(previews[0].onset == sixteenth + 300);
    check(previews[0].line.position == sixteenth);
    check(previews[0].offset == -150);
    check(previews[0].getTarget() == sixteenth + 150);
    check(previews[1].offset == 60);
    check(previews[2].offset == 0);
    check(previews[2].isCaptured);
};

auto tCapture = test("QuantizePreview/marksHitsOutsideTheCaptureWindow") = []
{
    auto hits = makeHits({sixteenth + 300, 2 * sixteenth + 2000});
    auto settings = QuantizeSettings {.captureWindow = 1000};

    auto previews =
        previewQuantize(hits, EditList(sourceLength), makeGrid(), settings);

    check(previews[0].isCaptured);
    check(previews[0].offset == -300);
    check(!previews[1].isCaptured);
    check(previews[1].offset == 0);
};

auto tMatchesQuantize = test("QuantizePreview/matchesWhereQuantizeMovesEachHit") = []
{
    auto hits = makeHits({sixteenth + 300, 2 * sixteenth - 120, 5 * sixteenth + 77});
    auto settings = QuantizeSettings {.strength = 0.8, .crossfadeLength = 100};
    auto original = EditList(sourceLength);
    auto anchors = toQuantizeAnchors(hits);

    auto result = quantize(original, anchors, makeGrid(), settings);
    auto previews = previewQuantize(hits, original, makeGrid(), settings);

    check(previews.size() == hits.size());

    for (auto& preview: previews)
    {
        auto& hit = hits[preview.hit];
        auto* hitSegment = result.edit.getSegments().findIf(
            [&hit](const Segment& segment)
            { return segment.source.start == hit.cutPoint; });

        check(hitSegment != nullptr);
        check(hit.position - hitSegment->getSourceOffset() == preview.getTarget());
    }
};

auto tEdited = test("QuantizePreview/followsTheEditAndSkipsHitsItDoesNotPlay") = []
{
    auto edit = EditList(sourceLength);
    edit.split(3 * sixteenth);
    edit.moveSegment(1, 100);
    edit.setTimelineEnd(0, 2 * sixteenth);

    auto hits = makeHits({sixteenth, 2 * sixteenth + 1000, 4 * sixteenth});
    auto previews = previewQuantize(hits, edit, makeGrid(), {});

    check(previews.size() == 2);
    check(previews[0].hit == 0);
    check(previews[1].hit == 2);
    check(previews[1].onset == 4 * sixteenth + 100);
    check(previews[1].offset == -100);
};
} // namespace QuantizePreviewTests
