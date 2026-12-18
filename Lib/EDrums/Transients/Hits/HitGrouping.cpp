#include "HitGrouping.h"

#include <algorithm>
#include <tuple>

namespace EDrums
{
namespace
{
Vector<HitOnset> getAlignedOnsets(Span<const TrackOnsets> tracks)
{
    auto onsets = Vector<HitOnset>();

    for (auto track = 0; track < tracks.size(); ++track)
        for (auto& onset: tracks[track].onsets)
        {
            auto aligned =
                std::max(FrameCount {0}, onset.position - tracks[track].delay);
            onsets.add({.track = track, .onset = onset, .alignedPosition = aligned});
        }

    onsets.stableSort([](const HitOnset& a, const HitOnset& b)
                      { return a.alignedPosition < b.alignedPosition; });

    return onsets;
}

const HitOnset& chooseTrigger(const Hit& hit,
                              Span<const TrackOnsets> tracks,
                              float confidentStrength)
{
    auto getRank = [&](const HitOnset& candidate)
    {
        auto role = tracks[candidate.track].role;
        auto isConfident = candidate.onset.strength >= confidentStrength;
        auto tier = !isConfident ? 2 : isCloseMic(role) ? 0 : 1;

        return std::tuple(tier, candidate.alignedPosition, getTriggerPriority(role));
    };

    return *std::ranges::min_element(hit.onsets, {}, getRank);
}
} // namespace

FrameCount getPreRollFrames(const HitSettings& settings, double sampleRate)
{
    return std::max(FrameCount {0},
                    secondsToFrames(settings.preRollSeconds, sampleRate));
}

FrameCount getCutPoint(FrameCount position, FrameCount preRoll) noexcept
{
    return std::max(FrameCount {0}, position - preRoll);
}

Vector<Hit> groupIntoHits(Span<const TrackOnsets> tracks,
                          double sampleRate,
                          const HitSettings& settings)
{
    auto window = secondsToFrames(settings.windowSeconds, sampleRate);
    auto preRoll = getPreRollFrames(settings, sampleRate);
    auto hits = Vector<Hit>();

    for (auto& onset: getAlignedOnsets(tracks))
    {
        if (hits.empty()
            || onset.alignedPosition - hits.back().onsets.front().alignedPosition
                   > window)
            hits.create();

        hits.back().onsets.add(onset);
    }

    for (auto& hit: hits)
    {
        auto& trigger = chooseTrigger(hit, tracks, settings.confidentStrength);
        hit.triggerTrack = trigger.track;
        hit.position = trigger.alignedPosition;
        hit.cutPoint = getCutPoint(hit.position, preRoll);
    }

    return hits;
}
} // namespace EDrums
