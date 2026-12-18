#pragma once

#include <EDrums/Groove/Groove.h>
#include <EDrums/Project/Project.h>
#include <EDrums/Timeline/Timeline.h>

#include <eacp/UI/UI.h>

#include <optional>

namespace EDrums::App
{
using namespace eacp;

// One lane per track, beside its header: the tempo grid behind, then the
// waveform. Drum lanes draw their track through the shared edit, with each
// segment's bounds and fades; guide lanes draw their recording as it is, in a
// colour of their own. Waveforms are built in the background as tracks arrive.
//
// On a drum lane a segment is selected by clicking it, moved by dragging its
// body, trimmed by dragging an edge and faded by dragging a handle along the
// top; the drag shows live and is handed over as one edit when released, on
// the grid when snapping. An Option-click splits there. Anywhere else a click
// or drag moves the playhead.
//
// Hits are marked on every drum lane where the edit plays them, in the colour
// of the track that triggers them: a faint line at the cut, a tick at the onset
// (bold on the triggering track's lane) and a handle in the strip along the
// lane's bottom. In that strip a click on nothing adds a hit, a handle is
// selected by clicking it and nudged by dragging it, and a Shift- or
// right-click on a handle makes that lane's track trigger it. A quantize
// preview draws each moving hit's arrow to a ghost tick where it would land;
// quantize's warnings are flagged across the drum lanes.
class TrackLanes final : public UI::Component
{
public:
    TrackLanes(const TimeAxis& axisToUse, const LaneLayout& layoutToUse);

    // Keeps the waveforms of tracks already shown, and builds the new ones.
    void setTracks(const Vector<Track>& tracks);
    void setGrid(const Grid& newGrid);
    void setSnapToGrid(bool shouldSnap);

    // The edit to show. A selection the edit no longer has is dropped.
    void setEdit(const EditList& newEdit);

    // The hits to mark, in the source's frames, and quantize's preview of them
    // and warnings about its result, in the timeline's.
    void setHits(const Vector<Hit>& newHits);
    void setQuantizePreview(const Vector<HitQuantizePreview>& newPreview);
    void setQuantizeWarnings(const Vector<QuantizeWarning>& newWarnings);

    // The selected segment or hit, or -1; at most one of them is selected.
    int getSelectedSegment() const noexcept { return selectedSegment; }
    int getSelectedHit() const noexcept { return selectedHit; }

    std::function<void(FrameCount)> onSeek = [](FrameCount) {};
    std::function<void(FrameCount)> onSplit = [](FrameCount) {};
    std::function<void(const EditList&, const std::string& description)> onEdit =
        [](const EditList&, const std::string&) {};
    std::function<void(FrameCount sourcePosition)> onAddHit = [](FrameCount) {};
    std::function<void(int hit, FrameCount offset)> onNudgeHit = [](int,
                                                                    FrameCount) {};
    std::function<void(int hit, int track)> onSetTriggerTrack = [](int, int) {};

    void paint(UI::Graphics& g) override;
    void mouseDown(const UI::MouseEvent& event) override;
    void mouseDrag(const UI::MouseEvent& event) override;
    void mouseUp(const UI::MouseEvent& event) override;
    void mouseMove(const UI::MouseEvent& event) override;
    void mouseCancel(const UI::MouseEvent& event) override;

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
    const EditList& getShownEdit() const noexcept;

    SegmentHit findSegmentPartAt(UI::Point position) const;
    void select(int segment);
    void finishDrag();

    UI::Rect getLaneBounds(int lane) const;
    void paintLane(UI::Graphics& g, Lane& lane, UI::Rect laneBounds);
    void paintGrid(UI::Graphics& g);
    void paintWaveform(UI::Graphics& g, Lane& lane, UI::Rect laneBounds);
    void paintSegments(UI::Graphics& g, UI::Rect laneBounds);
    void paintSegment(UI::Graphics& g,
                      const Segment& segment,
                      bool isSelected,
                      UI::Rect laneBounds);
    void paintFades(UI::Graphics& g, const Segment& segment, UI::Rect area);

    // A hit's handle being dragged, and how far so far.
    struct HitDrag
    {
        int hit = -1;
        FrameCount pressFrame = 0;
        FrameCount offset = 0;
    };

    void placeMarkers();
    void selectHit(int hit);
    int findMarkerStripAt(UI::Point position) const;
    void pressMarkerStrip(const UI::MouseEvent& event, int lane);
    void finishHitDrag();
    FrameCount getDragOffset(int hit) const noexcept;

    UI::Rect getMarkerStrip(UI::Rect laneBounds) const;
    UI::Rect getDrumLanesBounds() const;
    void paintHits(UI::Graphics& g, int lane, UI::Rect laneBounds);
    void paintQuantizePreview(UI::Graphics& g, int lane, UI::Rect laneBounds);
    void paintQuantizeWarnings(UI::Graphics& g);

    const TimeAxis& axis;
    const LaneLayout& layout;

    OwnedVector<Lane> lanes;
    Grid grid {TempoMap(), 48000.0, GridDivision::Beat};
    bool snapToGrid = false;
    EditList edit;

    int selectedSegment = -1;
    std::optional<SegmentDrag> drag;
    std::optional<EditList> preview;

    Vector<Hit> hits;
    Vector<HitMarker> markers;
    Vector<HitQuantizePreview> quantizePreview;
    Vector<QuantizeWarning> quantizeWarnings;

    int selectedHit = -1;
    std::optional<HitDrag> hitDrag;
};
} // namespace EDrums::App
