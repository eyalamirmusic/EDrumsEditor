#pragma once

#include <EDrums/Core/Core.h>

namespace EDrums
{
// Where a drum hit starts on one track, to the sample.
struct Onset
{
    FrameCount position = 0;

    // The hit's spectral flux relative to the track's strongest, in (0, 1].
    float strength = 0.f;
};

// How onsets are found on one track. A plain aggregate, so it can be saved.
struct OnsetSettings
{
    // 0 keeps only the clearest hits, 1 nearly every rise in level.
    float sensitivity = 0.5f;

    // A second onset closer than this to the previous one is a double trigger,
    // and dropped.
    double minIntervalSeconds = 0.025;

    // The spectral flux analysis: window size (a power of two) and the hop
    // between windows, in samples.
    int fftSize = 1024;
    int hopSize = 128;

    // The energy window that places each onset precisely.
    double refineWindowSeconds = 0.001;
};

// The spectral flux of the audio: the summed rise of each bin's log-compressed
// magnitude from one window to the next, half-wave rectified. Value i is for
// the window that ends at sample i * hopSize, the audio counting as silent
// outside its bounds.
Vector<float> getSpectralFlux(Span<const float> audio,
                              const OnsetSettings& settings);

// Where the attack inside the range starts: the first sample, after the
// quietest point before the range's energy peak, whose short-window energy
// rises clearly above that quiet level.
FrameCount findAttackStart(Span<const float> audio,
                           FrameRange searchRange,
                           int energyWindowLength);

// Every onset in the audio, sorted by position: spectral flux peaks above an
// adaptive threshold, each placed precisely with findAttackStart.
Vector<Onset> detectOnsets(Span<const float> audio,
                           double sampleRate,
                           const OnsetSettings& settings = {});

// The same, on the channels of a source mixed to mono.
Vector<Onset> detectOnsets(const MS::MSampler::Sample& source,
                           const OnsetSettings& settings = {});

// The channels averaged into one.
Vector<float> mixToMono(const MS::MSampler::Sample& source);
} // namespace EDrums
