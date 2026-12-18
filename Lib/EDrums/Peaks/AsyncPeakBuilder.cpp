#include "AsyncPeakBuilder.h"

#include <atomic>

namespace EDrums
{
// Shared by the builder and its pool task, so a late callback can tell its
// build was abandoned without touching a builder that may be gone. `stopped`
// is set, and read before any callback, on the message thread.
struct AsyncPeakBuilder::Job
{
    std::atomic<bool> stopped {false};
    int lastReportedPercent = -1;
    PeakCachePtr result;
};

AsyncPeakBuilder::AsyncPeakBuilder() = default;

AsyncPeakBuilder::AsyncPeakBuilder(eacp::Threads::ThreadPool& pool)
    : tasks(pool)
{
}

AsyncPeakBuilder::~AsyncPeakBuilder()
{
    cancel();
}

void AsyncPeakBuilder::build(SourceAudio source, const PeakCacheOptions& options)
{
    cancel();
    job = std::make_shared<Job>();
    startJob(job, std::move(source), options);
}

void AsyncPeakBuilder::cancel()
{
    if (job == nullptr)
        return;

    job->stopped = true;
    job = nullptr;
    tasks.cancelPending();
}

void AsyncPeakBuilder::startJob(const std::shared_ptr<Job>& newJob,
                                SourceAudio source,
                                const PeakCacheOptions& options)
{
    auto work = [this, newJob, source = std::move(source), options]
    {
        auto monitor = PeakBuildMonitor {
            .onProgress = [this, newJob](double fraction)
            { postProgress(newJob, fraction); },
            .shouldStop = [newJob] { return newJob->stopped.load(); }};

        if (auto cache = buildPeakCache(source, options, monitor))
            newJob->result = std::make_shared<const PeakCache>(std::move(*cache));
    };

    tasks.submit(eacp::Threads::PoolTask {.work = std::move(work),
                                          .onMainThread = [this, newJob]
                                          { deliver(newJob); }});
}

void AsyncPeakBuilder::postProgress(const std::shared_ptr<Job>& progressJob,
                                    double fraction)
{
    auto percent = (int) (fraction * 100.0);

    if (percent <= progressJob->lastReportedPercent)
        return;

    progressJob->lastReportedPercent = percent;

    eacp::Threads::callAsync(
        [this, progressJob, fraction]
        {
            if (!progressJob->stopped)
                onProgress(fraction);
        });
}

void AsyncPeakBuilder::deliver(const std::shared_ptr<Job>& builtJob)
{
    if (builtJob->stopped || builtJob->result == nullptr)
        return;

    job = nullptr;
    onBuilt(builtJob->result);
}
} // namespace EDrums
