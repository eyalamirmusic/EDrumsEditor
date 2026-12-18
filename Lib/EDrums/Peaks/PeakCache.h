#pragma once

#include "Peak.h"
#include "PixelColumns.h"
#include "../Audio/AudioFile/AudioFile.h"

#include <memory>

namespace EDrums
{
// One mip level of one channel: bucket i summarises the frames from
// i * framesPerBucket on. Only whole buckets are kept; the frames past the last
// one are read from a finer level or the source itself.
struct PeakLevel
{
    bool operator==(const PeakLevel& other) const = default;

    FrameCount framesPerBucket = 0;
    Vector<PeakBucket> buckets;
};

// The levels of one channel, finest first.
using PeakChannelLevels = Vector<PeakLevel>;

// Multi-resolution min, max and RMS of every channel of one source, for drawing
// its waveform at any zoom. Every query is exact: it reads whole buckets from
// the coarsest level that fits and the ragged edges from finer levels, down to
// the source's own samples when zoomed in past the finest level. Immutable once
// built, so any thread may query it; queries never allocate unless they return
// a Vector.
class PeakCache
{
public:
    PeakCache() = default;
    PeakCache(SourceAudio sourceToUse, Vector<PeakChannelLevels> levelsToUse);

    const SourceAudio& getSource() const noexcept { return source; }
    int getNumChannels() const noexcept { return levels.size(); }
    FrameCount getNumFrames() const noexcept;
    int getNumLevels() const noexcept;
    const PeakLevel& getLevel(int channel, int level) const noexcept;

    // The channel's frames in `range`; frames outside the source add nothing,
    // and a channel the source lacks gives an empty peak.
    Peak getPeak(int channel, FrameRange range) const noexcept;

    // One peak per column, into `peaks`, which holds columns.numPixels.
    void fillColumnPeaks(int channel,
                         const PixelColumns& columns,
                         Span<Peak> peaks) const noexcept;

    Vector<Peak> getColumnPeaks(int channel, const PixelColumns& columns) const;

private:
    Peak summarise(int channel, int level, FrameRange range) const noexcept;
    Peak summariseBuckets(const PeakLevel& level,
                          FrameCount firstBucket,
                          FrameCount endBucket) const noexcept;
    Peak summariseSourceSamples(int channel, FrameRange range) const noexcept;

    SourceAudio source;
    Vector<PeakChannelLevels> levels;
};

// How a finished cache is shared: with the timeline and across threads.
using PeakCachePtr = std::shared_ptr<const PeakCache>;
} // namespace EDrums
