#include "AudioFile.h"

namespace EDrums
{
std::optional<AudioFileFormat> readWavFormat(const FilePath& file)
{
    auto source = MS::Files::FileSource(file);
    auto reader = MS::Files::WavReader();

    if (!source.isOpen() || !reader.open(source))
        return std::nullopt;

    return AudioFileFormat {.sampleRate = reader.sampleRate(),
                            .numChannels = reader.numChannels(),
                            .numFrames = reader.numFrames()};
}

SourceAudio loadWav(const FilePath& file)
{
    auto source = MS::Files::FileSource(file);

    if (!source.isOpen())
        return nullptr;

    return MS::MSampler::loadWav(source);
}
} // namespace EDrums
