#pragma once

#include <EDrums/Core/Core.h>

#include <optional>

namespace EDrums::App
{
// What the app was asked to open on its command line:
// `EDrumsEditor kick.wav snare.wav --guide click.wav --tempo song.mid`. WAV files
// are drum tracks until `--guide`, and guide tracks after it; `--tempo` names
// the MIDI file to take the tempo map from. Anything else is ignored.
struct LaunchFiles
{
    Vector<FilePath> drums;
    Vector<FilePath> guides;
    std::optional<FilePath> tempoMidi;

    bool isEmpty() const noexcept
    {
        return drums.empty() && guides.empty() && !tempoMidi;
    }
};

// The arguments after the program's own path.
LaunchFiles parseLaunchFiles(const Vector<std::string>& arguments);
} // namespace EDrums::App
