#pragma once

#include <EDrums/Project/Project.h>
#include <EDrums/Timeline/Timeline.h>

#include <eacp/UI/UI.h>

namespace EDrums::App
{
using namespace eacp;

// One lane per track, beside its header: the tempo grid behind, then the
// waveform. Drum lanes draw their track through the shared edit, with each
// segment's bounds and fades; guide lanes draw their recording as it is, in a
// colour of their own. Waveforms are built in the background as tracks arrive.
// A click on an empty part of a lane moves the playhead there.
class TrackLanes final : public UI::Component
{
public:
    TrackLanes(const TimeAxis& axisToUse, const LaneLayout& layoutToUse);

    // Keeps the waveforms of tracks already shown, and builds the new ones.
    void setTracks(const Vector<Track>& tracks);
    void setGrid(const Grid& newGrid);
    void setEdit(const EditList& newEdit);

    std::function<void(FrameCount)> onSeek = [](FrameCount) {};

    void paint(UI::Graphics& g) override;
    void mouseDown(const UI::MouseEvent& event) override;
    void mouseDrag(const UI::MouseEvent& event) override;

private:
    struct Lane
    {
        TrackKind kind = TrackKind::Drum;
        SourceAudio audio;
        AsyncPeakBuilder builder;
        PeakCachePtr cache;
        LanePeaks peaks;
    };

    OwningPointer<Lane> takeOrBuildLane(const Track& track);
    Vector<PeakSegment> getSegmentsDrawn(const Lane& lane) const;

    UI::Rect getLaneBounds(int lane) const;
    void paintLane(UI::Graphics& g, Lane& lane, UI::Rect bounds);
    void paintGrid(UI::Graphics& g);
    void paintWaveform(UI::Graphics& g, Lane& lane, UI::Rect bounds);
    void paintSegments(UI::Graphics& g, UI::Rect bounds);
    void paintSegment(UI::Graphics& g, const Segment& segment, UI::Rect bounds);
    void paintFades(UI::Graphics& g, const Segment& segment, UI::Rect bounds);

    const TimeAxis& axis;
    const LaneLayout& layout;

    OwnedVector<Lane> lanes;
    Grid grid {TempoMap(), 48000.0, GridDivision::Beat};
    EditList edit;
};
} // namespace EDrums::App
