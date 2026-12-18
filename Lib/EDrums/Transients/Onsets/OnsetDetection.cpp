#include "OnsetDetection.h"

#include <EDrums/Spectral/Spectral.h>

#include <algorithm>
#include <cmath>

namespace EDrums
{
namespace
{
// Scales a bin's magnitude before log compression; higher values weigh quiet
// detail more against loud content.
constexpr auto compression = 100.f;

// The adaptive threshold is the flux's mean over this span around each window.
constexpr auto thresholdSecondsBefore = 0.1;
constexpr auto thresholdSecondsAfter = 0.05;

// A peak must be the largest flux within this distance either side.
constexpr auto peakRadiusSeconds = 0.008;

// The fraction of the way from the quiet level to the energy peak where an
// attack starts.
constexpr auto attackThreshold = 0.02;

int toWindows(double seconds, double sampleRate, int hopSize)
{
    return std::max(1, (int) std::lround(seconds * sampleRate / hopSize));
}

// How far above the local mean, as a fraction of the largest flux, a peak must
// rise: 0.5 at sensitivity 0 down to 0.01 at sensitivity 1.
float getThresholdOffset(float sensitivity)
{
    return 0.5f * std::pow(0.02f, std::clamp(sensitivity, 0.f, 1.f));
}

void normalise(Vector<float>& values)
{
    auto largest = std::ranges::max(values);

    if (largest > 0.f)
        for (auto& value: values)
            value /= largest;
}

Vector<double> getPrefixSums(Span<const float> values)
{
    auto sums = Vector<double>(values.size() + 1);

    for (auto index = 0; index < values.size(); ++index)
        sums[index + 1] = sums[index] + values[index];

    return sums;
}

class PeakPicker
{
public:
    PeakPicker(Span<const float> fluxToUse,
               double sampleRate,
               const OnsetSettings& s)
        : flux(fluxToUse)
        , sums(getPrefixSums(flux))
        , before(toWindows(thresholdSecondsBefore, sampleRate, s.hopSize))
        , after(toWindows(thresholdSecondsAfter, sampleRate, s.hopSize))
        , radius(toWindows(peakRadiusSeconds, sampleRate, s.hopSize))
        , offset(getThresholdOffset(s.sensitivity))
    {
    }

    bool isPeak(int index) const
    {
        return isLocalMaximum(index) && flux[index] >= getLocalMean(index) + offset;
    }

private:
    bool isLocalMaximum(int index) const
    {
        auto first = std::max(0, index - radius);
        auto last = std::min(flux.size() - 1, index + radius);

        for (auto other = first; other <= last; ++other)
            if (flux[other] > flux[index]
                || (other < index && flux[other] == flux[index]))
                return false;

        return true;
    }

    float getLocalMean(int index) const
    {
        auto first = std::max(0, index - before);
        auto last = std::min(flux.size(), index + after + 1);
        return (float) ((sums[last] - sums[first]) / (double) (last - first));
    }

