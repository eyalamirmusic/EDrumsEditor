#include "AmbientDelay.h"

#include <EDrums/Spectral/Spectral.h>

#include <cmath>

namespace EDrums
{
namespace
{
double getEnergy(Span<const float> audio)
{
    auto energy = 0.0;

    for (auto sample: audio)
        energy += (double) sample * sample;

    return energy;
}
} // namespace

FrameCount estimateAmbientDelay(Span<const Span<const float>> closeMics,
                                Span<const float> ambient,
                                FrameCount maxDelay)
{
    auto maxLag = (int) std::max(maxDelay, FrameCount {0});
    auto combined = Vector<float>(maxLag + 1);
    auto ambientEnergy = getEnergy(ambient);

    for (auto closeMic: closeMics)
    {
        auto norm = std::sqrt(getEnergy(closeMic) * ambientEnergy);

        if (norm <= 0.0)
            continue;

        auto correlation = Spectral::crossCorrelate(closeMic, ambient, maxLag);

        for (auto lag = 0; lag <= maxLag; ++lag)
            combined[lag] += (float) (std::abs(correlation[lag]) / norm);
    }

    return Spectral::getIndexOfLargestMagnitude(combined);
}
} // namespace EDrums
