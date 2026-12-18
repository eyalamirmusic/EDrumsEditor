#pragma once

#include "MultitrackPlayer.h"

namespace EDrums
{
// The MultitrackPlayer on the default output device, following MSampler::Player:
// a DeviceManager, an Engine with no MIDI and the player, plus a message-thread
// timer that grants the Engine's restart requests, so a device that comes back
// in another shape (the OS changed it, or the device was re-opened) is
// re-prepared instead of staying silent. The same timer sends the player's
// commands that waited for room in its queue.
//
// Every member is for the message thread.
class AudioEngine
{
public:
    AudioEngine();
    ~AudioEngine();

    AudioEngine(const AudioEngine&) = delete;
    AudioEngine& operator=(const AudioEngine&) = delete;

    // The default output device, asking it for this rate. Restarts a running
    // stream.
    MS::Error start(int sampleRate);
    void stop();
    bool isRunning() const;

    // The rate the player was prepared for, 0 before the first start.
    double getSampleRate() const noexcept;

    MultitrackPlayer& getPlayer() noexcept { return player; }
    const MultitrackPlayer& getPlayer() const noexcept { return player; }
    MS::DeviceManager& getDevices() noexcept { return devices; }

    static constexpr int pollIntervalMs = 100;

private:
    struct Poller;

    void poll();

    // In this order, so the stream stops (the Engine's destructor) before the
    // player it renders is destroyed, and the poller goes first of all.
    MS::DeviceManager devices;
    MultitrackPlayer player;
    MS::Engine engine {devices};
    OwningPointer<Poller> poller;
};
} // namespace EDrums
