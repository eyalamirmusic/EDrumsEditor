#pragma once

#include "TrackRow.h"

namespace EDrums::App
{
// Every track's row, stacked in track order: drums first, then guides.
class TrackList final : public UI::Component
{
public:
    // Replaces every row with one per track.
    void setTracks(const Vector<Track>& tracks);

    float getPreferredHeight() const;

    std::function<void(int trackIndex, const ChannelSettings&)> onMixChange =
        [](int, const ChannelSettings&) {};

    void resized() override;

private:
    void removeAllRows();
    void addRow(const Track& track, int trackIndex);

    OwnedVector<TrackRow> rows;
};
} // namespace EDrums::App
