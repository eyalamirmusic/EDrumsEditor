#include "MultitrackPlayer.h"
#include "../Mixing/SourceRendering.h"

#include <algorithm>

namespace EDrums
{
SharedSourceList makeSharedSourceList(SourceList sources)
{
    return MS::MSampler::makeMessageThreadPtr<const SourceList>(std::move(sources));
}

SharedEditList makeSharedEditList(EditList list)
{
    return MS::MSampler::makeMessageThreadPtr<const EditList>(std::move(list));
}

FrameCount getLongestLength(const SourceList& sources) noexcept
{
    return getPlaybackLength(sources, nullptr);
}

FrameCount getPlaybackLength(const SourceList& sources,
                             const EditList* edit) noexcept
{
    auto longest = FrameCount {0};

    for (auto& source: sources)
    {
        if (source.audio == nullptr)
            continue;

        auto playsEdit = source.followsEdit && edit != nullptr;
        auto sourceLength = playsEdit ? edit->getTimelineLength()
                                      : (FrameCount) source.audio->getNumFrames();
        longest = std::max(longest, sourceLength);
    }

    return longest;
}

MultitrackPlayer::MultitrackPlayer()
    : channelGains(maxChannels)
{
}

void MultitrackPlayer::prepare(const MS::ProcessSpec& spec)
{
    for (auto& gain: channelGains)
    {
        gain.setSampleRate(spec.sampleRate);
        gain.setRampTime(gainRampSeconds);
    }

    fade.setLength(secondsToFrames(transportFadeSeconds, spec.sampleRate));
    editCrossfade.setLength(secondsToFrames(editCrossfadeSeconds, spec.sampleRate));
    reset();
}

void MultitrackPlayer::reset() noexcept
{
    auto anySoloed = isAnyActiveChannelSoloed();

    for (auto index = 0; index < maxChannels; ++index)
        channelGains[index].reset(
            getAudibleGain(getChannelSettings(index), anySoloed));

    fade.reset(playing);
    endEditCrossfade();
}

void MultitrackPlayer::process(MS::ProcessContext& context) noexcept
{
    render(context.mainOutput());
}

void MultitrackPlayer::render(MS::Buffer& output) noexcept
{
    applyCommands();
    output.clear();
    finishFadeOut();

    for (auto done = 0; playing && done < output.getNumSamples();)
    {
        auto numFrames = getFramesToRender(output.getNumSamples() - done);

        renderFrames(output, done, numFrames);
        advancePosition(numFrames);
        finishFadeOut();
        done += numFrames;
    }

    publishedPosition.store(positionAfterFade.value_or(position),
                            std::memory_order_relaxed);
    publishedLength.store(length, std::memory_order_relaxed);
    publishedPlaying.store(playing, std::memory_order_relaxed);
}

void MultitrackPlayer::setSources(SharedSourceList sourcesToUse)
{
    push({.type = CommandType::SetSources, .sources = std::move(sourcesToUse)});
}

void MultitrackPlayer::setEditList(SharedEditList editListToUse)
{
    push({.type = CommandType::SetEditList, .editList = std::move(editListToUse)});
}

void MultitrackPlayer::setChannelSettings(int channel,
                                          const ChannelSettings& settings) noexcept
{
    if (channel >= 0 && channel < maxChannels)
        channelSettings[channel].store(settings, std::memory_order_relaxed);
}

void MultitrackPlayer::play()
{
    push({.type = CommandType::Play});
}

void MultitrackPlayer::stop()
{
    push({.type = CommandType::Stop});
}

void MultitrackPlayer::setPosition(FrameCount newPosition)
{
    push({.type = CommandType::SetPosition,
          .position = std::max(newPosition, FrameCount {0})});
}

void MultitrackPlayer::sendPendingCommands()
{
    auto numSent = 0;

    while (numSent < pendingCommands.size()
           && commands.push(pendingCommands[numSent]))
        ++numSent;

    pendingCommands.removeRange(0, numSent);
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

void MultitrackPlayer::push(const Command& command)
{
    sendPendingCommands();

    if (!pendingCommands.empty() || !commands.push(command))
        addPending(command);
}

void MultitrackPlayer::addPending(const Command& command)
{
    pendingCommands.removeIndexesMatching([&](const Command& waiting)
                                          { return isSameKind(waiting, command); });
    pendingCommands.create(command);
}

bool MultitrackPlayer::isSameKind(const Command& a, const Command& b) noexcept
{
    auto isTransport = [](const Command& command)
    {
        return command.type == CommandType::Play
               || command.type == CommandType::Stop;
    };

    return a.type == b.type || (isTransport(a) && isTransport(b));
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
            updateLength();
            break;

        case CommandType::SetEditList:
            changeEditList(std::move(command.editList));
            break;

        case CommandType::Play:
            if (playing)
                resumePlaying();
            else
                startPlaying();
            break;

        case CommandType::Stop:
            requestStop();
            break;

        case CommandType::SetPosition:
            requestPosition(command.position);
            break;
    }
}

void MultitrackPlayer::changeEditList(SharedEditList newList) noexcept
{
    if (playing && editList != nullptr && newList != nullptr)
    {
        previousEditList = std::move(editList);
        editCrossfade.start();
    }
    else
    {
        endEditCrossfade();
    }

    editList = std::move(newList);
    updateLength();
}

void MultitrackPlayer::updateLength() noexcept
{
    length = sources != nullptr ? getPlaybackLength(*sources, editList.get()) : 0;
}

void MultitrackPlayer::startPlaying() noexcept
{
    if (position >= length)
        position = 0;

    playing = length > 0;
    fade.reset(false);
    fade.fadeIn();
}

void MultitrackPlayer::resumePlaying() noexcept
{
    stopAfterFade = false;

    if (!positionAfterFade)
        fade.fadeIn();
}

void MultitrackPlayer::requestStop() noexcept
{
    if (!playing)
        return;

    stopAfterFade = true;
    fade.fadeOut();
}

void MultitrackPlayer::requestPosition(FrameCount newPosition) noexcept
{
    if (!playing)
    {
        position = newPosition;
        return;
    }

    positionAfterFade = newPosition;
    fade.fadeOut();
}

void MultitrackPlayer::finishFadeOut() noexcept
{
    if (!playing || !fade.isSilent())
        return;

    if (stopAfterFade)
    {
        stopNow();
        return;
    }

    position = positionAfterFade.value_or(position);
    positionAfterFade.reset();

    if (position >= length)
        stopNow();
    else
        fade.fadeIn();
}

void MultitrackPlayer::stopNow() noexcept
{
    position = positionAfterFade.value_or(position);
    positionAfterFade.reset();
    playing = false;
    stopAfterFade = false;
    fade.reset(false);
    endEditCrossfade();
}

void MultitrackPlayer::endEditCrossfade() noexcept
{
    editCrossfade.finish();
    previousEditList.reset();
}

int MultitrackPlayer::getFramesToRender(int framesLeftInBlock) const noexcept
{
    auto numFrames = std::min(framesLeftInBlock, renderChunkSize);
    auto framesLeftInFade = fade.getFramesLeft();

    if (framesLeftInFade > 0)
        numFrames = (int) std::min((FrameCount) numFrames, framesLeftInFade);

    return numFrames;
}

void MultitrackPlayer::renderFrames(MS::Buffer& output,
                                    int offset,
                                    int numFrames) noexcept
{
    auto envelope = Span<float>(fadeGains).first(numFrames);
    auto gains = Span<float>(sourceGains).first(numFrames);
    auto anySoloed = isAnyActiveChannelSoloed();

    fade.fill(envelope);
    editCrossfade.fill(Span<float>(editWeights).first(numFrames));

    for (auto index = 0; index < getNumActiveChannels(); ++index)
    {
        auto& source = (*sources)[index];
        auto& gain = channelGains[index];

        gain.setTarget(getAudibleGain(getChannelSettings(index), anySoloed));

        if (source.audio == nullptr || isSilent(gain))
            continue;

        fillGains(gain, envelope, gains);
        renderSource(source, gains, output, offset);
    }

    if (!editCrossfade.isActive())
        previousEditList.reset();
}

void MultitrackPlayer::renderSource(const PlayerSource& source,
                                    Span<const float> gains,
                                    MS::Buffer& output,
                                    int offset) noexcept
{
    auto& audio = source.audio->getAudio();
    auto reader = BufferSourceReader(audio);
    auto destination = Span<float>(sourceAudio).first(gains.size());

    for (auto channel = 0; channel < output.getNumChannels(); ++channel)
    {
        auto sourceChannel = getSourceChannelFor(channel, audio.getNumChannels());

        if (sourceChannel < 0)
            continue;

        readSource(source, reader, sourceChannel, destination);
        addWithGains(destination,
                     gains,
                     output.getChannel(channel).subspan(offset, gains.size()));
    }
}

void MultitrackPlayer::readSource(const PlayerSource& source,
                                  SourceReader& reader,
                                  int channel,
                                  Span<float> destination) noexcept
{
    if (!source.followsEdit || editList == nullptr)
    {
        reader.read(channel, position, destination);
        return;
    }

    renderChannel(*editList, reader, channel, position, destination);

    if (previousEditList == nullptr)
        return;

    auto numFrames = destination.size();
    auto previous = Span<float>(previousEditAudio).first(numFrames);

    renderChannel(*previousEditList, reader, channel, position, previous);
    crossfadeInto(previous, Span<float>(editWeights).first(numFrames), destination);
}

void MultitrackPlayer::advancePosition(int numFrames) noexcept
{
    position += numFrames;

    if (position >= length)
    {
        position = length;
        stopNow();
    }
}

ChannelSettings MultitrackPlayer::getChannelSettings(int channel) const noexcept
{
    return channelSettings[channel].load(std::memory_order_relaxed);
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
        if (getChannelSettings(index).soloed)
            return true;

    return false;
}
} // namespace EDrums
