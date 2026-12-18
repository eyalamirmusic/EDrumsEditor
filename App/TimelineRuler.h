#pragma once

#include <EDrums/Timeline/Timeline.h>

#include <eacp/UI/UI.h>

namespace EDrums::App
{
using namespace eacp;

// The strip above the lanes: bar numbers with bar and beat ticks from the tempo
// grid along the top, and minutes and seconds along the bottom. Clicking or
// dragging on it moves the playhead there.
class TimelineRuler final : public UI::Component
{
public:
    static constexpr float preferredHeight = 40.f;

    explicit TimelineRuler(const TimeAxis& axisToUse);

    void setGrid(const Grid& newGrid);

    std::function<void(FrameCount)> onSeek = [](FrameCount) {};

    void paint(UI::Graphics& g) override;
    void mouseDown(const UI::MouseEvent& event) override;
    void mouseDrag(const UI::MouseEvent& event) override;

private:
    void paintBars(UI::Graphics& g, UI::Rect area);
    void paintTimes(UI::Graphics& g, UI::Rect area);

    const TimeAxis& axis;
    Grid grid {TempoMap(), 48000.0, GridDivision::Beat};
};
} // namespace EDrums::App
