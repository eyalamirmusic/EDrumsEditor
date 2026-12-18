#pragma once

#include "Hit.h"

namespace EDrums
{
// Every track's onsets grouped into hits, sorted by position. Each track's
// onsets are first moved back by its delay; onsets within the window of a
// hit's first one join it.
//
// A hit's trigger is its earliest confident close-mic onset, else its earliest
// confident ambient one, else its earliest onset; equal positions go to the
// role with the higher trigger priority.
Vector<Hit> groupIntoHits(Span<const TrackOnsets> tracks,
                          double sampleRate,
                          const HitSettings& settings = {});
} // namespace EDrums
