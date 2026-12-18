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
} // namespace EDrums::App::TimelineColours
