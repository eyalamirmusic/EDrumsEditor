#include "Project.h"

#include <algorithm>

namespace EDrums
{
namespace
{
std::string describeUnreadableFile(const FilePath& file)
{
    return eacp::Strings::format("{} could not be read as a WAV file.",
                                 file.fileName());
}
} // namespace

ImportResult Project::importWav(const FilePath& file, TrackKind kind)
{
    auto format = readWavFormat(file);

    if (!format)
        return {describeUnreadableFile(file)};

    if (matchSampleRate(sampleRate, format->sampleRate) == SampleRateMatch::Mismatch)
        return {describeSampleRateMismatch(
            file.fileName(), format->sampleRate, *sampleRate)};

    auto audio = loadWav(file);

    if (audio == nullptr)
        return {describeUnreadableFile(file)};

    sampleRate = audio->getSampleRate();
    addTrack({.name = file.stem(),
              .kind = kind,
              .file = file,
              .audio = audio,
              .role = guessRoleFromName(file.stem())});

    return {};
}

Vector<std::string> Project::importWavs(Span<const FilePath> files, TrackKind kind)
{
    auto errors = Vector<std::string>();

    for (auto& file: files)
    {
        auto result = importWav(file, kind);

        if (!result.succeeded())
            errors.add(result.error);
    }

    return errors;
}

void Project::setTrackMix(int index, const ChannelSettings& mix)
{
    tracks[index].mix = mix;
}

void Project::setTrackName(int index, std::string name)
{
    tracks[index].name = std::move(name);
}

void Project::setTrackRole(int index, DrumRole role)
{
    tracks[index].role = role;
}

void Project::setTrackOnsetSettings(int index, const OnsetSettings& settings)
{
    tracks[index].onsets = settings;
}

SourceList Project::getSources() const
{
    auto sources = SourceList();

    for (auto& track: tracks)
        sources.add(
            {.audio = track.audio, .followsEdit = track.kind == TrackKind::Drum});

    return sources;
}

FrameCount Project::getLength() const
{
    return getLongestLength(getSources());
}

int Project::getNumTracks(TrackKind kind) const noexcept
{
    auto count = 0;

    for (auto& track: tracks)
        if (track.kind == kind)
            ++count;

    return count;
}

FrameCount Project::getLength(TrackKind kind) const noexcept
{
    auto longest = FrameCount {0};

    for (auto& track: tracks)
        if (track.kind == kind && track.audio != nullptr)
            longest = std::max(longest, (FrameCount) track.audio->getNumFrames());

    return longest;
}

void Project::setTempoMap(TempoMap newTempoMap, std::optional<FilePath> midiFile)
{
    tempoMap = std::move(newTempoMap);
    tempoMidiFile = std::move(midiFile);
}

void Project::setGridSettings(const GridSettings& settings)
{
    gridSettings = settings;
}

std::optional<Grid> Project::getGrid() const
{
    if (!sampleRate)
        return {};

    return Grid(tempoMap, *sampleRate, gridSettings);
}

void Project::setTransientSettings(const TransientSettings& settings)
{
    transientSettings = settings;
}

QuantizeSettings Project::getQuantizeSettings() const noexcept
{
    return chosenQuantizeSettings.value_or(
        getDefaultQuantizeSettings(sampleRate.value_or(0.0)));
}

void Project::setQuantizeSettings(const QuantizeSettings& settings)
{
    chosenQuantizeSettings = settings;
}

int Project::getInsertionIndex(TrackKind kind) const noexcept
{
    if (kind == TrackKind::Guide)
        return tracks.size();

    auto index = 0;

    while (index < tracks.size() && tracks[index].kind == TrackKind::Drum)
        ++index;

    return index;
}

void Project::addTrack(const Track& track)
{
    tracks.insert(getInsertionIndex(track.kind), track);
}
} // namespace EDrums
