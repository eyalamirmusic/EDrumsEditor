#pragma once

#include <EDrums/Core/Core.h>

#include <eacp/Core/Utils/TemporaryFile.h>

#include <functional>
#include <stdexcept>

namespace EDrums::Testing
{
using SampleFunction = std::function<float(int channel, int frame)>;

inline MS::Buffer
    makeBuffer(int numChannels, int numFrames, const SampleFunction& sample)
{
    auto buffer = MS::Buffer(numChannels, numFrames);

    for (auto channel = 0; channel < numChannels; ++channel)
        for (auto frame = 0; frame < numFrames; ++frame)
            buffer.getChannel(channel)[(std::size_t) frame] = sample(channel, frame);

    return buffer;
}

inline MS::Buffer makeConstantBuffer(int numChannels, int numFrames, float value)
{
    return makeBuffer(numChannels, numFrames, [value](int, int) { return value; });
}

// A sample unique to its channel and frame, exactly representable as float.
inline float getRampSample(int channel, int frame)
{
    return (float) (channel + 1) * 0.125f + (float) frame / 1024.f;
}

// Writes the audio as a float32 WAV file, so it reads back exactly, into a
// temporary file removed when the returned object goes.
inline eacp::TemporaryFile writeWav(const MS::Buffer& audio, double sampleRate)
{
    auto file = eacp::TemporaryFile(".wav");
    auto sink = MS::Files::FileSink(file.path());
    auto writer = MS::Files::WavWriter();
    auto options =
        MS::Files::WavWriterOptions {.sampleRate = sampleRate,
                                     .numChannels = audio.getNumChannels(),
                                     .bitDepth = MS::Files::BitDepth::float32};

    if (!writer.open(sink, options)
        || !writer.write(audio.getChannelPointers(), audio.getNumSamples())
        || !writer.finish() || !sink.close())
        throw std::runtime_error("Could not write the test WAV file");

    return file;
}

inline eacp::TemporaryFile writeConstantWav(double sampleRate,
                                            int numChannels = 1,
                                            int numFrames = 64,
                                            float value = 0.5f)
{
    return writeWav(makeConstantBuffer(numChannels, numFrames, value), sampleRate);
}
} // namespace EDrums::Testing
