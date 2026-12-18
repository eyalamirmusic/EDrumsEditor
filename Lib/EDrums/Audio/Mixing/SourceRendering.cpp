#include "SourceRendering.h"

namespace EDrums
{
int getSourceChannelFor(int outputChannel, int numSourceChannels) noexcept
{
    if (numSourceChannels == 1)
        return 0;

    return outputChannel < numSourceChannels ? outputChannel : -1;
}

namespace
{
bool hasAudioAt(const MS::Buffer& source, FrameCount frame) noexcept
{
    return frame >= 0 && frame < source.getNumSamples();
}

bool isSilent(const MS::Smoother& gain) noexcept
{
    return !gain.isSmoothing() && gain.getCurrent() == 0.f;
}

void addFrame(const MS::Buffer& source,
              FrameCount sourceFrame,
              MS::Buffer& output,
              int outputFrame,
              float gain) noexcept
{
    for (auto channel = 0; channel < output.getNumChannels(); ++channel)
    {
        auto sourceChannel = getSourceChannelFor(channel, source.getNumChannels());

        if (sourceChannel < 0)
            continue;

        auto sample = source.getChannel(sourceChannel)[(std::size_t) sourceFrame];
        output.getChannel(channel)[(std::size_t) outputFrame] += sample * gain;
    }
}
} // namespace

void addSourceToOutput(const MS::Buffer& source,
                       FrameCount start,
                       MS::Buffer& output,
                       MS::Smoother& gain) noexcept
{
    if (isSilent(gain))
        return;

    for (auto frame = 0; frame < output.getNumSamples(); ++frame)
    {
        auto frameGain = gain.next();
        auto sourceFrame = start + frame;

        if (hasAudioAt(source, sourceFrame))
            addFrame(source, sourceFrame, output, frame, frameGain);
    }
}
} // namespace EDrums
