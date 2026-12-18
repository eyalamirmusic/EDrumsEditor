#include "TimelineView.h"
#include "TimelineColours.h"

#include <cmath>

namespace EDrums::App
{
constexpr auto headerWidth = TrackRow::preferredWidth;
constexpr auto zoomStep = 1.5;
constexpr auto wheelZoomSensitivity = 0.01;
constexpr auto pointsPerWheelLine = 40.f;
constexpr auto pointsPerArrowKey = 80.f;

void TimelinePlayhead::paint(UI::Graphics& g)
{
    g.fillAll(TimelineColours::getPlayhead());
}

TimelineView::TimelineView()
{
    ruler.onSeek = [this](FrameCount frame) { onSeek(frame); };
    lanes.onSeek = [this](FrameCount frame) { onSeek(frame); };
    lanes.onSplit = [this](FrameCount frame) { onSplit(frame); };
    lanes.onEdit = [this](const EditList& edit, const std::string& description)
    { onEdit(edit, description); };
    lanes.onAddHit = [this](FrameCount position) { onAddHit(position); };
    lanes.onNudgeHit = [this](int hit, FrameCount offset)
    { onNudgeHit(hit, offset); };
    lanes.onSetTriggerTrack = [this](int hit, int track)
    { onSetTriggerTrack(hit, track); };

    trackList.onMixChange = [this](int trackIndex, const ChannelSettings& mix)
    { onMixChange(trackIndex, mix); };
    trackList.onRoleChange = [this](int trackIndex, DrumRole role)
    { onRoleChange(trackIndex, role); };
    trackList.onOnsetSettingsChange =
        [this](int trackIndex, const OnsetSettings& onsets)
    { onOnsetSettingsChange(trackIndex, onsets); };

    trackList.setRowHeight(layout.getLaneHeight());
    headers.addAndMakeVisible(trackList);

    addChildren({ruler, headers, lanes, playheadLine});
    updateGrid();
}

void TimelineView::setTracks(const Vector<Track>& tracks,
                             FrameCount length,
                             double sampleRateToUse)
{
    auto wasEmpty = axis.getContentLength() == 0;

    if (sampleRateToUse > 0.0)
        sampleRate = sampleRateToUse;

    axis.setContentLength(length);
    layout.setNumLanes(tracks.size());
    trackList.setTracks(tracks);
    lanes.setTracks(tracks);

    if (wasEmpty)
        axis.zoomToFit();

    updateGrid();
    viewChanged();
}

void TimelineView::setTempoMap(const TempoMap& newTempoMap)
{
    tempoMap = newTempoMap;
    updateGrid();
}

void TimelineView::setGridSettings(const GridSettings& newGridSettings)
{
    gridSettings = newGridSettings;
    updateGrid();
}

void TimelineView::setEdit(const EditList& edit, FrameCount length)
{
    lanes.setEdit(edit);
    axis.setContentLength(length);
    viewChanged();
}

void TimelineView::updateGrid()
{
    auto grid = Grid(tempoMap, sampleRate, gridSettings);

    ruler.setGrid(grid);
    lanes.setGrid(grid);
}

void TimelineView::setPlayhead(FrameCount position, bool isPlaying)
{
    if (position == playhead)
        return;

    playhead = position;

    if (isPlaying)
    {
        auto before = axis;
        axis.scrollToShow(playhead);

        if (axis != before)
            viewChanged();
    }

    placePlayhead();
}

void TimelineView::zoomIn()
{
    zoomAround(zoomStep, axis.frameToX(playhead));
}

void TimelineView::zoomOut()
{
    zoomAround(1.0 / zoomStep, axis.frameToX(playhead));
}

void TimelineView::zoomToFit()
{
    axis.zoomToFit();
    viewChanged();
}

void TimelineView::zoomAround(double factor, float laneX)
{
    axis.zoomAround(factor, laneX);
    viewChanged();
}

void TimelineView::viewChanged()
{
    ruler.repaint();
    lanes.repaint();
    layOutHeaders();
    placePlayhead();
}

void TimelineView::paint(UI::Graphics& g)
{
    auto corner = getLocalBounds()
                      .removeFromTop(TimelineRuler::preferredHeight)
                      .removeFromLeft(headerWidth);

    g.setColour(getHostTheme().get(UI::ThemeKeys::panel));
    g.fillRect(corner);
    g.setColour(TimelineColours::getLaneSeparator());
    g.fillRect(corner.fromBottom(1.f));
}

void TimelineView::resized()
{
    auto area = getLocalBounds();
    auto top = area.removeFromTop(TimelineRuler::preferredHeight);
    top.removeFromLeft(headerWidth);

    ruler.setBounds(top);
    headers.setBounds(area.removeFromLeft(headerWidth));
    lanes.setBounds(area);

    axis.setWidth(area.w);
    layout.setViewHeight(area.h);
    viewChanged();
}

void TimelineView::layOutHeaders()
{
    trackList.setBounds(
        {0.f,
         -layout.getScroll(),
         headerWidth,
         std::max(trackList.getPreferredHeight(), headers.getHeight())});
}

void TimelineView::placePlayhead()
{
    auto x = axis.frameToX(playhead);
    auto isInView = x >= 0.f && x <= axis.getWidth();

    playheadLine.setVisible(isInView);
    playheadLine.setBounds(
        {headerWidth + x - TimelinePlayhead::width / 2.f,
         0.f,
         TimelinePlayhead::width,
         std::min(getHeight(),
                  TimelineRuler::preferredHeight + layout.getContentHeight())});
}

float TimelineView::toLaneX(float x) const
{
    return x - headerWidth;
}

bool TimelineView::mouseWheelMove(const UI::MouseEvent& event)
{
    auto delta = event.wheelDelta;

    if (!event.preciseWheel)
        delta = {delta.x * pointsPerWheelLine, delta.y * pointsPerWheelLine};

    if (event.modifiers.command)
    {
        zoomAround(std::exp(delta.y * wheelZoomSensitivity),
                   toLaneX(event.position.x));
        return true;
    }

    if (event.modifiers.shift && delta.x == 0.f)
        delta = {delta.y, 0.f};

    axis.scrollByPoints(-delta.x);
    layout.scrollBy(-delta.y);
    viewChanged();
    return true;
}

bool TimelineView::mouseMagnify(const UI::MouseEvent& event)
{
    zoomAround(event.magnifyScale, toLaneX(event.position.x));
    return true;
}

bool TimelineView::keyDown(const UI::KeyEvent& event)
{
    if (event.modifiers.command)
        return false;

    switch (event.keyCode)
    {
        case UI::KeyCode::Equals:
            zoomIn();
            return true;
        case UI::KeyCode::Minus:
            zoomOut();
            return true;
        case UI::KeyCode::LeftArrow:
            axis.scrollByPoints(-pointsPerArrowKey);
            viewChanged();
            return true;
        case UI::KeyCode::RightArrow:
            axis.scrollByPoints(pointsPerArrowKey);
            viewChanged();
            return true;
        default:
            return false;
    }
}
} // namespace EDrums::App
