#include "HitMap.h"

#include <cstdlib>

namespace EDrums
{
namespace
{
// Where an edited hit comes from: a detected hit, with the change made to it if
// there is one, or a hit added by hand.
struct HitOrigin
{
    int detected = -1;
    int change = -1;
    int added = -1;
};

struct EditedHit
{
    Hit hit;
    HitOrigin origin;
};

bool holdsOnsetNear(const Hit& hit, FrameCount key, FrameCount tolerance)
{
    return hit.onsets.findIf(
               [key, tolerance](const HitOnset& onset)
               { return std::llabs(onset.alignedPosition - key) <= tolerance; })
           != nullptr;
}

int findChange(const Vector<HitChange>& changes,
               const Hit& hit,
               FrameCount tolerance)
{
    for (auto index = 0; index < changes.size(); ++index)
        if (holdsOnsetNear(hit, changes[index].key, tolerance))
            return index;

    return -1;
}

const HitOnset* findEarliestOnset(const Hit& hit, int track)
{
    return hit.onsets.findIf([track](const HitOnset& onset)
                             { return onset.track == track; });
}

void placeHit(Hit& hit, FrameCount position, FrameCount preRoll) noexcept
{
    hit.position = std::max(FrameCount {0}, position);
    hit.cutPoint = getCutPoint(hit.position, preRoll);
}

Hit withChange(Hit hit, const HitChange& change, FrameCount preRoll)
{
    if (auto* trigger = findEarliestOnset(hit, change.triggerTrack))
    {
        hit.triggerTrack = change.triggerTrack;
        hit.position = trigger->alignedPosition;
    }

    placeHit(hit, hit.position + change.nudge, preRoll);
    return hit;
}

Hit makeAddedHit(FrameCount position, FrameCount preRoll)
{
    auto hit = Hit();
    placeHit(hit, position, preRoll);
    return hit;
}

Vector<TrackOnsets> makeEmptyTracks(const Vector<DrumTrackSettings>& tracks)
{
    return EA::Vectors::transform(tracks,
                                  [](const DrumTrackSettings& track)
                                  { return TrackOnsets {.role = track.role}; });
}
} // namespace

struct HitMap::Detection
{
    Vector<TrackOnsets> tracks;
    Vector<Hit> hits;
};

struct HitMap::EditedHits
{
    Vector<Hit> hits;
    Vector<HitOrigin> origins;
};

HitMap::HitMap()
    : HitMap(0.0, {})
{
}

HitMap::HitMap(double sampleRateToUse,
               Vector<DrumTrackSettings> tracksToUse,
               const TransientSettings& settingsToUse)
    : sampleRate(sampleRateToUse)
    , tracks(std::move(tracksToUse))
    , settings(settingsToUse)
{
    setDetectedTracks(makeEmptyTracks(tracks));
}

FrameCount HitMap::getPreRoll() const
{
    return getPreRollFrames(settings.hits, sampleRate);
}

const Vector<TrackOnsets>& HitMap::getTrackOnsets() const noexcept
{
    return detection->tracks;
}

const Vector<Hit>& HitMap::getHits() const noexcept
{
    return edited->hits;
}

Vector<TrackToAnalyse>
    HitMap::getTracksToAnalyse(Span<const SourceAudio> audio) const
{
    auto tracksToAnalyse = Vector<TrackToAnalyse>();

    for (auto index = 0; index < tracks.size(); ++index)
        tracksToAnalyse.add(
            getTrackToAnalyse(index, index < audio.size() ? audio[index] : nullptr));

    return tracksToAnalyse;
}

TrackToAnalyse HitMap::getTrackToAnalyse(int track, SourceAudio audio) const
{
    if (!isValidTrack(track))
        return {};

    return {.audio = std::move(audio),
            .role = tracks[track].role,
            .onsets = tracks[track].onsets};
}

void HitMap::setAnalysis(const TransientAnalysis& analysis)
{
    tracks.resize(analysis.tracks.size());

    for (auto index = 0; index < tracks.size(); ++index)
        tracks[index].role = analysis.tracks[index].role;

    setDetectedTracks(analysis.tracks);
}

void HitMap::setOnsetSettings(int track, const OnsetSettings& onsetSettings)
{
    if (isValidTrack(track))
        tracks[track].onsets = onsetSettings;
}

void HitMap::setTrackOnsets(int track, Vector<Onset> onsets)
{
    if (!isValidTrack(track))
        return;

    auto detectedTracks = detection->tracks;
    detectedTracks[track].onsets = std::move(onsets);
    setDetectedTracks(std::move(detectedTracks));
}

void HitMap::setHitSettings(const HitSettings& hitSettings)
{
    settings.hits = hitSettings;
    setDetectedTracks(detection->tracks);
}

void HitMap::setEdits(Vector<HitChange> changesToUse,
                      Vector<FrameCount> addedHitsToUse)
{
    changes = std::move(changesToUse);
    addedHits = std::move(addedHitsToUse);
    applyEdits();
}

void HitMap::addHit(FrameCount position)
{
    addedHits.add(std::max(FrameCount {0}, position));
    applyEdits();
}

void HitMap::removeHit(int index)
{
    if (!isValidHitIndex(index))
        return;

    if (auto added = edited->origins[index].added; added >= 0)
        addedHits.removeAt(added);
    else
        getChangeFor(index).isRemoved = true;

    applyEdits();
}

void HitMap::nudgeHit(int index, FrameCount offset)
{
    if (!isValidHitIndex(index))
        return;

    auto position = edited->hits[index].position;
    auto applied = std::max(FrameCount {0}, position + offset) - position;

    if (auto added = edited->origins[index].added; added >= 0)
        addedHits[added] += applied;
    else
        getChangeFor(index).nudge += applied;

    applyEdits();
}

void HitMap::setTriggerTrack(int index, int track)
{
    if (!isValidHitIndex(index) || edited->origins[index].added >= 0
        || findEarliestOnset(edited->hits[index], track) == nullptr)
        return;

    auto& change = getChangeFor(index);
    change.triggerTrack = track;
    change.nudge = 0;
    applyEdits();
}

bool HitMap::isValidTrack(int track) const noexcept
{
    return track >= 0 && track < getNumTracks();
}

bool HitMap::isValidHitIndex(int index) const noexcept
{
    return index >= 0 && index < edited->hits.size();
}

HitChange& HitMap::getChangeFor(int index)
{
    auto& origin = edited->origins[index];

    if (origin.change >= 0)
        return changes[origin.change];

    return changes.add({.key = detection->hits[origin.detected].position});
}

void HitMap::setDetectedTracks(Vector<TrackOnsets> detectedTracks)
{
    auto hits = groupIntoHits(detectedTracks, sampleRate, settings.hits);
    detection = std::make_shared<const Detection>(
        Detection {.tracks = std::move(detectedTracks), .hits = std::move(hits)});
    applyEdits();
}

void HitMap::applyEdits()
{
    auto preRoll = getPreRoll();
    auto tolerance = secondsToFrames(matchToleranceSeconds, sampleRate);
    auto& detected = detection->hits;
    auto editedHits = Vector<EditedHit>();

    for (auto index = 0; index < detected.size(); ++index)
    {
        auto change = findChange(changes, detected[index], tolerance);

        if (change < 0)
            editedHits.add({detected[index], {.detected = index}});
        else if (!changes[change].isRemoved)
            editedHits.add({withChange(detected[index], changes[change], preRoll),
                            {.detected = index, .change = change}});
    }

    for (auto index = 0; index < addedHits.size(); ++index)
        editedHits.add({makeAddedHit(addedHits[index], preRoll), {.added = index}});

    editedHits.stableSort([](const EditedHit& a, const EditedHit& b)
                          { return a.hit.position < b.hit.position; });

    auto result = std::make_shared<EditedHits>();

    for (auto& editedHit: editedHits)
    {
        result->hits.add(std::move(editedHit.hit));
        result->origins.add(editedHit.origin);
    }

    edited = std::move(result);
}
} // namespace EDrums
