#include "MultitrackPlayer.h"
#include "../Mixing/SourceRendering.h"

#include <algorithm>

namespace EDrums
{
SharedSourceList makeSharedSourceList(SourceList sources)
{
    return MS::MSampler::makeMessageThreadPtr<const SourceList>(std::move(sources));
}

FrameCount getLongestLength(const SourceList& sources) noexcept
{
    auto longest = FrameCount {0};

    for (auto& source: sources)
        if (source != nullptr)
            longest = std::max(longest, (FrameCount) source->getNumFrames());

    return longest;
}

MultitrackPlayer::MultitrackPlayer()
    : channels(maxChannels)
{
}

void MultitrackPlayer::prepare(const MS::ProcessSpec& spec)
{
    for (auto& channel: channels)
    {
        channel.gain.setSampleRate(spec.sampleRate);
        channel.gain.setRampTime(gainRampSeconds);
    }

    reset();
}

void MultitrackPlayer::reset() noexcept
{
    auto anySoloed = isAnyActiveChannelSoloed();

    for (auto& channel: channels)
        channel.gain.reset(getAudibleGain(channel.settings, anySoloed));
}

void MultitrackPlayer::process(MS::ProcessContext& context) noexcept
{
    render(context.mainOutput());
}

void MultitrackPlayer::render(MS::Buffer& output) noexcept
{
    applyCommands();
    output.clear();

    if (playing)
    {
        renderChannels(output);
        advancePosition(output.getNumSamples());
    }

    publishedPosition.store(position, std::memory_order_relaxed);
    publishedLength.store(length, std::memory_order_relaxed);
    publishedPlaying.store(playing, std::memory_order_relaxed);
}

bool MultitrackPlayer::setSources(SharedSourceList sourcesToUse)
{
    return push(
        {.type = CommandType::SetSources, .sources = std::move(sourcesToUse)});
}

bool MultitrackPlayer::setChannelSettings(int channel,
                                          const ChannelSettings& settings)
{
    if (channel < 0 || channel >= maxChannels)
        return false;

    return push({.type = CommandType::SetChannelSettings,
                 .channel = channel,
                 .settings = settings});
}

bool MultitrackPlayer::play()
{
    return push({.type = CommandType::Play});
}

bool MultitrackPlayer::stop()
{
    return push({.type = CommandType::Stop});
}

bool MultitrackPlayer::setPosition(FrameCount newPosition)
{
    return push({.type = CommandType::SetPosition,
                 .position = std::max(newPosition, FrameCount {0})});
}

bool MultitrackPlayer::isPlaying() const noexcept
{
    return publishedPlaying.load(std::memory_order_relaxed);
}

FrameCount MultitrackPlayer::getPosition() const noexcept
{
    return publishedPosition.load(std::memory_order_relaxed);
}

FrameCount MultitrackPlayer::getLength() const noexcept
{
    return publishedLength.load(std::memory_order_relaxed);
}

bool MultitrackPlayer::push(Command command)
{
    return commands.push(command);
}

void MultitrackPlayer::applyCommands() noexcept
{
    auto command = Command();

    while (commands.pop(command))
        apply(command);
}

void MultitrackPlayer::apply(Command& command) noexcept
{
    switch (command.type)
    {
        case CommandType::SetSources:
            sources = std::move(command.sources);
            length = sources != nullptr ? getLongestLength(*sources) : 0;
            break;

        case CommandType::SetChannelSettings:
            channels[command.channel].settings = command.settings;
            break;

        case CommandType::Play:
            startPlaying();
            break;

        case CommandType::Stop:
            playing = false;
            break;

        case CommandType::SetPosition:
            position = command.position;
            break;
    }
}

void MultitrackPlayer::startPlaying() noexcept
{
    if (position >= length)
        position = 0;

    playing = length > 0;
}

int MultitrackPlayer::getNumActiveChannels() const noexcept
{
    if (sources == nullptr)
        return 0;

    return std::min(sources->size(), maxChannels);
}

bool MultitrackPlayer::isAnyActiveChannelSoloed() const noexcept
{
    for (auto index = 0; index < getNumActiveChannels(); ++index)
        if (channels[index].settings.soloed)
            return true;

    return false;
}

void MultitrackPlayer::renderChannels(MS::Buffer& output) noexcept
{
    auto anySoloed = isAnyActiveChannelSoloed();

    for (auto index = 0; index < getNumActiveChannels(); ++index)
    {
        auto& source = (*sources)[index];
        auto& channel = channels[index];

        channel.gain.setTarget(getAudibleGain(channel.settings, anySoloed));

        if (source != nullptr)
            addSourceToOutput(source->getAudio(), position, output, channel.gain);
    }
}

void MultitrackPlayer::advancePosition(int numFrames) noexcept
{
    position += numFrames;

    if (position >= length)
    {
        position = length;
        playing = false;
    }
}
} // namespace EDrums
