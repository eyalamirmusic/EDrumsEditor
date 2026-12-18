#include "TempoMap.h"

#include <cmath>

namespace EDrums
{
constexpr auto secondsPerMinute = 60.0;

namespace Vectors = EA::Vectors;

bool TempoChange::isValid() const noexcept
{
    return std::isfinite(quarterNotes) && std::isfinite(bpm) && bpm > 0.0;
}

double TempoSegment::getSecondsPerQuarterNote() const noexcept
{
    return secondsPerMinute / change.bpm;
}

namespace
{
double getSecondsWithin(const TempoSegment& segment, double quarterNotes) noexcept
{
    return segment.startSeconds
           + (quarterNotes - segment.change.quarterNotes)
                 * segment.getSecondsPerQuarterNote();
}

double getQuarterNotesWithin(const TempoSegment& segment, double seconds) noexcept
{
    return segment.change.quarterNotes
           + (seconds - segment.startSeconds) / segment.getSecondsPerQuarterNote();
}

int getBarsBetween(const MeterSegment& segment, double quarterNotes) noexcept
{
    auto bars = (quarterNotes - segment.change.quarterNotes)
                / segment.change.signature.getBarLength();

    return (int) std::floor(bars + quarterNoteTolerance);
}

// Valid changes in position order, none before zero, one per position (the
// last given), starting with a default change at zero when none is there.
template <typename Change>
Vector<Change> normaliseChanges(const Vector<Change>& changes)
{
    auto valid = Vectors::filter(changes, [](auto& c) { return c.isValid(); });

    for (auto& change: valid)
        change.quarterNotes = std::max(change.quarterNotes, 0.0);

    Vectors::stableSort(
        valid, [](auto& a, auto& b) { return a.quarterNotes < b.quarterNotes; });

    auto result = Vector<Change> {};

    if (valid.empty() || valid.front().quarterNotes > 0.0)
        result.add(Change {});

    for (auto& change: valid)
    {
        if (!result.empty() && result.back().quarterNotes == change.quarterNotes)
            result.back() = change;
        else
            result.add(change);
    }

    return result;
}

Vector<TempoSegment> makeTempoSegments(const Vector<TempoChange>& changes)
{
    auto segments = Vector<TempoSegment> {};

    for (auto& change: normaliseChanges(changes))
    {
        auto startSeconds = segments.empty() ? 0.0
                                             : getSecondsWithin(segments.back(),
                                                                change.quarterNotes);
        segments.add({.change = change, .startSeconds = startSeconds});
    }

    return segments;
}

int getFirstBar(const MeterSegment& previous, double quarterNotes) noexcept
{
    auto bars = (quarterNotes - previous.change.quarterNotes)
                / previous.change.signature.getBarLength();

    return previous.firstBar + (int) std::ceil(bars - quarterNoteTolerance);
}

Vector<MeterSegment> makeMeterSegments(const Vector<MeterChange>& changes)
{
    auto segments = Vector<MeterSegment> {};

    for (auto& change: normaliseChanges(changes))
    {
        auto firstBar =
            segments.empty() ? 0 : getFirstBar(segments.back(), change.quarterNotes);
        segments.add({.change = change, .firstBar = firstBar});
    }

    return segments;
}

// The segment holding `key`: the last one starting at or before it, or the
// first when `key` comes before them all.
template <typename Segment, typename KeyOf>
const Segment&
    findSegment(const Vector<Segment>& segments, double key, KeyOf keyOf) noexcept
{
    auto index = Vectors::upperBoundIndex(segments, key, keyOf) - 1;
    return segments[std::max(index, 0)];
}
} // namespace

TempoMap::TempoMap()
    : TempoMap({}, {})
{
}

TempoMap::TempoMap(const Vector<TempoChange>& tempoChanges,
                   const Vector<MeterChange>& meterChanges)
    : tempoSegments(makeTempoSegments(tempoChanges))
    , meterSegments(makeMeterSegments(meterChanges))
{
}

TempoMap TempoMap::fixed(double bpm, TimeSignature signature)
{
    return {Vector<TempoChange> {{.bpm = bpm}},
            Vector<MeterChange> {{.signature = signature}}};
}

double TempoMap::quarterNotesToSeconds(double quarterNotes) const noexcept
{
    return getSecondsWithin(getTempoSegmentAt(quarterNotes), quarterNotes);
}

double TempoMap::secondsToQuarterNotes(double seconds) const noexcept
{
    return getQuarterNotesWithin(getTempoSegmentAtSeconds(seconds), seconds);
}

FrameCount TempoMap::quarterNotesToFrames(double quarterNotes,
                                          double sampleRate) const noexcept
{
    return secondsToFrames(quarterNotesToSeconds(quarterNotes), sampleRate);
}

double TempoMap::framesToQuarterNotes(FrameCount frames,
                                      double sampleRate) const noexcept
{
    return secondsToQuarterNotes(framesToSeconds(frames, sampleRate));
}

double TempoMap::getTempoAt(double quarterNotes) const noexcept
{
    return getTempoSegmentAt(quarterNotes).change.bpm;
}

TimeSignature TempoMap::getTimeSignatureAt(double quarterNotes) const noexcept
{
    return getMeterSegmentAt(quarterNotes).change.signature;
}

TimeSignature TempoMap::getTimeSignatureOfBar(int bar) const noexcept
{
    return getMeterSegmentOfBar(bar).change.signature;
}

int TempoMap::getBarAt(double quarterNotes) const noexcept
{
    auto& segment = getMeterSegmentAt(quarterNotes + quarterNoteTolerance);
    return segment.firstBar + getBarsBetween(segment, quarterNotes);
}

double TempoMap::getBarStart(int bar) const noexcept
{
    auto& segment = getMeterSegmentOfBar(bar);
    return segment.change.quarterNotes
           + (bar - segment.firstBar) * segment.change.signature.getBarLength();
}

double TempoMap::getBarLength(int bar) const noexcept
{
    return getBarStart(bar + 1) - getBarStart(bar);
}

BarPosition TempoMap::toBarPosition(double quarterNotes) const noexcept
{
    auto bar = getBarAt(quarterNotes);
    auto beatLength = getTimeSignatureOfBar(bar).getBeatLength();
    auto beat = (quarterNotes - getBarStart(bar)) / beatLength;

    return {.bar = bar, .beat = std::max(beat, 0.0)};
}

double TempoMap::toQuarterNotes(const BarPosition& position) const noexcept
{
    auto beatLength = getTimeSignatureOfBar(position.bar).getBeatLength();
    return getBarStart(position.bar) + position.beat * beatLength;
}

const Vector<TempoSegment>& TempoMap::getTempoSegments() const noexcept
{
    return tempoSegments;
}

const Vector<MeterSegment>& TempoMap::getMeterSegments() const noexcept
{
    return meterSegments;
}

const TempoSegment& TempoMap::getTempoSegmentAt(double quarterNotes) const noexcept
{
    return findSegment(tempoSegments,
                       quarterNotes,
                       [](auto& segment) { return segment.change.quarterNotes; });
}

const TempoSegment& TempoMap::getTempoSegmentAtSeconds(double seconds) const noexcept
{
    return findSegment(
        tempoSegments, seconds, [](auto& segment) { return segment.startSeconds; });
}

const MeterSegment& TempoMap::getMeterSegmentAt(double quarterNotes) const noexcept
{
    return findSegment(meterSegments,
                       quarterNotes,
                       [](auto& segment) { return segment.change.quarterNotes; });
}

const MeterSegment& TempoMap::getMeterSegmentOfBar(int bar) const noexcept
{
    return findSegment(meterSegments,
                       (double) bar,
                       [](auto& segment) { return (double) segment.firstBar; });
}
} // namespace EDrums
