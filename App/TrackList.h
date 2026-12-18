#pragma once

#include "TrackRow.h"

namespace EDrums::App
{
// Every track's header, stacked in track order at one height: drums first, then
// guides.
class TrackList final : public UI::Component
{
public:
    // Replaces every row with one per track.
    void setTracks(const Vector<Track>& tracks);

    void setRowHeight(float newHeight);
    float getPreferredHeight() const;

    std::function<void(int trackIndex, const ChannelSettings&)> onMixChange =
        [](int, const ChannelSettings&) {};
    std::function<void(int trackIndex, DrumRole)> onRoleChange = [](int,
                                                                    DrumRole) {};
    std::function<void(int trackIndex, const OnsetSettings&)> onOnsetSettingsChange =
        [](int, const OnsetSettings&) {};

    void resized() override;

private:
    void removeAllRows();
    void addRow(const Track& track, int trackIndex);

    OwnedVector<TrackRow> rows;
    float rowHeight = TrackRow::minHeight;
};
} // namespace EDrums::App
