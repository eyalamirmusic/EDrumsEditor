#pragma once

#include "StemExport.h"

namespace EDrums
{
// Exports stems on pool threads, one task per track, so the message thread
// never waits for the disk. Use from the message thread only. The callbacks
// run there too, and never after the export they belong to was cancelled,
// replaced by a newer start() or outlived by the exporter. A cancelled export
// still removes the files it had not finished.
class AsyncStemExporter
{
public:
    AsyncStemExporter();
    explicit AsyncStemExporter(eacp::Threads::ThreadPool& poolToUse);
    ~AsyncStemExporter();

    AsyncStemExporter(const AsyncStemExporter&) = delete;
    AsyncStemExporter& operator=(const AsyncStemExporter&) = delete;

    // Starts an export, abandoning the one in flight.
    void start(StemExportRequest request);
    void cancel();
    bool isExporting() const noexcept { return job != nullptr; }

    // Reported in steps of at least a percent, then once at 1.
    std::function<void(double fraction)> onProgress = [](double) {};

    // One result per exported track, in the order of the request's sources.
    std::function<void(const Vector<StemResult>& results)> onFinished =
        [](const Vector<StemResult>&) {};

private:
    struct Job;

    void startJob(const std::shared_ptr<Job>& newJob, StemExportRequest request);
    void postProgress(const std::shared_ptr<Job>& progressJob, double fraction);
    void deliver(const std::shared_ptr<Job>& finishedJob);

    std::shared_ptr<Job> job;
    eacp::Threads::ThreadPool& pool;
    eacp::Threads::TaskGroup tasks;
};
} // namespace EDrums
