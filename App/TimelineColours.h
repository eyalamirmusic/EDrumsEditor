#pragma once

#include <EDrums/Project/Track.h>
#include <EDrums/Timing/Grid.h>

#include <eacp/UI/UI.h>

namespace EDrums::App::TimelineColours
{
using eacp::UI::Color;

inline Color getWaveform(TrackKind kind)
{
    return kind == TrackKind::Drum ? Color::fromRGB(0x4FB3E8)
                                   : Color::fromRGB(0xC9A54A);
}

inline Color getLaneBackground(TrackKind kind)
{
    return kind == TrackKind::Drum ? Color::fromRGB(0x1C232B)
                                   : Color::fromRGB(0x26231C);
}

inline Color getSegment()
{
    return Color::fromRGB(0x4FB3E8, 0.10f);
}

inline Color getSelectedSegment()
{
    return Color::fromRGB(0x4FB3E8, 0.22f);
}

inline Color getSegmentEdge()
{
    return Color::fromRGB(0x9FD8F5);
}

inline Color getFade()
{
    return Color::fromRGB(0xF2F2F2, 0.75f);
}

inline Color getGridLine(GridLineKind kind)
{
    switch (kind)
    {
        case GridLineKind::Bar:
            return Color::white(0.30f);
        case GridLineKind::Beat:
            return Color::white(0.14f);
        case GridLineKind::Subdivision:
            break;
    }

    return Color::white(0.06f);
}

inline Color getTimeTick()
{
    return Color::white(0.35f);
}

inline Color getPlayhead()
{
    return Color::fromRGB(0xFF5A4F);
}

inline Color getLaneSeparator()
{
    return Color::black(0.5f);
}

// A colour per track for the hits it triggers, repeating after eight; grey for
// hits placed by hand.
inline Color getTriggerTrack(int track, float alpha = 1.f)
{
    constexpr unsigned palette[] = {0xF2A541,
                                    0x7BD389,
                                    0xE26D8C,
                                    0x9C89F0,
                                    0x5FD4D0,
                                    0xF0E36B,
                                    0xF08A5D,
                                    0x8FB8F0};

    if (track < 0)
        return Color::fromRGB(0xBFBFBF, alpha);

    return Color::fromRGB(palette[track % 8], alpha);
}

inline Color getMarkerStrip()
{
    return Color::black(0.25f);
}

inline Color getSelectedHit()
{
    return Color::white();
}

inline Color getQuantizeMove()
{
    return Color::fromRGB(0x9FD8F5, 0.9f);
}

inline Color getQuantizeWarning()
{
    return Color::fromRGB(0xFF5A4F);
}
} // namespace EDrums::App::TimelineColours
