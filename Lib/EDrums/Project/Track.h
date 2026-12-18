#pragma once

#include <EDrums/Audio/Audio.h>
#include <EDrums/Transients/Onsets/OnsetDetection.h>
#include <EDrums/Transients/Roles/DrumRole.h>

#include <string>

namespace EDrums
{
// Drum tracks form the edited group; guide tracks play untouched beside it.
enum class TrackKind
{
    Drum,
    Guide
};

// "Drums" or "Guide", for display.
std::string getKindName(TrackKind kind);

// One imported file. Its source audio is never altered; how it is heard is its
// mix. A drum track's role and onset settings say how its transients are found.
struct Track
{
    std::string name;
    TrackKind kind = TrackKind::Drum;
    FilePath file;
    SourceAudio audio;
    ChannelSettings mix;
    DrumRole role = DrumRole::Other;
    OnsetSettings onsets;
};
} // namespace EDrums
