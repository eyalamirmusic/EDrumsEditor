#pragma once

#include "TimeAxis.h"

#include <EDrums/Timing/Grid.h>

namespace EDrums
{
// A grid line placed in the view, with the zero-based bar it lies in.
struct VisibleGridLine
{
    GridLine line;
    int bar = 0;
    float x = 0.f;

    bool operator==(const VisibleGridLine&) const = default;
};

// The grid's lines in view, thinned so none is drawn closer than `minSpacing`
// points to the next: subdivisions go first, then beats, then bars, which are
// kept every second, fourth, eighth... bar counting from bar 0.
Vector<VisibleGridLine>
    getVisibleGridLines(const Grid& grid, const TimeAxis& axis, float minSpacing);

// The smallest power of two `stride` for which every stride-th bar of the lines
// lies at least `minSpacing` points from the next: which bars to number.
int getBarStride(const Vector<VisibleGridLine>& lines, float minSpacing);

bool isBarShown(int bar, int stride) noexcept;

// A round step, in seconds, for time ticks at least `minSpacing` points apart.
double getTimeTickStep(double secondsPerPoint, float minSpacing) noexcept;

// The frames of every multiple of `stepSeconds` in view.
Vector<FrameCount>
    getTimeTicks(const TimeAxis& axis, double sampleRate, double stepSeconds);
} // namespace EDrums
