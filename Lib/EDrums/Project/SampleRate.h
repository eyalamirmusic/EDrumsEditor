#pragma once

#include <EDrums/Core/Core.h>

#include <optional>
#include <string>

namespace EDrums
{
// How a file's sample rate relates to the project's. The first file sets the
// project's rate; every later one must match it exactly.
enum class SampleRateMatch
{
    SetsProjectRate,
    Matches,
    Mismatch
};

SampleRateMatch matchSampleRate(std::optional<double> projectRate,
                                double fileRate) noexcept;

// What the user is told when a file is refused for its rate.
std::string describeSampleRateMismatch(const std::string& fileName,
                                       double fileRate,
                                       double projectRate);
} // namespace EDrums
