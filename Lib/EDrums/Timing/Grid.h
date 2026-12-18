#pragma once

#include "TempoMap.h"

namespace EDrums
{
// How finely a grid divides each bar. Beat follows the meter (an eighth in 6/8);
// the others are fixed note values, the triplets three to the next longer one.
enum class GridDivision
{
    Bar,
    Beat,
    Eighth,
    Sixteenth,
    ThirtySecond,
    QuarterTriplet,
    EighthTriplet,
    SixteenthTriplet
};

// The spacing of a division's lines, in quarter notes, in a bar of `signature`.
double getDivisionLength(GridDivision division, TimeSignature signature) noexcept;

enum class GridLineKind
{
    Bar,
    Beat,
    Subdivision
};

struct GridLine
{
    FrameCount position = 0;
    double quarterNotes = 0.0;
    GridLineKind kind = GridLineKind::Subdivision;

    bool operator==(const GridLine&) const = default;
};

// What the user chooses of a grid, apart from the tempo map it follows.
struct GridSettings
{
    GridDivision division = GridDivision::Sixteenth;
    double swing = 0.0;

    bool operator==(const GridSettings&) const = default;
};

// The lines of a division over a tempo map, as frames at a sample rate. Every
// bar restarts the grid at its first line, so a bar a meter change cuts short
// ends early instead of shifting the bars after it.
//
// Swing (0 to 1) delays every second line of a bar: at 1 it lands two thirds of
// the way to the next straight line, the triplet shuffle. A line keeps the kind
// of its straight position.
//
// An immutable value holding its own copy of the tempo map.
class Grid
{
public:
    Grid(TempoMap tempoMap,
         double sampleRate,
         GridDivision division,
         double swing = 0.0);
    Grid(TempoMap tempoMap, double sampleRate, const GridSettings& settings);

    // The lines whose positions fall in `range`, in order.
    Vector<GridLine> getLines(const FrameRange& range) const;

    // The line nearest `position`, the earlier one on a tie.
    GridLine getNearestLine(FrameCount position) const;

    const TempoMap& getTempoMap() const noexcept { return tempoMap; }
    double getSampleRate() const noexcept { return sampleRate; }
    GridDivision getDivision() const noexcept { return division; }
    double getSwing() const noexcept { return swing; }
    GridSettings getSettings() const noexcept { return {division, swing}; }

private:
    Vector<GridLine> getLinesOfBars(int firstBar, int lastBar) const;
    void addLinesOfBar(int bar, Vector<GridLine>& lines) const;
    int getBarAtFrame(FrameCount position) const noexcept;

    TempoMap tempoMap;
    double sampleRate;
    GridDivision division;
    double swing;
};
} // namespace EDrums
