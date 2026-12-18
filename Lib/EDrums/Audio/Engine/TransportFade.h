#pragma once

#include <EDrums/Core/Core.h>

namespace EDrums
{
// The short fade the transport plays wherever the sound would otherwise start or
// stop abruptly (play, stop, a jump), so none of them clicks. Equal-power, a fixed
// number of frames, sample accurate. Turning around mid-fade carries on from the
// gain already reached.
//
// Audio thread: never allocates, locks or throws.
class TransportFade
{
public:
    // Zero frames makes every fade instant.
    void setLength(FrameCount frames) noexcept;

    // Lands at full gain or at silence, with no fade.
    void reset(bool open) noexcept;

    // Rises from silence, or turns a fade-out back up. Nothing while open.
    void fadeIn() noexcept;

    // Falls to silence. Nothing while silent or already fading out.
    void fadeOut() noexcept;

    // True once a fade-out has finished, or before the first fade-in.
    bool isSilent() const noexcept { return state == State::Silent; }

    // Frames until the fade in progress ends; 0 when there is none.
    FrameCount getFramesLeft() const noexcept;

    // The gains of the next frames, advancing through the fade.
    void fill(Span<float> gains) noexcept;

private:
    enum class State
    {
        Silent,
        FadingIn,
        Open,
        FadingOut
    };

    bool isFading() const noexcept;
    float getGain() const noexcept;
    void advance() noexcept;
    void turnAround(State newState) noexcept;

    State state = State::Silent;
    FrameCount length = 0;
    FrameCount progress = 0;
};
} // namespace EDrums
