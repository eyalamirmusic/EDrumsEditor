#include "TimelineColours.h"
#include "TrackLanes.h"

#include <utility>

namespace EDrums::App
{
constexpr auto markerStripHeight = 12.f;
constexpr auto markerWidth = 5.f;
constexpr auto markerTolerance = 5.f;
constexpr auto arrowHeadSize = 4.f;
constexpr auto warningBadgeHeight = 14.f;
constexpr auto warningFontSize = 10.f;

namespace
{
// Whether a hit's lane is the one drawn: hits placed by hand, with no track
// triggering them, belong to every lane.
bool isOnLane(int triggerTrack, int lane) noexcept
{
    return triggerTrack == lane || triggerTrack == Hit::noTrigger;
}

// A lane without the separator along its bottom.
UI::Rect getLaneArea(UI::Rect laneBounds)
{
    return laneBounds.withHeight(laneBounds.h - 1.f);
}

std::string getWarningBadge(QuantizeWarningKind kind)
{
    switch (kind)
    {
        case QuantizeWarningKind::DoubleHit:
            return "Double hit";
        case QuantizeWarningKind::FillTooLong:
            return "Gap";
        case QuantizeWarningKind::HitTooClose:
            return "Too close";
    }

    return {};
}
} // namespace

void TrackLanes::setHits(const Vector<Hit>& newHits)
{
    hits = newHits;

    if (selectedHit >= hits.size())
        selectedHit = -1;

    placeMarkers();
    repaint();
}

void TrackLanes::setQuantizePreview(const Vector<HitQuantizePreview>& newPreview)
{
    quantizePreview = newPreview;
    repaint();
}

void TrackLanes::setQuantizeWarnings(const Vector<QuantizeWarning>& newWarnings)
{
    quantizeWarnings = newWarnings;
    repaint();
}

void TrackLanes::placeMarkers()
{
    markers = placeHitMarkers(hits, getShownEdit());
}

void TrackLanes::selectHit(int hit)
{
    selectedHit = hit;
    selectedSegment = -1;
    repaint();
}

FrameCount TrackLanes::getDragOffset(int hit) const noexcept
{
    return hitDrag && hitDrag->hit == hit ? hitDrag->offset : 0;
}

UI::Rect TrackLanes::getMarkerStrip(UI::Rect laneBounds) const
{
    return getLaneArea(laneBounds).fromBottom(markerStripHeight);
}

int TrackLanes::findMarkerStripAt(UI::Point position) const
{
    auto lane = layout.getLaneAt(position.y);

    if (lane < 0 || lanes[lane]->kind != TrackKind::Drum)
        return -1;

    return getMarkerStrip(getLaneBounds(lane)).contains(position) ? lane : -1;
}

void TrackLanes::pressMarkerStrip(const UI::MouseEvent& event, int lane)
{
    auto hit = findHitMarkerAt(markers, axis, event.position.x, markerTolerance);

    if (hit < 0)
    {
        selectHit(-1);

        if (auto source = findSourceFrame(edit, axis.xToFrame(event.position.x)))
            onAddHit(*source);

        return;
    }

    if (event.modifiers.shift || event.button == Graphics::MouseButton::Right)
    {
        onSetTriggerTrack(hit, lane);
        return;
    }

    selectHit(hit);
    hitDrag = HitDrag {.hit = hit, .pressFrame = axis.xToFrame(event.position.x)};
}

void TrackLanes::finishHitDrag()
{
    auto finished = *std::exchange(hitDrag, std::nullopt);

    if (finished.offset != 0)
        onNudgeHit(finished.hit, finished.offset);

    repaint();
}

void TrackLanes::paintHits(UI::Graphics& g, int lane, UI::Rect laneBounds)
{
    auto strip = getMarkerStrip(laneBounds);
    auto area = getLaneArea(laneBounds);

    g.setColour(TimelineColours::getMarkerStrip());
    g.fillRect(strip);

    for (auto& marker: markers)
    {
        auto offset = getDragOffset(marker.hit);
        auto onsetX = axis.frameToX(marker.onset + offset);

        if (onsetX < -markerWidth || onsetX > getWidth() + markerWidth)
            continue;

        auto isTriggering = isOnLane(marker.triggerTrack, lane);
        auto colour = marker.hit == selectedHit
                          ? TimelineColours::getSelectedHit()
                          : TimelineColours::getTriggerTrack(marker.triggerTrack);

        g.setColour(colour.withAlpha(0.3f));
        g.fillRect({axis.frameToX(marker.cut + offset), area.y, 1.f, area.h});

        g.setColour(colour.withAlpha(isTriggering ? 0.9f : 0.3f));
        g.fillRect({onsetX - 0.5f, area.y, isTriggering ? 2.f : 1.f, area.h});

        g.setColour(colour.withAlpha(isTriggering ? 1.f : 0.45f));
        g.fillRect(
            {onsetX - markerWidth / 2.f, strip.y + 2.f, markerWidth, strip.h - 4.f});
    }
}

void TrackLanes::paintQuantizePreview(UI::Graphics& g, int lane, UI::Rect laneBounds)
{
    auto strip = getMarkerStrip(laneBounds);
    auto area = getLaneArea(laneBounds);
    auto y = strip.y - arrowHeadSize - 2.f;

    for (auto& move: quantizePreview)
    {
        if (move.offset == 0 || move.hit < 0 || move.hit >= hits.size())
            continue;

        if (!isOnLane(hits[move.hit].triggerTrack, lane))
            continue;

        auto from = axis.frameToX(move.onset);
        auto to = axis.frameToX(move.getTarget());

        if (std::max(from, to) < 0.f || std::min(from, to) > getWidth())
            continue;

        auto direction = to > from ? 1.f : -1.f;

        g.setColour(TimelineColours::getQuantizeMove().withAlpha(0.35f));
        g.fillRect({to - 0.5f, area.y, 1.f, area.h});

        g.setColour(TimelineColours::getQuantizeMove());
        g.drawLine({from, y}, {to, y}, 1.5f);
        g.drawLine(
            {to, y}, {to - direction * arrowHeadSize, y - arrowHeadSize}, 1.5f);
        g.drawLine(
            {to, y}, {to - direction * arrowHeadSize, y + arrowHeadSize}, 1.5f);
    }
}

UI::Rect TrackLanes::getDrumLanesBounds() const
{
    auto numDrumLanes = 0;

    while (numDrumLanes < lanes.size()
           && lanes[numDrumLanes]->kind == TrackKind::Drum)
        ++numDrumLanes;

    if (numDrumLanes == 0)
        return {};

    auto top = getLaneBounds(0).y;
    auto bottom = getLaneBounds(numDrumLanes - 1).bottom();

    return {0.f, top, getWidth(), bottom - top};
}

void TrackLanes::paintQuantizeWarnings(UI::Graphics& g)
{
    auto area = getDrumLanesBounds();

    if (area.isEmpty())
        return;

    g.setFontSize(warningFontSize);

    for (auto& warning: quantizeWarnings)
    {
        auto x = axis.frameToX(warning.position);

        if (x < 0.f || x > getWidth())
            continue;

        g.setColour(TimelineColours::getQuantizeWarning());
        g.fillRect({x - 0.5f, area.y, 1.f, area.h});

        auto text = getWarningBadge(warning.kind);
        auto badge = UI::Rect {x + 1.f, area.y, 0.f, warningBadgeHeight};
        badge.w = (float) text.size() * warningFontSize * 0.6f + 6.f;

        g.fillRect(badge);
        g.setColour(UI::Color::white());
        g.drawText(text, {badge.x + 3.f, badge.bottom() - 3.f});
    }
}
} // namespace EDrums::App