    Span<const float> flux;
    Vector<double> sums;
    int before;
    int after;
    int radius;
    float offset;
};

Vector<float>
    getTrailingEnergy(Span<const float> audio, FrameRange range, int windowLength)
{
    auto energy = Vector<float>((int) range.length);
    auto sum = 0.0;

    auto sampleAt = [&](FrameCount position)
    {
        return position >= 0 && position < audio.size() ? audio[(int) position]
                                                        : 0.f;
    };

    for (auto position = range.start - windowLength; position < range.start;
         ++position)
        sum += sampleAt(position) * sampleAt(position);

    for (auto index = 0; index < energy.size(); ++index)
    {
        auto entering = sampleAt(range.start + index);
        auto leaving = sampleAt(range.start + index - windowLength);
        sum = std::max(0.0, sum + entering * entering - leaving * leaving);
        energy[index] = (float) sum;
    }

    return energy;
}
} // namespace

Vector<float> getSpectralFlux(Span<const float> audio, const OnsetSettings& settings)
{
    auto fft = Spectral::FFT(settings.fftSize);
    auto window = Spectral::makeHannWindow(settings.fftSize);
    auto scale = compression * 4.f / (float) settings.fftSize;

    auto frame = Vector<float>(settings.fftSize);
    auto magnitudes = Vector<float>(fft.getNumBins());
    auto previous = Vector<float>(fft.getNumBins());

    auto numWindows = (audio.size() + settings.hopSize - 1) / settings.hopSize
                      + settings.fftSize / settings.hopSize;
    auto flux = Vector<float>(numWindows);

    for (auto index = 0; index < numWindows; ++index)
    {
        auto start = index * settings.hopSize - settings.fftSize;
        auto first = std::clamp(start, 0, audio.size());
        auto last = std::clamp(start + settings.fftSize, 0, audio.size());

        frame.fill(0.f);
        Spectral::applyWindow(audio.subspan(first, last - first),
                              Span<const float>(window).subspan(first - start),
                              Span<float>(frame).subspan(first - start));
        fft.forwardMagnitudes(frame, magnitudes);

        auto rise = 0.f;

        for (auto bin = 0; bin < magnitudes.size(); ++bin)
        {
            auto compressed = std::log1p(scale * magnitudes[bin]);
            rise += std::max(0.f, compressed - previous[bin]);
            previous[bin] = compressed;
        }

        flux[index] = rise;
    }

    return flux;
}

FrameCount findAttackStart(Span<const float> audio,
                           FrameRange searchRange,
                           int energyWindowLength)
{
    if (searchRange.empty())
        return searchRange.start;

    auto energy = getTrailingEnergy(audio, searchRange, energyWindowLength);
    auto peak = std::ranges::max_element(energy);
    auto quietest = std::min_element(energy.begin(), peak + 1);
    auto threshold = *quietest + attackThreshold * (*peak - *quietest);
    auto attack = std::find_if(
        quietest, peak + 1, [threshold](float value) { return value > threshold; });

    return searchRange.start + (attack - energy.begin());
}

Vector<Onset> detectOnsets(Span<const float> audio,
                           double sampleRate,
                           const OnsetSettings& settings)
{
    auto flux = getSpectralFlux(audio, settings);
    normalise(flux);

    auto picker = PeakPicker(flux, sampleRate, settings);
    auto minInterval = secondsToFrames(settings.minIntervalSeconds, sampleRate);
    auto energyWindow =
        std::max(1, (int) secondsToFrames(settings.refineWindowSeconds, sampleRate));

    auto onsets = Vector<Onset>();
    auto searchStart = FrameCount {0};

    for (auto index = 0; index < flux.size(); ++index)
    {
        if (!picker.isPeak(index))
            continue;

        auto windowEnd = (FrameCount) index * settings.hopSize;
        auto range = makeFrameRange(
            std::max(searchStart, windowEnd - settings.fftSize - settings.hopSize),
            std::min((FrameCount) audio.size(), windowEnd + settings.hopSize));
        auto position = findAttackStart(audio, range, energyWindow);

        if (!onsets.empty() && position - onsets.back().position < minInterval)
            continue;

        onsets.add({.position = position, .strength = flux[index]});
        searchStart = position + minInterval / 2;
    }

    return onsets;
}

Vector<Onset> detectOnsets(const MS::MSampler::Sample& source,
                           const OnsetSettings& settings)
{
    return detectOnsets(mixToMono(source), source.getSampleRate(), settings);
}

Vector<float> mixToMono(const MS::MSampler::Sample& source)
{
    auto mono = Vector<float>(source.getNumFrames());
    auto gain = 1.f / (float) std::max(1, source.getNumChannels());

    for (auto channel = 0; channel < source.getNumChannels(); ++channel)
    {
        auto samples = source.getChannel(channel);

        for (auto frame = 0; frame < mono.size(); ++frame)
            mono[frame] += samples[frame] * gain;
    }

    return mono;
}
} // namespace EDrums
