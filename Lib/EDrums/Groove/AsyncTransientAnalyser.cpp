#include "AsyncTransientAnalyser.h"

#include <atomic>

namespace EDrums
{
// Shared by the analyser and its pool task, so a late callback can tell its
// work was abandoned or already delivered without touching an analyser that
// may be gone. `stopped` is set, and read before any callback, on the message
// thread; a task whose job stopped before it started does nothing.
struct AsyncTransientAnalyser::Job
{
    std::atomic<bool> stopped {false};
    double lastReportedFraction = 0.0;
    TransientAnalysis analysis;
    Vector<Onset> onsets;
};

AsyncTransientAnalyser::AsyncTransientAnalyser() = default;

AsyncTransientAnalyser::AsyncTransientAnalyser(eacp::Threads::ThreadPool& pool)
    : tasks(pool)
{
}

AsyncTransientAnalyser::~AsyncTransientAnalyser()
{
    cancel();
}

bool AsyncTransientAnalyser::isBusy() const noexcept
{
    return isAnalysing()
           || trackJobs.findIf([](const std::shared_ptr<Job>& trackJob)
                               { return trackJob != nullptr; })
                  != nullptr;
}

void AsyncTransientAnalyser::analyse(Vector<TrackToAnalyse> tracks,
                                     const TransientSettings& settings)
{
    cancel();
    tracksAnalysed = std::move(tracks);
    settingsAnalysed = settings;
    startAnalysis();
}

void AsyncTransientAnalyser::redetectTrack(int track, TrackToAnalyse trackToAnalyse)
{
    if (track < 0)
        return;

    if (isAnalysing())
    {
        if (track < tracksAnalysed.size())
        {
            tracksAnalysed[track] = std::move(trackToAnalyse);
            job->stopped = true;
            startAnalysis();
        }

        return;
    }

    if (track >= trackJobs.size())
        trackJobs.resize(track + 1);

    if (auto& previous = trackJobs[track])
        previous->stopped = true;

    auto trackJob = std::make_shared<Job>();
    trackJobs[track] = trackJob;

    auto work = [trackJob, trackToAnalyse = std::move(trackToAnalyse)]
    {
        if (!trackJob->stopped && trackToAnalyse.audio != nullptr)
            trackJob->onsets =
                detectOnsets(*trackToAnalyse.audio, trackToAnalyse.onsets);
    };

    tasks.submit(eacp::Threads::PoolTask {.work = std::move(work),
                                          .onMainThread = [this, track, trackJob]
                                          { deliverTrack(track, trackJob); }});
}

void AsyncTransientAnalyser::cancel()
{
    stopTrackJobs();

    if (job != nullptr)
    {
        job->stopped = true;
        job = nullptr;
    }

    tracksAnalysed.clear();
    tasks.cancelPending();
}

void AsyncTransientAnalyser::startAnalysis()
{
    auto newJob = std::make_shared<Job>();
    job = newJob;

    auto work = [this, newJob, tracks = tracksAnalysed, settings = settingsAnalysed]
    {
        auto monitor = TransientAnalysisMonitor {
            .onProgress = [this, newJob](double fraction)
            { postProgress(newJob, fraction); },
            .shouldStop = [newJob] { return newJob->stopped.load(); }};

        newJob->analysis = analyseTransients(tracks, settings, monitor);
    };

    tasks.submit(eacp::Threads::PoolTask {.work = std::move(work),
                                          .onMainThread = [this, newJob]
                                          { deliverAnalysis(newJob); }});
}

void AsyncTransientAnalyser::postProgress(const std::shared_ptr<Job>& progressJob,
                                          double fraction)
{
    eacp::Threads::callAsync(
        [this, progressJob, fraction]
        {
            if (progressJob->stopped
                || fraction <= progressJob->lastReportedFraction)
                return;

            progressJob->lastReportedFraction = fraction;
            onProgress(fraction);
        });
}

void AsyncTransientAnalyser::deliverAnalysis(const std::shared_ptr<Job>& analysedJob)
{
    if (analysedJob->stopped)
        return;

    analysedJob->stopped = true;
    job = nullptr;
    tracksAnalysed.clear();
    onAnalysed(analysedJob->analysis);
}

void AsyncTransientAnalyser::deliverTrack(int track,
                                          const std::shared_ptr<Job>& trackJob)
{
    if (trackJob->stopped)
        return;

    trackJob->stopped = true;
    trackJobs[track] = nullptr;
    onTrackRedetected(track, trackJob->onsets);
}

void AsyncTransientAnalyser::stopTrackJobs()
{
    for (auto& trackJob: trackJobs)
        if (trackJob != nullptr)
            trackJob->stopped = true;

    trackJobs.clear();
}
} // namespace EDrums
