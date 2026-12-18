#include "TransientAnalysis.h"
#include "../Delay/AmbientDelay.h"

#include <atomic>

namespace EDrums
{
namespace
{
double getSampleRate(Span<const TrackToAnalyse> tracks)
{
    for (auto& track: tracks)
        if (track.audio != nullptr)
            return track.audio->getSampleRate();

    return 0.0;
}

template <typename Work>
void runForEachIndex(int count, Work work)
{
    auto group = eacp::Threads::TaskGroup();

    for (auto index = 0; index < count; ++index)
        group.submit([&work, index] { work(index); });

    group.wait();
}

Vector<Span<const float>> getCloseMics(Span<const TrackToAnalyse> tracks,
                                       const Vector<Vector<float>>& monoMixes)
{
    auto closeMics = Vector<Span<const float>>();

    for (auto index = 0; index < tracks.size(); ++index)
        if (isCloseMic(tracks[index].role) && !monoMixes[index].empty())
            closeMics.add(monoMixes[index]);

    return closeMics;
}
} // namespace

TransientAnalysis analyseTransients(Span<const TrackToAnalyse> tracks,
                                    const TransientSettings& settings,
                                    const TransientAnalysisMonitor& monitor)
{
    auto sampleRate = getSampleRate(tracks);
    auto analysis = TransientAnalysis {.tracks = Vector<TrackOnsets>(tracks.size())};
    auto monoMixes = Vector<Vector<float>>(tracks.size());
    auto tracksDone = std::atomic<int>(0);

    runForEachIndex(
        tracks.size(),
        [&](int index)
        {
            auto& track = tracks[index];
            analysis.tracks[index].role = track.role;

            if (track.audio != nullptr && !monitor.shouldStop())
            {
                monoMixes[index] = mixToMono(*track.audio);
                analysis.tracks[index].onsets =
                    detectOnsets(monoMixes[index], sampleRate, track.onsets);
            }

            monitor.onProgress((double) ++tracksDone / (double) tracks.size());
        });

    if (monitor.shouldStop())
        return analysis;

    auto closeMics = getCloseMics(tracks, monoMixes);
    auto maxDelay = secondsToFrames(settings.maxAmbientDelaySeconds, sampleRate);

    runForEachIndex(
        tracks.size(),
        [&](int index)
        {
            if (isAmbient(tracks[index].role) && !monoMixes[index].empty())
                analysis.tracks[index].delay =
                    estimateAmbientDelay(closeMics, monoMixes[index], maxDelay);
        });

    analysis.hits = groupIntoHits(analysis.tracks, sampleRate, settings.hits);
    return analysis;
}
} // namespace EDrums
