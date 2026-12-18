#include "TrackDocument.h"

namespace EDrums
{
MixDocument toDocument(const ChannelSettings& mix) noexcept
{
    return {
        .gainDecibels = mix.gainDecibels, .muted = mix.muted, .soloed = mix.soloed};
}

ChannelSettings fromDocument(const MixDocument& document) noexcept
{
    return {.gainDecibels = document.gainDecibels,
            .muted = document.muted,
            .soloed = document.soloed};
}

OnsetSettingsDocument toDocument(const OnsetSettings& settings) noexcept
{
    return {.sensitivity = settings.sensitivity,
            .minIntervalSeconds = settings.minIntervalSeconds,
            .fftSize = settings.fftSize,
            .hopSize = settings.hopSize,
            .refineWindowSeconds = settings.refineWindowSeconds};
}

OnsetSettings fromDocument(const OnsetSettingsDocument& document) noexcept
{
    return {.sensitivity = document.sensitivity,
            .minIntervalSeconds = document.minIntervalSeconds,
            .fftSize = document.fftSize,
            .hopSize = document.hopSize,
            .refineWindowSeconds = document.refineWindowSeconds};
}

TrackDocument toDocument(const Track& track,
                         DrumRole role,
                         const OnsetSettings& onsets,
                         const FilePath& projectFile)
{
    return {.name = track.name,
            .kind = track.kind,
            .file = makeFileReference(track.file, projectFile),
            .role = role,
            .mix = toDocument(track.mix),
            .onsets = toDocument(onsets)};
}
} // namespace EDrums
