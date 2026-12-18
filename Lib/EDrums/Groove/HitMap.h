#pragma once

#include <EDrums/Transients/Transients.h>

#include <memory>

namespace EDrums
{
// One drum track as the hit map analyses it. A plain aggregate, so it can be
// saved.
struct DrumTrackSettings
{
    DrumRole role = DrumRole::Other;
    OnsetSettings onsets;
};

// The user's change to one detected hit, kept apart from detection so a re-run
// applies it again. A plain aggregate, so it can be saved.
struct HitChange
{
    // Names the hit: the aligned position of its trigger onset when the change
    // was first made.
    FrameCount key = 0;

    bool isRemoved = false;

    // The track chosen to trigger the hit; Hit::noTrigger keeps detection's.
    int triggerTrack = Hit::noTrigger;

    // How far the hit is moved from where its trigger puts it.
    FrameCount nudge = 0;

    bool operator==(const HitChange&) const = default;
};

// The kit's hits as the user sees and edits them: each drum track's role and
// onset settings, what detection found (each track's onsets and delay, grouped
// into hits by the hit settings), and the user's edits on top.
//
// Edits are kept apart from detection, so they survive re-running it, whether
// a whole analysis, one track's onsets or a regroup:
// - A hit added by hand stays where it was placed, even where detection later
//   finds a hit; only nudging or removing it moves it.
// - A change to a detected hit (removed, nudged, trigger track chosen) applies
//   to the detected hit holding an onset, on any track, within the match
//   tolerance of the change's key. A change no hit holds any more is kept, and
//   applies again once a re-run finds its hit; when two match one hit, the
//   earlier-made one wins.
// - A nudge is an offset from where the hit's trigger puts it, so it moves the
//   hit the same after a re-run.
// - A chosen trigger track that no longer hears the hit falls back to
//   detection's choice.
//
// Indices are into getHits() as it is before the call; an index out of range
// leaves the map unchanged. A value type whose copies share what detection
// found, so a copy costs only the edits and suits undo snapshots. Not thread
// safe.
class HitMap
{
public:
    static constexpr double matchToleranceSeconds = 0.001;

    HitMap();
    HitMap(double sampleRateToUse,
           Vector<DrumTrackSettings> tracksToUse,
           const TransientSettings& settingsToUse = {});

    double getSampleRate() const noexcept { return sampleRate; }
    const TransientSettings& getSettings() const noexcept { return settings; }
    const Vector<DrumTrackSettings>& getTracks() const noexcept { return tracks; }
    int getNumTracks() const noexcept { return tracks.size(); }
    FrameCount getPreRoll() const;

    // Each track's onsets and delay as last detected; empty before then.
    const Vector<TrackOnsets>& getTrackOnsets() const noexcept;

    // Every hit, sorted by position: the detected ones with their changes, and
    // those added by hand.
    const Vector<Hit>& getHits() const noexcept;

    const Vector<HitChange>& getChanges() const noexcept { return changes; }
    const Vector<FrameCount>& getAddedHits() const noexcept { return addedHits; }

    // What analyseTransients takes to analyse the tracks: each one's audio, in
    // track order, with its settings. A track without audio gets none.
    Vector<TrackToAnalyse> getTracksToAnalyse(Span<const SourceAudio> audio) const;
    TrackToAnalyse getTrackToAnalyse(int track, SourceAudio audio) const;

    // A whole analysis of getTracksToAnalyse(), regrouped with this map's hit
    // settings. Its tracks' roles become this map's.
    void setAnalysis(const TransientAnalysis& analysis);

    // How a track's onsets are found from now on, such as a new sensitivity.
    // The onsets stay until setTrackOnsets() brings those found with it.
    void setOnsetSettings(int track, const OnsetSettings& onsetSettings);

    // One track's onsets, found again. Its delay stays, and the hits regroup.
    void setTrackOnsets(int track, Vector<Onset> onsets);

    // Regroups the onsets into hits with new settings.
    void setHitSettings(const HitSettings& hitSettings);

    // Restores edits saved with getChanges() and getAddedHits().
    void setEdits(Vector<HitChange> changesToUse, Vector<FrameCount> addedHitsToUse);

    void addHit(FrameCount position);
    void removeHit(int index);

    // Moves the hit and its cut by `offset` frames, never before 0.
    void nudgeHit(int index, FrameCount offset);

    // Places the hit at `track`'s earliest onset in it, dropping its nudge;
    // unchanged when that track heard nothing of the hit, or it was added by
    // hand.
    void setTriggerTrack(int index, int track);

private:
    struct Detection;
    struct EditedHits;

    bool isValidTrack(int track) const noexcept;
    bool isValidHitIndex(int index) const noexcept;
    HitChange& getChangeFor(int index);
    void setDetectedTracks(Vector<TrackOnsets> detectedTracks);
    void applyEdits();

    double sampleRate = 0.0;
    Vector<DrumTrackSettings> tracks;
    TransientSettings settings;

    std::shared_ptr<const Detection> detection;
    Vector<HitChange> changes;
    Vector<FrameCount> addedHits;
    std::shared_ptr<const EditedHits> edited;
};
} // namespace EDrums
