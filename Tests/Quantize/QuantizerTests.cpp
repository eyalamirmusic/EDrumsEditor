#include <EDrums/Quantize/Quantize.h>
#include <TestSupport/TestAudio.h>

#include <NanoTest/NanoTest.h>

using namespace nano;
using namespace EDrums;
using namespace EDrums::Testing;

namespace QuantizerTests
{
constexpr auto sampleRate = 48000.0;
constexpr auto sixteenth = FrameCount {6000};
constexpr auto sourceLength = FrameCount {64 * sixteenth};
constexpr auto preRoll = FrameCount {200};

Grid makeGrid(GridDivision division = GridDivision::Sixteenth, double swing = 0.0)
{
    return {TempoMap::fixed(120.0), sampleRate, division, swing};
}

QuantizeSettings makeSettings()
{
    return {.crossfadeLength = 100, .minSegmentLength = 500};
}

Vector<QuantizeAnchor> makeAnchors(const Vector<FrameCount>& onsets)
{
    return EA::Vectors::transform(
        onsets,
        [](FrameCount onset)
        { return QuantizeAnchor {.cut = onset - preRoll, .onset = onset}; });
}

QuantizeResult quantizeOnsets(const Vector<FrameCount>& onsets,
                              const QuantizeSettings& settings = makeSettings(),
                              const Grid& grid = makeGrid())
{
    auto anchors = makeAnchors(onsets);
    return quantize(
        EditList(sourceLength), Span<const QuantizeAnchor>(anchors), grid, settings);
}

// The hit's own segment: the one starting at its cut.
const Segment& getHitSegment(const EditList& list, FrameCount onset)
{
    for (auto& segment: list.getSegments())
        if (segment.source.start == onset - preRoll)
            return segment;

    throw std::runtime_error("No segment starts at the hit's cut");
}

FrameCount getOnsetPosition(const EditList& list, FrameCount onset)
{
    return onset - getHitSegment(list, onset).getSourceOffset();
}

FrameCount getNearestSixteenth(FrameCount position)
{
    return (position + sixteenth / 2) / sixteenth * sixteenth;
}

// No gap anywhere from frame 0 to the end, and every overlap a crossfade: the
// earlier segment fading out exactly where the later one fades in.
bool isContiguousWithCrossfades(const EditList& list)
{
    auto& segments = list.getSegments();

    if (segments.empty() || segments.front().timelineStart != 0)
        return false;

    for (auto index = 1; index < segments.size(); ++index)
    {
        auto& earlier = segments[index - 1];
        auto& later = segments[index];
        auto overlap = earlier.getTimelineEnd() - later.timelineStart;

        if (overlap < 0 || earlier.fadeOut != overlap || later.fadeIn != overlap)
            return false;
    }

    return true;
}

bool hasWarning(const QuantizeResult& result, QuantizeWarningKind kind)
{
    return EA::Vectors::contains(
        EA::Vectors::transform(result.warnings, [](auto& w) { return w.kind; }),
        kind);
}

MS::Buffer makeSource()
{
    return makeBuffer(1, (int) sourceLength, getRampSample);
}

Vector<float> render(const EditList& list, const MS::Buffer& source)
{
    auto reader = BufferSourceReader(source);
    auto output = Vector<float>((int) list.getTimelineLength());
    renderChannel(list, reader, 0, 0, Span<float>(output));
    return output;
}

// True when the rendered timeline frames are the source's, `sourceOffset`
// frames on, bit for bit.
bool playsSourceExactly(const Vector<float>& rendered,
                        const MS::Buffer& source,
                        const FrameRange& timeline,
                        FrameCount sourceOffset)
{
    for (auto frame = timeline.start; frame < timeline.end(); ++frame)
        if (rendered[(int) frame]
            != source.getChannel(0)[(std::size_t) (frame + sourceOffset)])
            return false;

    return true;
}

auto tNoAnchors = test("Quantize/leavesTheEditUnchangedWithoutAnchors") = []
{
    auto result = quantizeOnsets({});

    check(result.edit == EditList(sourceLength));
    check(result.warnings.empty());
};

auto tUnplayed = test("Quantize/skipsAnchorsTheEditDoesNotPlay") = []
{
    auto result = quantizeOnsets({sourceLength + 1000});

    check(result.edit == EditList(sourceLength));
};

auto tZeroStrength = test("Quantize/zeroStrengthOnlySlicesTheEdit") = []
{
    auto source = makeSource();
    auto settings = makeSettings();
    settings.strength = 0.0;

    auto result = quantizeOnsets({6240, 11820, 18090}, settings);

    check(result.edit.getNumSegments() == 4);
    check(result.warnings.empty());

    for (auto& segment: result.edit.getSegments())
        check(segment.getSourceOffset() == 0 && segment.fadeIn == 0
              && segment.fadeOut == 0);

    check(render(result.edit, source) == render(EditList(sourceLength), source));
};

auto tFullStrength = test("Quantize/fullStrengthPutsOnsetsOnTheGrid") = []
{
    auto onsets = Vector<FrameCount> {6240, 11820, 18090, 23700, 30000};
    auto result = quantizeOnsets(onsets);

    check(isValid(result.edit));

    for (auto onset: onsets)
        check(getOnsetPosition(result.edit, onset) == getNearestSixteenth(onset));
};

auto tHalfStrength = test("Quantize/halfStrengthMovesHitsHalfway") = []
{
    auto settings = makeSettings();
    settings.strength = 0.5;

    auto result = quantizeOnsets({6240, 11820}, settings);

    check(getQuantizeOffset(6240, makeGrid(), settings) == -120);
    check(getOnsetPosition(result.edit, 6240) == 6120);
    check(getOnsetPosition(result.edit, 11820) == 11910);
};

auto tCaptureWindow = test("Quantize/captureWindowLeavesFarHitsInPlace") = []
{
    auto settings = makeSettings();
    settings.captureWindow = 250;

    auto result = quantizeOnsets({6100, 13000}, settings);

    check(getOnsetPosition(result.edit, 6100) == 6000);
    check(getOnsetPosition(result.edit, 13000) == 13000);
};

auto tContiguous = test("Quantize/closesGapsAndTrimsOverlaps") = []
{
    auto result = quantizeOnsets({6240, 11820, 18090, 23700, 30000});

    check(isContiguousWithCrossfades(result.edit));
    check(result.edit.getTimelineLength() == sourceLength);
};

auto tCrossfadeEnd = test("Quantize/crossfadesEndBeforeTheNextOnset") = []
{
    auto settings = makeSettings();
    settings.crossfadeLength = 500;

    auto onsets = Vector<FrameCount> {6240, 11820, 18090};
    auto result = quantizeOnsets(onsets, settings);

    check(isContiguousWithCrossfades(result.edit));

    for (auto onset: onsets)
    {
        auto& segment = getHitSegment(result.edit, onset);

        check(segment.fadeIn == preRoll);
        check(segment.timelineStart + segment.fadeIn
              <= getOnsetPosition(result.edit, onset));
    }
};

auto tUntouched = test("Quantize/unmovedAudioRendersAsTheSource") = []
{
    auto source = makeSource();
    auto result = quantizeOnsets({6000, 12000, 18000, 24300});
    auto rendered = render(result.edit, source);
    auto& lastHit = getHitSegment(result.edit, 24300);

    check(lastHit.timelineStart == 23800);
    check(lastHit.fadeIn == 100);
    check(playsSourceExactly(rendered, source, makeFrameRange(0, 23800), 0));
    check(playsSourceExactly(
        rendered, source, makeFrameRange(23900, sourceLength - 300), 300));

    for (auto onset: {6000, 12000})
    {
        auto& segment = getHitSegment(result.edit, onset);
        check(segment.fadeIn == 0 && segment.fadeOut == 0);
    }
};

auto tDoubleHit = test("Quantize/warnsWhenAFillPlaysTheNextHitTwice") = []
{
    auto result = quantizeOnsets({6000, 11600});

    check(result.warnings
          == Vector<QuantizeWarning> {
              {.kind = QuantizeWarningKind::DoubleHit, .position = 11600}});
    check(isContiguousWithCrossfades(result.edit));
};

auto tNoDoubleHit = test("Quantize/shortFillsBeforeTheNextOnsetDoNotWarn") = []
{
    auto result = quantizeOnsets({6000, 11950});

    check(getOnsetPosition(result.edit, 11950) == 12000);
    check(result.warnings.empty());
};

auto tMaxFill = test("Quantize/leavesGapsLongerThanTheLongestFillOpen") = []
{
    auto settings = makeSettings();
    settings.maxFillLength = 150;

    auto result = quantizeOnsets({6000, 11600}, settings);
    auto& earlier = getHitSegment(result.edit, 6000);
    auto& later = getHitSegment(result.edit, 11600);

    check(result.warnings
          == Vector<QuantizeWarning> {
              {.kind = QuantizeWarningKind::FillTooLong, .position = 11550}});
    check(earlier.getTimelineEnd() == 11550);
    check(earlier.fadeOut == 100);
    check(later.timelineStart == 11800);
    check(later.fadeIn == 100);
};

auto tSwing = test("Quantize/swingMovesHitsToSwungLines") = []
{
    auto swung = makeGrid(GridDivision::Eighth, 1.0);
    auto straight = makeGrid(GridDivision::Eighth);

    check(
        getOnsetPosition(quantizeOnsets({14500}, makeSettings(), swung).edit, 14500)
        == 16000);
    check(getOnsetPosition(quantizeOnsets({14500}, makeSettings(), straight).edit,
                           14500)
          == 12000);
};

auto tMinLength = test("Quantize/keepsHitsTheMinimumLengthApart") = []
{
    auto result = quantizeOnsets({6200, 7400});

    check(getOnsetPosition(result.edit, 6200) == 6000);
    check(getOnsetPosition(result.edit, 7400) == 6500);
    check(result.warnings
          == Vector<QuantizeWarning> {
              {.kind = QuantizeWarningKind::HitTooClose, .position = 6500}});
    check(isValid(result.edit));
};

auto tCloseHits = test("Quantize/neverBringsCloseHitsCloserThanTheyWere") = []
{
    auto result = quantizeOnsets({6200, 6500});

    check(getOnsetPosition(result.edit, 6500) - getOnsetPosition(result.edit, 6200)
          == 300);
    check(hasWarning(result, QuantizeWarningKind::HitTooClose));
    check(isContiguousWithCrossfades(result.edit));
};

auto tThousands = test("Quantize/thousandsOfHitsGiveAValidContiguousEdit") = []
{
    constexpr auto numHits = 5000;
    auto onsets = Vector<FrameCount>();

    for (auto hit = 1; hit <= numHits; ++hit)
        onsets.add(hit * sixteenth + (hit * 7919) % 601 - 300);

    auto anchors = makeAnchors(onsets);
    auto original = EditList((numHits + 2) * sixteenth);
    auto result = quantize(
        original, Span<const QuantizeAnchor>(anchors), makeGrid(), makeSettings());

    check(isValid(result.edit));
    check(result.edit.getNumSegments() == numHits + 1);
    check(isContiguousWithCrossfades(result.edit));
};

auto tDefaults = test("QuantizeSettings/defaultsScaleWithTheSampleRate") = []
{
    auto settings = getDefaultQuantizeSettings(sampleRate);

    check(settings.strength == 1.0);
    check(settings.crossfadeLength == 240);
    check(settings.maxFillLength == 4800);
    check(settings.minSegmentLength == 960);
};
} // namespace QuantizerTests
