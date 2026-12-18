#pragma once

#include "../Onsets/OnsetDetection.h"
#include "../Roles/DrumRole.h"

namespace EDrums
{
// One track's onsets and how its mic relates to the close mics.
struct TrackOnsets
{
    DrumRole role = DrumRole::Other;
    Vector<Onset> onsets;

    // How much later than the close mics this track hears the kit; 0 for a
    // close mic.
    FrameCount delay = 0;
};

// One track's onset as part of a hit.
struct HitOnset
{
    int track = 0;
    Onset onset;

    // The onset moved back by its track's delay, onto the close mics' time.
    FrameCount alignedPosition = 0;
};

// One drum hit across the kit: the onsets every track heard of it, and where
// the edit cuts.
struct Hit
{
    static constexpr int noTrigger = -1;

    Vector<HitOnset> onsets;

    // The track whose onset places the hit; noTrigger for a hit placed by hand.
    int triggerTrack = noTrigger;

    // Where the hit happens: the trigger onset's aligned position, or where it
    // was placed or nudged to.
    FrameCount position = 0;

    // Where the edit cuts: the position less the pre-roll, never before 0.
    FrameCount cutPoint = 0;
};

// How onsets become hits. A plain aggregate, so it can be saved.
struct HitSettings
{
    // Onsets this close to a hit's first onset (after delay alignment) belong
    // to it; 20 to 40 ms suits most kits.
    double windowSeconds = 0.03;

    // How far before the trigger onset the cut goes, so the attack stays whole.
    // It holds quantize's crossfade (5 ms by default) with room to spare, and a
    // hit that moves later than the one before by up to the pre-roll less the
    // crossfade is filled without replaying its attack.
    double preRollSeconds = 0.01;

    // An onset at least this strong may trigger a hit ahead of weaker ones.
    float confidentStrength = 0.2f;
};

FrameCount getPreRollFrames(const HitSettings& settings, double sampleRate);

// The cut for a hit at `position`: `preRoll` earlier, never before 0.
FrameCount getCutPoint(FrameCount position, FrameCount preRoll) noexcept;
} // namespace EDrums
