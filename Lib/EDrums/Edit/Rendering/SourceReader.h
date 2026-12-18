#pragma once

#include <EDrums/Core/Core.h>

namespace EDrums
{
// Where rendering gets one track's original audio from: audio held in memory
// today, a worker thread's read-ahead later. Called on the audio thread, so
// read() never allocates, locks or throws.
class SourceReader
{
public:
    virtual ~SourceReader() = default;

    // Fills the whole of `destination` with the channel's source frames from
    // `sourceStart` on; silence wherever the source has no audio: before frame
    // 0, past its end, or a channel it does not have.
    virtual void read(int channel,
                      FrameCount sourceStart,
                      Span<float> destination) noexcept = 0;
};

// Reads audio held in memory, such as a SourceAudio's getAudio(). Refers to the
// buffer, which must outlive the reader; making one allocates nothing, so the
// audio thread can make one per block.
class BufferSourceReader final : public SourceReader
{
public:
    explicit BufferSourceReader(const MS::Buffer& audioToUse) noexcept
        : audio(audioToUse)
    {
    }

    void read(int channel,
              FrameCount sourceStart,
              Span<float> destination) noexcept override;

private:
    const MS::Buffer& audio;
};
} // namespace EDrums
