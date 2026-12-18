#include "SourceReader.h"

#include <algorithm>

namespace EDrums
{
void BufferSourceReader::read(int channel,
                              FrameCount sourceStart,
                              Span<float> destination) noexcept
{
    std::fill(destination.begin(), destination.end(), 0.f);

    if (channel < 0 || channel >= audio.getNumChannels())
        return;

    auto requested = FrameRange {.start = sourceStart, .length = destination.size()};
    auto available = makeFrameRange(0, audio.getNumSamples());
    auto readable = getIntersection(requested, available);

    if (readable.empty())
        return;

    auto source = audio.getChannel(channel);

    std::copy_n(source.begin() + readable.start,
                readable.length,
                destination.begin() + (readable.start - sourceStart));
}
} // namespace EDrums
