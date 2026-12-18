#include "AsyncStemExporter.h"

#include <atomic>

namespace EDrums
{
// Shared by the exporter and its pool task, so a late callback can tell its
// export was abandoned without touching an exporter that may be gone.
// `stopped` is set, and read before any callback, on the message thread;
// progress comes from the worker threads one call at a time.
struct AsyncStemExporter::Job
{
    std::atomic<bool> stopped {false};
    int lastReportedPercent = -1;
    Vector<StemResult> results;
};

AsyncStemExporter::AsyncStemExporter()
    : AsyncStemExporter(eacp::Threads::ThreadPool::shared())
{
}

AsyncStemExporter::AsyncStemExporter(eacp::Threads::ThreadPool& poolToUse)
    : pool(poolToUse)
    , tasks(poolToUse)
{
}

AsyncStemExporter::~AsyncStemExporter()
{
    cancel();
}

void AsyncStemExporter::start(StemExportRequest request)
{
    cancel();
    job = std::make_shared<Job>();
    startJob(job, std::move(request));
}

void AsyncStemExporter::cancel()
{
    if (job == nullptr)
        return;

    job->stopped = true;
    job = nullptr;
    tasks.cancelPending();
}

void AsyncStemExporter::startJob(const std::shared_ptr<Job>& newJob,
                                 StemExportRequest request)
{
    auto work = [this, newJob, request = std::move(request)]
    {
        auto monitor = StemExportMonitor {
            .onProgress = [this, newJob](double fraction)
            { postProgress(newJob, fraction); },
            .shouldStop = [newJob] { return newJob->stopped.load(); }};

        newJob->results = exportStems(request, monitor, pool);
    };

    tasks.submit(eacp::Threads::PoolTask {.work = std::move(work),
                                          .onMainThread = [this, newJob]
                                          { deliver(newJob); }});
}

void AsyncStemExporter::postProgress(const std::shared_ptr<Job>& progressJob,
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

void AsyncStemExporter::deliver(const std::shared_ptr<Job>& finishedJob)
{
    if (finishedJob->stopped)
        return;

    job = nullptr;
    onFinished(finishedJob->results);
}
} // namespace EDrums
