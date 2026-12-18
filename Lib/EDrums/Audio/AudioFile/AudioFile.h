#pragma once

#include <EDrums/Core/Core.h>

#include <optional>

namespace EDrums
{
// Decoded source audio: planar float at the file's own rate, immutable once
// loaded. Made through MSampler, so the audio thread may copy and drop it
// freely; it is only ever freed on the message thread.
using SourceAudio = MS::MSampler::SamplePtr;

struct AudioFileFormat
{
    double sampleRate = 0.0;
    int numChannels = 0;
    FrameCount numFrames = 0;
};

// The format of a WAV file, read from its header alone. Empty when the file
// cannot be opened or is not a WAV MakeASound decodes.
std::optional<AudioFileFormat> readWavFormat(const FilePath& file);

// The whole WAV file decoded into memory. Null when the file cannot be opened,
// is not a WAV MakeASound decodes or holds no frames. Allocates: message
// thread only.
SourceAudio loadWav(const FilePath& file);
} // namespace EDrums
