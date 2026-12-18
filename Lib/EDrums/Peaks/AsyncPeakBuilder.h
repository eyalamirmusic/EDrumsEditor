#pragma once

#include "PeakBuilding.h"

#include <eacp/Core/Threads/ThreadPool.h>

namespace EDrums
{
// Builds a source's peak cache on a pool thread, so even long multitrack
// imports never block the message thread. Use from the message thread only.
// The callbacks run there too, and never after the build they belong to was
// cancelled, replaced by a newer build() or outlived by the builder.
class AsyncPeakBuilder
{
public:
    AsyncPeakBuilder();
    explicit AsyncPeakBuilder(eacp::Threads::ThreadPool& pool);
    ~AsyncPeakBuilder();

    AsyncPeakBuilder(const AsyncPeakBuilder&) = delete;
    AsyncPeakBuilder& operator=(const AsyncPeakBuilder&) = delete;

    // Starts a build, abandoning the one in flight.
    void build(SourceAudio source, const PeakCacheOptions& options = {});
    void cancel();
    bool isBuilding() const noexcept { return job != nullptr; }

    // Reported in steps of at least a percent, then once at 1.
    std::function<void(double fraction)> onProgress = [](double) {};
    std::function<void(const PeakCachePtr& cache)> onBuilt =
        [](const PeakCachePtr&) {};

private:
    struct Job;

    void startJob(const std::shared_ptr<Job>& newJob,
                  SourceAudio source,
                  const PeakCacheOptions& options);
    void postProgress(const std::shared_ptr<Job>& progressJob, double fraction);
    void deliver(const std::shared_ptr<Job>& builtJob);

    std::shared_ptr<Job> job;
    eacp::Threads::TaskGroup tasks;
};
} // namespace EDrums
