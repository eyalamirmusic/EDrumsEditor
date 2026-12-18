#pragma once

#include "../Files/FileReference.h"

#include <EDrums/Project/Project.h>
#include <EDrums/Transients/Transients.h>

namespace EDrums
{
struct MixDocument
{
    bool operator==(const MixDocument&) const = default;

    float gainDecibels = 0.f;
    bool muted = false;
    bool soloed = false;

    MIRO_REFLECT(gainDecibels, muted, soloed)
};

MixDocument toDocument(const ChannelSettings& mix) noexcept;
ChannelSettings fromDocument(const MixDocument& document) noexcept;

struct OnsetSettingsDocument
{
    bool operator==(const OnsetSettingsDocument&) const = default;

    float sensitivity = 0.5f;
    double minIntervalSeconds = 0.025;
    int fftSize = 1024;
    int hopSize = 128;
    double refineWindowSeconds = 0.001;

    MIRO_REFLECT(
        sensitivity, minIntervalSeconds, fftSize, hopSize, refineWindowSeconds)
};

OnsetSettingsDocument toDocument(const OnsetSettings& settings) noexcept;
OnsetSettings fromDocument(const OnsetSettingsDocument& document) noexcept;

// One track as saved: the file it plays, never its audio.
struct TrackDocument
{
    bool operator==(const TrackDocument&) const = default;

    std::string name;
    TrackKind kind = TrackKind::Drum;
    FileReference file;
    DrumRole role = DrumRole::Other;
    MixDocument mix;
    OnsetSettingsDocument onsets;

    MIRO_REFLECT(name, kind, file, role, mix, onsets)
};

// The track, with the role and onset settings its analysis uses, for a project
// saved at `projectFile`.
TrackDocument toDocument(const Track& track,
                         DrumRole role,
                         const OnsetSettings& onsets,
                         const FilePath& projectFile);
} // namespace EDrums
