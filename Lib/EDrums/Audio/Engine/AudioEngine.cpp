#include "AudioEngine.h"

#include <eacp/Core/Threads/Timer.h>

namespace EDrums
{
struct AudioEngine::Poller
{
    explicit Poller(AudioEngine& engine)
        : timer([&engine] { engine.poll(); }, eacp::Time::MS {pollIntervalMs})
    {
    }

    eacp::Threads::Timer timer;
};

AudioEngine::AudioEngine()
    : poller(makeOwned<Poller>(*this))
{
}

AudioEngine::~AudioEngine()
{
    poller.reset();
    stop();
}

MS::Error AudioEngine::start(int sampleRate)
{
    auto config = devices.getDefaultOutputConfig();
    config.sampleRate = sampleRate;
    config.input.reset();

    return engine.start(config, player);
}

void AudioEngine::stop()
{
    engine.stop();
}

bool AudioEngine::isRunning() const
{
    return engine.isRunning();
}

double AudioEngine::getSampleRate() const noexcept
{
    return engine.getSpec().sampleRate;
}

void AudioEngine::poll()
{
    if (engine.takeRestartRequest())
        engine.restart();

    player.sendPendingCommands();
}
} // namespace EDrums
