#include "TransportFade.h"

#include <EDrums/Edit/Model/Fades.h>

namespace EDrums
{
void TransportFade::setLength(FrameCount frames) noexcept
{
    length = std::max(frames, FrameCount {0});
    progress = std::min(progress, length);
}

void TransportFade::reset(bool open) noexcept
{
    state = open ? State::Open : State::Silent;
    progress = 0;
}

void TransportFade::fadeIn() noexcept
{
    if (length == 0)
        reset(true);
    else if (state == State::Silent)
        state = State::FadingIn;
    else if (state == State::FadingOut)
        turnAround(State::FadingIn);
}

void TransportFade::fadeOut() noexcept
{
    if (length == 0)
        reset(false);
    else if (state == State::Open)
        state = State::FadingOut;
    else if (state == State::FadingIn)
        turnAround(State::FadingOut);
}

FrameCount TransportFade::getFramesLeft() const noexcept
{
    return isFading() ? length - progress : 0;
}

void TransportFade::fill(Span<float> gains) noexcept
{
    for (auto& gain: gains)
    {
        gain = getGain();
        advance();
    }
}

bool TransportFade::isFading() const noexcept
{
    return state == State::FadingIn || state == State::FadingOut;
}

float TransportFade::getGain() const noexcept
{
    switch (state)
    {
        case State::Silent:
            return 0.f;
        case State::FadingIn:
            return getFadeInGain(progress, length);
        case State::Open:
            return 1.f;
        case State::FadingOut:
            return getFadeOutGain(progress, length);
    }

    return 0.f;
}

void TransportFade::advance() noexcept
{
    if (!isFading() || ++progress < length)
        return;

    state = state == State::FadingIn ? State::Open : State::Silent;
    progress = 0;
}

void TransportFade::turnAround(State newState) noexcept
{
    state = newState;
    progress = length - progress;
}
} // namespace EDrums
