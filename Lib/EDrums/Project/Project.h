#pragma once

#include "SampleRate.h"
#include "Track.h"

#include <EDrums/Quantize/QuantizeSettings.h>
#include <EDrums/Timing/Grid.h>
#include <EDrums/Transients/Analysis/TransientAnalysis.h>

namespace EDrums
{
// Why a file was not imported, or nothing when it was.
struct ImportResult
{
    bool succeeded() const noexcept { return error.empty(); }

    std::string error;
};

// The tracks of one session and the sample rate they share. Drum tracks come
// first, in import order, then the guide tracks: a track's index is its mixer
// channel. Also the song's timing and the settings transient detection and
// quantize use: everything a project file saves but the edit and the hits.
//
// Message thread only.
class Project
{
public:
    // Reads and decodes the WAV file into a new track, named after the file
    // and with the role guessRoleFromName gives that name. Refused, with the
    // reason, when the file cannot be read or its rate is not the project's.
    // The first file imported sets the project's rate.
    ImportResult importWav(const FilePath& file, TrackKind kind);

    // importWav for each file in turn. The reasons for every refusal, in order.
    Vector<std::string> importWavs(Span<const FilePath> files, TrackKind kind);

    // Unset until the first file is imported.
    std::optional<double> getSampleRate() const noexcept { return sampleRate; }

    const Vector<Track>& getTracks() const noexcept { return tracks; }
    int getNumTracks() const noexcept { return tracks.size(); }
    int getNumTracks(TrackKind kind) const noexcept;
    bool isEmpty() const noexcept { return tracks.empty(); }

    void setTrackMix(int index, const ChannelSettings& mix);
    void setTrackName(int index, std::string name);
    void setTrackRole(int index, DrumRole role);
    void setTrackOnsetSettings(int index, const OnsetSettings& settings);

    // Every track's audio, in track order: the player's channels. Drum tracks
    // follow the edit; guide tracks play as recorded.
    SourceList getSources() const;

    // The longest track as recorded, in frames: of every track, or of one kind.
    FrameCount getLength() const;
    FrameCount getLength(TrackKind kind) const noexcept;

    // The song's tempo and meter, which the grid follows, and the MIDI file it
    // was imported from, if it was. 120 bpm in 4/4 until one is set.
    const TempoMap& getTempoMap() const noexcept { return tempoMap; }
    const std::optional<FilePath>& getTempoMidiFile() const noexcept
    {
        return tempoMidiFile;
    }
    void setTempoMap(TempoMap newTempoMap, std::optional<FilePath> midiFile = {});

    const GridSettings& getGridSettings() const noexcept { return gridSettings; }
    void setGridSettings(const GridSettings& settings);

    // The grid at the project's rate; nothing until there is one.
    std::optional<Grid> getGrid() const;

    const TransientSettings& getTransientSettings() const noexcept
    {
        return transientSettings;
    }
    void setTransientSettings(const TransientSettings& settings);

    // The settings the user chose, or getDefaultQuantizeSettings at the
    // project's rate until they do.
    QuantizeSettings getQuantizeSettings() const noexcept;
    const std::optional<QuantizeSettings>& getChosenQuantizeSettings() const noexcept
    {
        return chosenQuantizeSettings;
    }
    void setQuantizeSettings(const QuantizeSettings& settings);

private:
    int getInsertionIndex(TrackKind kind) const noexcept;
    void addTrack(const Track& track);

    std::optional<double> sampleRate;
    Vector<Track> tracks;
    TempoMap tempoMap;
    std::optional<FilePath> tempoMidiFile;
    GridSettings gridSettings;
    TransientSettings transientSettings;
    std::optional<QuantizeSettings> chosenQuantizeSettings;
};
} // namespace EDrums
