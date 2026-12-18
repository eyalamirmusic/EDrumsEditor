#pragma once

#include <EDrums/Transients/Transients.h>

#include <eacp/Core/Threads/ThreadPool.h>

namespace EDrums
{
// Analyses the drum tracks' transients off the message thread, so a long
// multitrack never blocks it: a whole analysis, or one track's onsets found
// again with new settings. Use from the message thread only. The callbacks run
// there too, and never after the work they belong to was cancelled, replaced or
// outlived by the analyser.
//
// Cancelling stops the tracks not yet started; destroying the analyser waits
// for those already running.
class AsyncTransientAnalyser
{
public:
    AsyncTransientAnalyser();
    explicit AsyncTransientAnalyser(eacp::Threads::ThreadPool& pool);
    ~AsyncTransientAnalyser();

    AsyncTransientAnalyser(const AsyncTransientAnalyser&) = delete;
    AsyncTransientAnalyser& operator=(const AsyncTransientAnalyser&) = delete;

    // Starts a whole analysis, abandoning everything in flight.
    void analyse(Vector<TrackToAnalyse> tracks,
                 const TransientSettings& settings = {});

    // Finds one track's onsets again, abandoning that track's earlier
    // re-detection but not the other tracks'. During a whole analysis the track
    // is replaced in it instead, and the analysis restarts, so its result
    // never holds onsets older than the settings asked for.
    void redetectTrack(int track, TrackToAnalyse trackToAnalyse);

    void cancel();
    bool isAnalysing() const noexcept { return job != nullptr; }
    bool isBusy() const noexcept;

    // The fraction of tracks whose onsets the whole analysis has found,
    // rising, ending at 1.
    std::function<void(double fraction)> onProgress = [](double) {};
    std::function<void(const TransientAnalysis& analysis)> onAnalysed =
        [](const TransientAnalysis&) {};
    std::function<void(int track, const Vector<Onset>& onsets)> onTrackRedetected =
        [](int, const Vector<Onset>&) {};

private:
    struct Job;

    void startAnalysis();
    void postProgress(const std::shared_ptr<Job>& progressJob, double fraction);
    void deliverAnalysis(const std::shared_ptr<Job>& analysedJob);
    void deliverTrack(int track, const std::shared_ptr<Job>& trackJob);
    void stopTrackJobs();

    std::shared_ptr<Job> job;
    Vector<TrackToAnalyse> tracksAnalysed;
    TransientSettings settingsAnalysed;

    Vector<std::shared_ptr<Job>> trackJobs;
    eacp::Threads::TaskGroup tasks;
};
} // namespace EDrums
