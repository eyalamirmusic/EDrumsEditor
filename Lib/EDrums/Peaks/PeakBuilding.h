#pragma once

#include "PeakCache.h"

#include <functional>
#include <optional>

namespace EDrums
{
// The finest level summarises `framesPerBucket` frames per bucket, and each
// coarser one `levelRatio` buckets of the level before it.
struct PeakCacheOptions
{
    int framesPerBucket = 256;
    int levelRatio = 4;
    int numLevels = 4;
};

// Reports a build's progress, 0 to 1, and lets its caller stop it. Both are
// called on the building thread.
struct PeakBuildMonitor
{
    std::function<void(double fraction)> onProgress = [](double) {};
    std::function<bool()> shouldStop = [] { return false; };
};

// Builds every level of every channel on the calling thread, any thread.
// Empty when the monitor stopped it; a null source gives an empty cache.
std::optional<PeakCache> buildPeakCache(SourceAudio source,
                                        const PeakCacheOptions& options = {},
                                        const PeakBuildMonitor& monitor = {});
} // namespace EDrums
