#pragma once

#include "../Hits/HitGrouping.h"

#include <EDrums/Audio/Audio.h>

#include <functional>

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

// Reports an analysis's progress, 0 to 1, as each track's onsets are found, and
// lets its caller stop it. Both are called on the pool's threads, possibly at
// once, so they must be thread safe.
struct TransientAnalysisMonitor
{
    std::function<void(double fraction)> onProgress = [](double) {};
    std::function<bool()> shouldStop = [] { return false; };
};

// The onsets of every track, each ambient track's delay behind the close mics
// and the hits they group into. Tracks are analysed in parallel on eacp's
// shared thread pool, and the call blocks until all are done; a track with no
// audio has no onsets. Every track is taken to be at the first one's rate.
//
// Once the monitor asks to stop, tracks not yet started are skipped and the
// result is incomplete: a caller that stops discards it.
TransientAnalysis analyseTransients(Span<const TrackToAnalyse> tracks,
                                    const TransientSettings& settings = {},
                                    const TransientAnalysisMonitor& monitor = {});
} // namespace EDrums
