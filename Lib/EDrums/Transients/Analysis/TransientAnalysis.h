#pragma once

#include "../Hits/HitGrouping.h"

#include <EDrums/Audio/Audio.h>

namespace EDrums
{
struct TrackToAnalyse
{
    SourceAudio audio;
    DrumRole role = DrumRole::Other;
    OnsetSettings onsets;
};

// The settings for a whole kit. A plain aggregate, so it can be saved.
struct TransientSettings
{
    HitSettings hits;

    // The longest delay an ambient mic is searched for, behind the close mics.
    double maxAmbientDelaySeconds = 0.03;
};

struct TransientAnalysis
{
    // One per analysed track, in the same order.
    Vector<TrackOnsets> tracks;
    Vector<Hit> hits;
};

// The onsets of every track, each ambient track's delay behind the close mics
// and the hits they group into. Tracks are analysed in parallel on eacp's
// shared thread pool, and the call blocks until all are done; a track with no
// audio has no onsets. Every track is taken to be at the first one's rate.
TransientAnalysis analyseTransients(Span<const TrackToAnalyse> tracks,
                                    const TransientSettings& settings = {});
} // namespace EDrums
