#pragma once

#include <EDrums/Peaks/Peaks.h>
#include <TestSupport/TestAudio.h>

namespace EDrums::PeakTesting
{
// A sample that jumps about from frame to frame, so a peak read from the wrong
// frames shows up as a wrong min or max.
inline float getScatteredSample(int channel, int frame)
{
    auto step = (frame * 7919 + channel * 104729) % 2001;
    return (float) (step - 1000) / 1024.f;
}

inline SourceAudio
    makeSource(int numChannels, int numFrames, const Testing::SampleFunction& sample)
{
    return MS::MSampler::makeSample(
        Testing::makeBuffer(numChannels, numFrames, sample), 48000.0);
}

inline SourceAudio makeScatteredSource(int numChannels, int numFrames)
{
    return makeSource(numChannels, numFrames, getScatteredSample);
}

inline PeakCache buildCache(const SourceAudio& source)
{
    return buildPeakCache(source).value();
}

// The peak read one sample at a time, straight from the source.
inline Peak
    getReferencePeak(const SourceAudio& source, int channel, FrameRange range)
{
    auto frames = getIntersection(
        range, makeFrameRange(0, (FrameCount) source->getNumFrames()));
    auto peak = Peak();

    for (auto frame = frames.start; frame < frames.end(); ++frame)
    {
        auto sample = source->getChannel(channel)[(std::size_t) frame];
        peak.add({.min = sample,
                  .max = sample,
                  .sumOfSquares = (double) sample * (double) sample,
                  .numFrames = 1});
    }

    return peak;
}

// Min and max are read, never computed, so they match exactly; the RMS sums
// float energies, so it only matches closely.
inline bool matches(const Peak& actual, const Peak& expected)
{
    return actual.numFrames == expected.numFrames && actual.min == expected.min
           && actual.max == expected.max
           && eacp::Maths::nearlyEqual(actual.getRms(), expected.getRms(), 1e-4f);
}
} // namespace EDrums::PeakTesting
