#include "StemWriting.h"

#include <algorithm>

namespace EDrums
{
namespace
{
constexpr auto blockSize = 4096;

// A stem's temporary file beside its target, removed unless it was moved into
// place.
class PartialStemFile
{
public:
    explicit PartialStemFile(const FilePath& targetToUse)
        : target(targetToUse)
        , path(targetToUse.withSuffix(".part"))
    {
    }

    ~PartialStemFile()
    {
        if (!committed)
            eacp::Files::removeFile(path);
    }

    PartialStemFile(const PartialStemFile&) = delete;
    PartialStemFile& operator=(const PartialStemFile&) = delete;

    bool commit()
    {
        committed = eacp::Files::moveFile(path, target);
        return committed;
    }

    const FilePath target;
    const FilePath path;

private:
    bool committed = false;
};

MS::Files::BitDepth toWriterDepth(StemBitDepth depth) noexcept
{
    return depth == StemBitDepth::Float32 ? MS::Files::BitDepth::float32
                                          : MS::Files::BitDepth::pcm24;
}

MS::Files::WavWriterOptions getWriterOptions(const StemToWrite& stem)
{
    return {.sampleRate = stem.sampleRate,
            .numChannels = stem.audio->getNumChannels(),
            .bitDepth = toWriterDepth(stem.bitDepth)};
}

StemStatus renderBlocks(MS::Files::WavWriter& writer,
                        const StemToWrite& stem,
                        const StemBlockCallback& onBlockWritten)
{
    auto reader = BufferSourceReader(stem.audio->getAudio());
    auto block = MS::Buffer(stem.audio->getNumChannels(), blockSize);
    auto length = stem.edit.getTimelineLength();

    for (auto start = FrameCount(0); start < length; start += blockSize)
    {
        auto count = (int) std::min<FrameCount>(blockSize, length - start);
        auto frames = block.getSubBuffer(0, count);

        for (auto channel = 0; channel < frames.getNumChannels(); ++channel)
            renderChannel(stem.edit, reader, channel, start, frames[channel]);

        frames.applyGain(stem.gain);

        if (!writer.write(frames.getChannelPointers(), count))
            return StemStatus::Failed;

        if (!onBlockWritten(count))
            return StemStatus::Cancelled;
    }

    return StemStatus::Written;
}

StemStatus writeAndCommit(const StemToWrite& stem,
                          const StemBlockCallback& onBlockWritten)
{
    auto partial = PartialStemFile(stem.file);
    auto sink = MS::Files::FileSink(partial.path);
    auto writer = MS::Files::WavWriter();

    if (!writer.open(sink, getWriterOptions(stem)))
        return StemStatus::Failed;

    auto status = renderBlocks(writer, stem, onBlockWritten);

    if (status != StemStatus::Written)
        return status;

    auto complete = writer.finish() && sink.close() && partial.commit();
    return complete ? StemStatus::Written : StemStatus::Failed;
}

std::string describeStatus(StemStatus status, const FilePath& file)
{
    switch (status)
    {
        case StemStatus::Written:
            return {};
        case StemStatus::Cancelled:
            return "The export was cancelled.";
        case StemStatus::Failed:
            break;
    }

    return eacp::Strings::format("{} could not be written.", file.fileName());
}
} // namespace

StemResult makeStemResult(const StemToWrite& stem, StemStatus status)
{
    return {.name = stem.name,
            .file = stem.file,
            .status = status,
            .error = describeStatus(status, stem.file)};
}

StemResult writeStem(const StemToWrite& stem,
                     const StemBlockCallback& onBlockWritten)
{
    return makeStemResult(stem, writeAndCommit(stem, onBlockWritten));
}
} // namespace EDrums
