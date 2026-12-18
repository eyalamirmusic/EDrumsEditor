#pragma once

#include "TimeSignature.h"

#include <EDrums/Core/Core.h>

namespace EDrums
{
constexpr auto defaultBpm = 120.0;

// Musical positions this close are the same position, absorbing floating-point
// error. Far less than a frame at any tempo.
constexpr auto quarterNoteTolerance = 1e-6;

// A tempo, in quarter notes per minute, from `quarterNotes` until the next change.
struct TempoChange
{
    double quarterNotes = 0.0;
    double bpm = defaultBpm;

    bool operator==(const TempoChange&) const = default;

    bool isValid() const noexcept;
};

// A meter from `quarterNotes` on. A change that falls inside a bar cuts that bar
// short and starts a new bar where it falls.
struct MeterChange
{
    double quarterNotes = 0.0;
    TimeSignature signature;

    bool operator==(const MeterChange&) const = default;

    bool isValid() const noexcept { return signature.isValid(); }
};

// A tempo change with the time it starts at.
struct TempoSegment
{
    TempoChange change;
    double startSeconds = 0.0;

    double getSecondsPerQuarterNote() const noexcept;
};

// A meter change with the zero-based bar it starts.
struct MeterSegment
{
    MeterChange change;
    int firstBar = 0;
};

// A musical position as a zero-based bar and a zero-based beat within it, counted
// in the bar's meter (eighths in 6/8). The beat has a fractional part.
struct BarPosition
{
    int bar = 0;
    double beat = 0.0;

    bool operator==(const BarPosition&) const = default;
};

// Converts between musical time (quarter notes from the song's start, bars and
// beats) and real time (seconds, frames). The tempo is piecewise constant and
// every conversion is computed from the start of its own segment, so long songs
// accumulate no drift. Quarter note 0 is second 0 and bar 0; positions before it
// continue at the first tempo and meter.
//
// An immutable value: safe to read from any thread, cheap to copy.
class TempoMap
{
public:
    // 120 bpm in 4/4.
    TempoMap();

    // Changes in any order. Invalid ones are dropped, positions before zero
    // move to zero, and of several at one position the last given wins. Before
    // the first tempo the map plays at 120 bpm and before the first meter in 4/4.
    TempoMap(const Vector<TempoChange>& tempoChanges,
             const Vector<MeterChange>& meterChanges);

    static TempoMap fixed(double bpm, TimeSignature signature = {});

    double quarterNotesToSeconds(double quarterNotes) const noexcept;
    double secondsToQuarterNotes(double seconds) const noexcept;

    // The nearest whole frame.
    FrameCount quarterNotesToFrames(double quarterNotes,
                                    double sampleRate) const noexcept;
    double framesToQuarterNotes(FrameCount frames, double sampleRate) const noexcept;

    double getTempoAt(double quarterNotes) const noexcept;
    TimeSignature getTimeSignatureAt(double quarterNotes) const noexcept;
    TimeSignature getTimeSignatureOfBar(int bar) const noexcept;

    int getBarAt(double quarterNotes) const noexcept;
    double getBarStart(int bar) const noexcept;
    double getBarLength(int bar) const noexcept;

    BarPosition toBarPosition(double quarterNotes) const noexcept;
    double toQuarterNotes(const BarPosition& position) const noexcept;

    const Vector<TempoSegment>& getTempoSegments() const noexcept;
    const Vector<MeterSegment>& getMeterSegments() const noexcept;

private:
    const TempoSegment& getTempoSegmentAt(double quarterNotes) const noexcept;
    const TempoSegment& getTempoSegmentAtSeconds(double seconds) const noexcept;
    const MeterSegment& getMeterSegmentAt(double quarterNotes) const noexcept;
    const MeterSegment& getMeterSegmentOfBar(int bar) const noexcept;

    Vector<TempoSegment> tempoSegments;
    Vector<MeterSegment> meterSegments;
};
} // namespace EDrums
