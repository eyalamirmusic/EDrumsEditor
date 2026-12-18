#pragma once

#include <EDrums/Core/Core.h>

#include <cmath>
#include <numbers>

namespace EDrums::Testing
{
constexpr auto drumSampleRate = 48000.0;

inline int toFrames(double seconds)
{
    return (int) secondsToFrames(seconds, drumSampleRate);
}

// A noise burst starting abruptly at `position` and decaying exponentially,
// like a snare or hat; noise is drawn from `seed`.
inline void addNoiseBurst(Vector<float>& audio,
                          int position,
                          float amplitude,
                          unsigned seed,
                          double decaySeconds = 0.05)
{
    auto random = eacp::Random(seed);
    auto length = std::min(audio.size() - position, toFrames(decaySeconds * 6.0));

    for (auto index = 0; index < length; ++index)
    {
        auto envelope = std::exp(-(double) index / (decaySeconds * drumSampleRate));
        audio[position + index] +=
            amplitude * (float) envelope * random.get(-1.f, 1.f);
    }
}

// A decaying low sine starting at `position` from zero phase, like a kick.
inline void addThump(Vector<float>& audio,
                     int position,
                     float amplitude,
                     double frequency = 60.0,
                     double decaySeconds = 0.08)
{
    auto length = std::min(audio.size() - position, toFrames(decaySeconds * 6.0));

    for (auto index = 0; index < length; ++index)
    {
        auto time = (double) index / drumSampleRate;
        auto envelope = std::exp(-time / decaySeconds);
        audio[position + index] +=
            amplitude
            * (float) (envelope
                       * std::sin(2.0 * std::numbers::pi * frequency * time));
    }
}

// Quiet constant background noise, as a real mic always has.
inline void addNoiseFloor(Vector<float>& audio, float amplitude, unsigned seed)
{
    auto random = eacp::Random(seed);

    for (auto& sample: audio)
        sample += amplitude * random.get(-1.f, 1.f);
}

inline Vector<float> makeSilence(double seconds)
{
    return Vector<float>(toFrames(seconds));
}

// One mono track of the audio, as a loaded source at the drum sample rate.
inline MS::MSampler::SamplePtr makeDrumSource(const Vector<float>& audio)
{
    auto buffer = MS::Buffer(1, audio.size());
    std::ranges::copy(audio, buffer.getChannel(0).begin());
    return MS::MSampler::makeSample(std::move(buffer), drumSampleRate);
}
} // namespace EDrums::Testing
