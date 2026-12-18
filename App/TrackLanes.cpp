#include "TrackLanes.h"
#include "TimelineColours.h"

#include <utility>

namespace EDrums::App
{
constexpr auto minGridLineSpacing = 6.f;
constexpr auto waveformPadding = 4.f;
constexpr auto fadeHandleSize = SegmentHitSizes().fadeHandleSize;
constexpr auto pointsPerFadeStep = 3.f;
constexpr auto maxFadeSteps = 64;

TrackLanes::TrackLanes(const TimeAxis& axisToUse, const LaneLayout& layoutToUse)
    : axis(axisToUse)
    , layout(layoutToUse)
{
    setInterceptsMouseClicks(true);
}

void TrackLanes::setTracks(const Vector<Track>& tracks)
{
    auto newLanes = OwnedVector<Lane>();

    for (auto& track: tracks)
        newLanes.add(takeOrBuildLane(track));

    lanes = std::move(newLanes);
    repaint();
}

OwningPointer<TrackLanes::Lane> TrackLanes::takeOrBuildLane(const Track& track)
{
    for (auto& lane: lanes)
        if (lane != nullptr && lane->audio == track.audio)
            return std::move(lane);

    auto lane = makeOwned<Lane>();
    auto& built = *lane;

    built.kind = track.kind;
    built.audio = track.audio;
    built.builder.onBuilt = [this, &built](const PeakCachePtr& cache)
    {
        built.cache = cache;
        repaint();
    };
    built.builder.build(track.audio);

    return lane;
}

void TrackLanes::setGrid(const Grid& newGrid)
{
    grid = newGrid;
    repaint();
}

void TrackLanes::setSnapToGrid(bool shouldSnap)
{
    snapToGrid = shouldSnap;
}

void TrackLanes::setEdit(const EditList& newEdit)
{
    edit = newEdit;

    if (!edit.isValidIndex(selectedSegment))
        selectedSegment = -1;

    placeMarkers();
    repaint();
}

const EditList& TrackLanes::getShownEdit() const noexcept
{
    return preview ? *preview : edit;
}

Vector<PeakSegment> TrackLanes::getSegmentsDrawn(const Lane& lane) const
{
    if (lane.kind == TrackKind::Drum)
        return toPeakSegments(getShownEdit());

    return getWholeSourceSegments(
        lane.audio != nullptr ? (FrameCount) lane.audio->getNumFrames() : 0);
}

UI::Rect TrackLanes::getLaneBounds(int lane) const
{
    auto span = layout.getLane(lane);
    return {0.f, span.top, getWidth(), span.height};
}

void TrackLanes::paint(UI::Graphics& g)
{
    g.fillAll(getHostTheme().get(UI::ThemeKeys::background));

    for (auto index = 0; index < lanes.size(); ++index)
    {
        auto laneBounds = getLaneBounds(index);

        if (laneBounds.intersects(getLocalBounds()))
            paintLane(g, *lanes[index], laneBounds);
    }

    paintGrid(g);

    for (auto index = 0; index < lanes.size(); ++index)
    {
        auto laneBounds = getLaneBounds(index);

        if (!laneBounds.intersects(getLocalBounds()))
            continue;

        paintWaveform(g, *lanes[index], laneBounds);

        if (lanes[index]->kind == TrackKind::Drum)
        {
            paintSegments(g, laneBounds);
            paintHits(g, index, laneBounds);
            paintQuantizePreview(g, index, laneBounds);
        }
    }

    paintQuantizeWarnings(g);
}

void TrackLanes::paintLane(UI::Graphics& g, Lane& lane, UI::Rect laneBounds)
{
    g.setColour(TimelineColours::getLaneBackground(lane.kind));
    g.fillRect(laneBounds);

    g.setColour(TimelineColours::getLaneSeparator());
    g.fillRect(laneBounds.fromBottom(1.f));
}

void TrackLanes::paintGrid(UI::Graphics& g)
{
    auto height =
        std::min(getHeight(), layout.getContentHeight() - layout.getScroll());

    for (auto& line: getVisibleGridLines(grid, axis, minGridLineSpacing))
    {
        g.setColour(TimelineColours::getGridLine(line.line.kind));
        g.fillRect({line.x, 0.f, 1.f, height});
    }
}

void TrackLanes::paintWaveform(UI::Graphics& g, Lane& lane, UI::Rect laneBounds)
{
    auto& peaks =
        lane.peaks.update(lane.cache, getSegmentsDrawn(lane), axis.getColumns());
    auto origin = axis.getColumnsOrigin();
    auto centre = laneBounds.center().y;
    auto halfHeight = laneBounds.h / 2.f - waveformPadding;

    g.setColour(TimelineColours::getWaveform(lane.kind));

    for (auto column = 0; column < peaks.size(); ++column)
    {
        auto& peak = peaks[column];

        if (peak.isEmpty())
            continue;

        auto top = centre - std::min(peak.max, 1.f) * halfHeight;
        auto bottom = centre - std::max(peak.min, -1.f) * halfHeight;

        g.fillRect({origin + (float) column, top, 1.f, std::max(bottom - top, 1.f)});
    }
}

void TrackLanes::paintSegments(UI::Graphics& g, UI::Rect laneBounds)
{
    auto& segments = getShownEdit().getSegments();

    for (auto index = 0; index < segments.size(); ++index)
        paintSegment(g, segments[index], index == selectedSegment, laneBounds);
}

void TrackLanes::paintSegment(UI::Graphics& g,
                              const Segment& segment,
                              bool isSelected,
                              UI::Rect laneBounds)
{
    auto left = axis.frameToX(segment.timelineStart);
    auto right = axis.frameToX(segment.getTimelineEnd());

    if (right < 0.f || left > getWidth())
        return;

    auto area = UI::Rect {left, laneBounds.y, right - left, laneBounds.h - 1.f};

    g.setColour(isSelected ? TimelineColours::getSelectedSegment()
                           : TimelineColours::getSegment());
    g.fillRect(area);

    g.setColour(TimelineColours::getSegmentEdge());
    g.fillRect(area.fromLeft(1.f));
    g.fillRect(area.fromRight(1.f));

    paintFades(g, segment, area);
}

void TrackLanes::paintFades(UI::Graphics& g, const Segment& segment, UI::Rect area)
{
    auto drawCurve = [&](FrameCount start, FrameCount length, auto gainAt)
    {
        auto width = axis.framesToPoints(length);
        auto steps = std::clamp((int) (width / pointsPerFadeStep), 1, maxFadeSteps);
        auto pointAt = [&](int step)
        {
            auto position = length * step / steps;
            auto gain = gainAt(position, length);

            return UI::Point {axis.frameToX(start + position),
                              area.bottom() - gain * area.h};
        };

        for (auto step = 0; step < steps; ++step)
            g.drawLine(pointAt(step), pointAt(step + 1), 1.5f);
    };

    g.setColour(TimelineColours::getFade());

    if (segment.fadeIn > 0)
        drawCurve(segment.timelineStart, segment.fadeIn, getFadeInGain);

    if (segment.fadeOut > 0)
        drawCurve(segment.getTimelineEnd() - segment.fadeOut,
                  segment.fadeOut,
                  getFadeOutGain);

    auto handle = [&](float x)
    {
        g.fillRect(
            {x - fadeHandleSize / 2.f, area.y, fadeHandleSize, fadeHandleSize});
    };

    g.setColour(TimelineColours::getSegmentEdge());
    handle(getFadeInHandleX(segment, axis));
    handle(getFadeOutHandleX(segment, axis));
}

SegmentHit TrackLanes::findSegmentPartAt(UI::Point position) const
{
    auto lane = layout.getLaneAt(position.y);

    if (lane < 0 || lanes[lane]->kind != TrackKind::Drum)
        return {};

    return hitTestSegments(
        edit, axis, position.x, position.y - layout.getLane(lane).top);
}

void TrackLanes::select(int segment)
{
    selectedSegment = segment;
    selectedHit = -1;
    repaint();
}

void TrackLanes::mouseDown(const UI::MouseEvent& event)
{
    if (auto lane = findMarkerStripAt(event.position); lane >= 0)
    {
        pressMarkerStrip(event, lane);
        return;
    }

    auto frame = axis.xToFrame(event.position.x);
    auto hit = findSegmentPartAt(event.position);

    if (hit.isHit() && event.modifiers.alt)
    {
        onSplit(frame);
        return;
    }

    select(hit.segment);

    if (hit.isHit())
        drag = SegmentDrag {.original = edit, .hit = hit, .pressFrame = frame};
    else
        onSeek(frame);
}

void TrackLanes::mouseDrag(const UI::MouseEvent& event)
{
    auto frame = axis.xToFrame(event.position.x);

    if (hitDrag)
    {
        hitDrag->offset = frame - hitDrag->pressFrame;
        repaint();
        return;
    }

    if (!drag)
    {
        onSeek(frame);
        return;
    }

    if (snapToGrid)
        frame = snapDragFrame(*drag, frame, grid);

    preview = applyDrag(*drag, frame);
    selectedSegment = findDraggedSegment(*drag, *preview);
    placeMarkers();
    repaint();
}

void TrackLanes::mouseUp(const UI::MouseEvent& event)
{
    if (hitDrag)
    {
        finishHitDrag();
        return;
    }

    if (drag && (!preview || *preview == drag->original))
        onSeek(axis.xToFrame(event.position.x));

    finishDrag();
}

void TrackLanes::mouseCancel(const UI::MouseEvent&)
{
    drag.reset();
    preview.reset();
    hitDrag.reset();
    placeMarkers();
    repaint();
}

void TrackLanes::finishDrag()
{
    auto finished = std::exchange(drag, std::nullopt);
    auto result = std::exchange(preview, std::nullopt);

    if (finished && result && *result != finished->original)
        onEdit(*result, describeDrag(finished->hit.part));

    placeMarkers();
    repaint();
}

void TrackLanes::mouseMove(const UI::MouseEvent& event)
{
    if (findMarkerStripAt(event.position) >= 0)
    {
        setMouseCursor(Graphics::MouseCursor::Crosshair);
        return;
    }

    switch (findSegmentPartAt(event.position).part)
    {
        case SegmentPart::StartEdge:
        case SegmentPart::EndEdge:
        case SegmentPart::FadeIn:
        case SegmentPart::FadeOut:
            setMouseCursor(Graphics::MouseCursor::ResizeLeftRight);
            break;
        case SegmentPart::Body:
            setMouseCursor(Graphics::MouseCursor::PointingHand);
            break;
        case SegmentPart::None:
            setMouseCursor(Graphics::MouseCursor::Default);
            break;
    }
}
} // namespace EDrums::App
