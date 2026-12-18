#pragma once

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
// top; the drag shows live and is handed over as one edit when released. An
// Option-click splits there. Anywhere else a click or drag moves the playhead.
class TrackLanes final : public UI::Component
{
public:
    TrackLanes(const TimeAxis& axisToUse, const LaneLayout& layoutToUse);

    // Keeps the waveforms of tracks already shown, and builds the new ones.
    void setTracks(const Vector<Track>& tracks);
    void setGrid(const Grid& newGrid);

    // The edit to show. A selection the edit no longer has is dropped.
    void setEdit(const EditList& newEdit);

    // The selected segment, or -1.
    int getSelectedSegment() const noexcept { return selectedSegment; }

    std::function<void(FrameCount)> onSeek = [](FrameCount) {};
    std::function<void(FrameCount)> onSplit = [](FrameCount) {};
    std::function<void(const EditList&, const std::string& description)> onEdit =
        [](const EditList&, const std::string&) {};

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
    void paintLane(UI::Graphics& g, Lane& lane, UI::Rect bounds);
    void paintGrid(UI::Graphics& g);
    void paintWaveform(UI::Graphics& g, Lane& lane, UI::Rect bounds);
    void paintSegments(UI::Graphics& g, UI::Rect bounds);
    void paintSegment(UI::Graphics& g,
                      const Segment& segment,
                      bool isSelected,
                      UI::Rect bounds);
    void paintFades(UI::Graphics& g, const Segment& segment, UI::Rect bounds);

    const TimeAxis& axis;
    const LaneLayout& layout;

    OwnedVector<Lane> lanes;
    Grid grid {TempoMap(), 48000.0, GridDivision::Beat};
    EditList edit;

    int selectedSegment = -1;
    std::optional<SegmentDrag> drag;
    std::optional<EditList> preview;
};
} // namespace EDrums::App
