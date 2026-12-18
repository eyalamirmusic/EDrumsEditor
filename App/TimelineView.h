#pragma once

#include "TimelineRuler.h"
#include "TrackLanes.h"
#include "TrackList.h"

namespace EDrums::App
{
// A thin line across the ruler and the lanes where playback is.
class TimelinePlayhead final : public UI::Component
{
public:
    static constexpr float width = 2.f;

    void paint(UI::Graphics& g) override;
};

// The arrangement: track headers down the left, each beside its lane, the ruler
// above the lanes and the playhead over both. The wheel or trackpad scrolls
// (sideways through time, up and down through tracks), and with Command held,
// or a pinch, zooms around the pointer. The playhead is followed a page at a
// time while playing.
class TimelineView final : public UI::Component
{
public:
    TimelineView();

    // The tracks to show, how long the timeline runs and at what rate (kept as
    // it was when not positive). Zooms to fit the first time there is anything
    // to show.
    void
        setTracks(const Vector<Track>& tracks, FrameCount length, double sampleRate);
    void setTempoMap(const TempoMap& newTempoMap);
    void setDivision(GridDivision newDivision);

    // The drum group's edit, and how long the timeline runs with it.
    void setEdit(const EditList& edit, FrameCount length);
    int getSelectedSegment() const noexcept { return lanes.getSelectedSegment(); }

    void setPlayhead(FrameCount position, bool isPlaying);

    void zoomIn();
    void zoomOut();
    void zoomToFit();

    std::function<void(FrameCount)> onSeek = [](FrameCount) {};
    std::function<void(FrameCount)> onSplit = [](FrameCount) {};
    std::function<void(const EditList&, const std::string& description)> onEdit =
        [](const EditList&, const std::string&) {};
    std::function<void(int trackIndex, const ChannelSettings&)> onMixChange =
        [](int, const ChannelSettings&) {};

    void paint(UI::Graphics& g) override;
    void resized() override;
    bool mouseWheelMove(const UI::MouseEvent& event) override;
    bool mouseMagnify(const UI::MouseEvent& event) override;
    bool keyDown(const UI::KeyEvent& event) override;

private:
    void updateGrid();
    void viewChanged();
    void layOutHeaders();
    void placePlayhead();
    float toLaneX(float x) const;
    void zoomAround(double factor, float laneX);

    TimeAxis axis;
    LaneLayout layout;
    TempoMap tempoMap;
    GridDivision division = defaultGridDivision;
    double sampleRate = 48000.0;
    FrameCount playhead = 0;

    TimelineRuler ruler {axis};
    UI::Component headers;
    TrackList trackList;
    TrackLanes lanes {axis, layout};
    TimelinePlayhead playheadLine;
};
} // namespace EDrums::App
