#include "EditRendering.h"

#include <algorithm>

namespace EDrums
{
namespace
{
// How many frames a segment reads at a time, into scratch space on the stack.
constexpr auto readChunkSize = 256;

void addChunk(const Segment& segment,
              SourceReader& reader,
              int channel,
              FrameCount timelineStart,
              Span<float> output) noexcept
{
    auto scratch = Array<float, readChunkSize>();
    auto source = Span<float>(scratch.data(), output.size());

    reader.read(channel, segment.getSourceFrameAt(timelineStart), source);

    for (auto frame = 0; frame < output.size(); ++frame)
        output[frame] += source[frame] * segment.getGainAt(timelineStart + frame);
}

void addSegment(const Segment& segment,
                SourceReader& reader,
                int channel,
                FrameCount timelineStart,
                Span<float> output) noexcept
{
    for (auto done = 0; done < output.size(); done += readChunkSize)
    {
        auto count = std::min(readChunkSize, output.size() - done);
        addChunk(segment,
                 reader,
                 channel,
                 timelineStart + done,
                 output.subspan(done, count));
    }
}
} // namespace

void renderChannel(const EditList& list,
                   SourceReader& reader,
                   int channel,
                   FrameCount timelineStart,
                   Span<float> output) noexcept
{
    std::fill(output.begin(), output.end(), 0.f);

    auto block = FrameRange {.start = timelineStart, .length = output.size()};

    for (auto& segment: list.getSegments())
    {
        if (segment.timelineStart >= block.end())
            break;

        auto region = getIntersection(segment.getTimelineRange(), block);

        if (region.empty())
            continue;

        addSegment(
            segment,
            reader,
            channel,
            region.start,
            output.subspan((int) (region.start - block.start), (int) region.length));
    }
}
} // namespace EDrums
