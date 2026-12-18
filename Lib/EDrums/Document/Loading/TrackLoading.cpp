#include "TrackLoading.h"

namespace EDrums
{
namespace
{
std::string findSampleRateProblem(const FilePath& file,
                                  std::optional<double> documentRate)
{
    auto format = readWavFormat(file);

    if (format
        && matchSampleRate(documentRate, format->sampleRate)
               == SampleRateMatch::Mismatch)
        return describeSampleRateMismatch(
            file.fileName(), format->sampleRate, *documentRate);

    return {};
}

// Why the track was not imported, or nothing when it was.
std::string importTrack(Project& project,
                        const TrackDocument& track,
                        std::optional<double> documentRate,
                        const FilePath& projectFile)
{
    auto file = resolveFileReference(track.file, projectFile);

    if (!file)
        return describeMissingFile(track.file);

    if (auto problem = findSampleRateProblem(*file, documentRate); !problem.empty())
        return problem;

    return project.importWav(*file, track.kind).error;
}

// Where Project put each imported track: drum tracks first, then guides, each
// in import order.
Vector<int> getTrackIndices(const Vector<TrackDocument>& tracks,
                            const Vector<std::string>& importErrors)
{
    auto indices = Vector<int>();

    for (auto index = 0; index < tracks.size(); ++index)
        indices.add(trackNotLoaded);

    auto nextIndex = 0;

    for (auto kind: {TrackKind::Drum, TrackKind::Guide})
        for (auto index = 0; index < tracks.size(); ++index)
            if (tracks[index].kind == kind && importErrors[index].empty())
                indices[index] = nextIndex++;

    return indices;
}

void restoreTrackSettings(Project& project, int index, const TrackDocument& track)
{
    project.setTrackName(index, track.name);
    project.setTrackRole(index, track.role);
    project.setTrackOnsetSettings(index, fromDocument(track.onsets));
    project.setTrackMix(index, fromDocument(track.mix));
}

int remapTrack(int track, Span<const int> trackIndices) noexcept
{
    if (track < 0 || track >= (int) trackIndices.size())
        return trackNotLoaded;

    return trackIndices[(std::size_t) track];
}

Hit remapHit(Hit hit, Span<const int> trackIndices)
{
    auto onsets = Vector<HitOnset>();

    for (auto onset: hit.onsets)
    {
        onset.track = remapTrack(onset.track, trackIndices);

        if (onset.track != trackNotLoaded)
            onsets.add(onset);
    }

    hit.onsets = std::move(onsets);

    if (hit.triggerTrack != Hit::noTrigger)
    {
        auto trigger = remapTrack(hit.triggerTrack, trackIndices);
        hit.triggerTrack = trigger == trackNotLoaded ? Hit::noTrigger : trigger;
    }

    return hit;
}
} // namespace

LoadedTracks loadTracks(const ProjectDocument& document, const FilePath& projectFile)
{
    auto loaded = LoadedTracks();
    auto importErrors = Vector<std::string>();

    for (auto& track: document.tracks)
        importErrors.add(
            importTrack(loaded.project, track, document.sampleRate, projectFile));

    loaded.trackIndices = getTrackIndices(document.tracks, importErrors);

    for (auto index = 0; index < document.tracks.size(); ++index)
    {
        if (!importErrors[index].empty())
            loaded.problems.add(importErrors[index]);
        else
            restoreTrackSettings(
                loaded.project, loaded.trackIndices[index], document.tracks[index]);
    }

    return loaded;
}

Vector<Hit> remapHitTracks(const Vector<Hit>& hits, Span<const int> trackIndices)
{
    return hits.transform([trackIndices](const Hit& hit)
                          { return remapHit(hit, trackIndices); });
}
} // namespace EDrums
