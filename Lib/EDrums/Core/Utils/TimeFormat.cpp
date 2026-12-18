#include "TimeFormat.h"

#include <cmath>

namespace EDrums
{
constexpr auto millisecondsPerSecond = 1000;
constexpr auto secondsPerMinute = 60;

std::string formatFramesAsTime(FrameCount frames, double sampleRate)
{
    auto totalMilliseconds =
        sampleRate > 0.0
            ? std::llround((double) frames * millisecondsPerSecond / sampleRate)
            : 0LL;

    auto milliseconds = totalMilliseconds % millisecondsPerSecond;
    auto totalSeconds = totalMilliseconds / millisecondsPerSecond;

    return eacp::Strings::format("{}:{:02}.{:03}",
                                 totalSeconds / secondsPerMinute,
                                 totalSeconds % secondsPerMinute,
                                 milliseconds);
}

std::string formatSampleRate(double sampleRate)
{
    return eacp::Strings::format("{} Hz", MS::roundSampleRate(sampleRate));
}
} // namespace EDrums
