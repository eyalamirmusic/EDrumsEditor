#include "TrackList.h"

namespace EDrums::App
{
void TrackList::setTracks(const Vector<Track>& tracks)
{
    removeAllRows();

    for (auto index = 0; index < tracks.size(); ++index)
        addRow(tracks[index], index);

    resized();
}

void TrackList::setRowHeight(float newHeight)
{
    rowHeight = std::max(newHeight, TrackRow::minHeight);
    resized();
}

float TrackList::getPreferredHeight() const
{
    return (float) rows.size() * rowHeight;
}

void TrackList::resized()
{
    auto area = getLocalBounds();

    for (auto& row: rows)
        row->setBounds(area.removeFromTop(rowHeight));
}

void TrackList::removeAllRows()
{
    for (auto& row: rows)
        removeChildComponent(*row);

    rows.clear();
}

void TrackList::addRow(const Track& track, int trackIndex)
{
    auto& row = rows.createNew(track, trackIndex);

    row.onMixChange = [this, trackIndex](const ChannelSettings& mix)
    { onMixChange(trackIndex, mix); };

    row.onRoleChange = [this, trackIndex](DrumRole role)
    { onRoleChange(trackIndex, role); };

    row.onOnsetSettingsChange = [this, trackIndex](const OnsetSettings& onsets)
    { onOnsetSettingsChange(trackIndex, onsets); };

    addAndMakeVisible(row);
}
} // namespace EDrums::App
