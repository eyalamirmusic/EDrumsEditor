#pragma once

#include "Hit.h"

namespace EDrums
{
// The user's edits to a hit list. Each returns the edited copy, still sorted
// by position, and leaves the list unchanged when the index or track is not
// valid. `preRoll` is getPreRollFrames of the settings the hits were made with.

// A hit placed by hand at `position`, with no onsets and no trigger track.
Vector<Hit> addHit(const Vector<Hit>& hits, FrameCount position, FrameCount preRoll);

Vector<Hit> removeHit(const Vector<Hit>& hits, int index);

// The hit and its cut moved by `offset` frames, never before 0.
Vector<Hit> nudgeHit(const Vector<Hit>& hits,
                     int index,
                     FrameCount offset,
                     FrameCount preRoll);

// The hit placed at `track`'s earliest onset in it instead, the cut following;
// unchanged when that track heard nothing of this hit.
Vector<Hit> setTriggerTrack(const Vector<Hit>& hits,
                            int index,
                            int track,
                            FrameCount preRoll);

// The index of the hit whose cut is nearest to `position`; -1 when empty.
int findNearestHit(const Vector<Hit>& hits, FrameCount position) noexcept;
} // namespace EDrums
