#include "SampleRate.h"

namespace EDrums
{
SampleRateMatch matchSampleRate(std::optional<double> projectRate,
                                double fileRate) noexcept
{
    if (!projectRate)
        return SampleRateMatch::SetsProjectRate;

    return *projectRate == fileRate ? SampleRateMatch::Matches
                                    : SampleRateMatch::Mismatch;
}

std::string describeSampleRateMismatch(const std::string& fileName,
                                       double fileRate,
                                       double projectRate)
{
    return eacp::Strings::format(
        "{} is {}, but the project runs at {}. Every file in a project must "
        "have the project's sample rate.",
        fileName,
        formatSampleRate(fileRate),
        formatSampleRate(projectRate));
}
} // namespace EDrums
