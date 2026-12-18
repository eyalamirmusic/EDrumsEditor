#pragma once

#include <EDrums/Session/Session.h>

#include <eacp/UI/UI.h>

namespace EDrums::App
{
using namespace eacp;

// Play/stop and return-to-start, the playhead position against the length, and
// the project's sample rate or what keeps the device from playing at it.
class TransportBar final : public UI::Component
{
public:
    static constexpr float preferredHeight = 40.f;

    explicit TransportBar(Session& sessionToUse);

    // Shows the session's current transport and audio state. Called on a timer.
    void refresh();

    void resized() override;

private:
    std::string describePosition() const;
    std::string describeAudio() const;

    Session& session;

    UI::Button toStart {"|<"};
    UI::Button playStop {"Play"};
    UI::Label position;
    UI::Label audioStatus;
};
} // namespace EDrums::App
