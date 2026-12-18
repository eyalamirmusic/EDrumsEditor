#pragma once

#include <EDrums/Export/Export.h>
#include <TestSupport/TestAudio.h>

namespace EDrums::ExportTesting
{
constexpr auto sampleRate = 48000.0;

// A sample that jumps about from frame to frame and stays within full scale,
// so a frame read from the wrong place shows up.
inline float getScatteredSample(int channel, int frame)
{
    auto step = (frame * 7919 + channel * 104729) % 2001;
    return (float) (step - 1000) / 1024.f;
}

inline SourceAudio makeSource(int numChannels, int numFrames)
{
    return MS::MSampler::makeSample(
        Testing::makeBuffer(numChannels, numFrames, getScatteredSample), sampleRate);
}

// An empty folder, removed with everything in it when this goes.
struct TemporaryFolder
{
    TemporaryFolder() { eacp::Files::createDirectories(folder.path()); }

    const FilePath& path() const { return folder.path(); }
    Vector<FilePath> listFiles() const { return eacp::Files::listFiles(path()); }

    eacp::TemporaryFile folder;
};

inline StemSource makeDrum(std::string name, SourceAudio audio)
{
    return {.name = std::move(name), .audio = std::move(audio)};
}

inline StemExportRequest makeRequest(Vector<StemSource> sources,
                                     EditList edit,
                                     const FilePath& folder,
                                     StemBitDepth bitDepth = StemBitDepth::Float32)
{
    return {.sources = std::move(sources),
            .edit = std::move(edit),
            .sampleRate = sampleRate,
            .options = {.folder = folder, .bitDepth = bitDepth}};
}

// The frames of one channel, read straight from the audio.
inline Vector<float> getFrames(const SourceAudio& audio, int channel)
{
    auto data = audio->getChannel(channel);
    auto frames = Vector<float>((int) data.size());
    std::copy(data.begin(), data.end(), frames.begin());
    return frames;
}

// One channel of the whole edit, rendered in one go.
inline Vector<float>
    renderEdit(const EditList& edit, const SourceAudio& audio, int channel)
{
    auto reader = BufferSourceReader(audio->getAudio());
    auto frames = Vector<float>((int) edit.getTimelineLength());
    renderChannel(edit, reader, channel, 0, Span<float>(frames));
    return frames;
}

// The source cut in three, the last part moved later past a gap and the middle
// one faded, so no two parts overlap and the audio stays within full scale.
inline EditList makeEditedList(FrameCount sourceLength)
{
    auto edit = EditList(sourceLength);
    edit.split(sourceLength / 3);
    edit.split(sourceLength * 2 / 3);
    edit.moveSegment(2, 5000);
    edit.setFades(1, 300, 700);
    return edit;
}
} // namespace EDrums::ExportTesting
