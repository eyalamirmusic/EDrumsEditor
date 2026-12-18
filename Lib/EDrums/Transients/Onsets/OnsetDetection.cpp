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
constexpr auto peakRadiusSeconds = 0.004;

// An attack starts where the energy just after a sample most outweighs the
// energy just before it, among the samples followed by at least this fraction
// of the loudest energy in the range, so quiet bleed cannot take its place.
constexpr auto minimumAttackLevel = 0.1;

// The power per sample (-100 dB) below which a window counts as silent.
constexpr auto silenceLevel = 1.e-10;

// How much (20 dB) a sample's power must exceed the mean power before a rise
// to be where its attack starts.
constexpr auto loudSampleRatio = 100.0;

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

// How much each bin rose above the loudest of its neighbours in the previous
// window, summed. Comparing against the neighbours, not the bin alone, keeps a
// decaying tone's window leakage from reading as new energy.
float getRiseOverNeighbours(const Vector<float>& current,
                            const Vector<float>& previous) noexcept
{
    auto rise = 0.f;
    auto last = current.size() - 1;

    for (auto bin = 0; bin <= last; ++bin)
    {
        auto neighbours = std::max({previous[std::max(bin - 1, 0)],
                                    previous[bin],
                                    previous[std::min(bin + 1, last)]});
        rise += std::max(0.f, current[bin] - neighbours);
    }

    return rise;
}

float getSample(Span<const float> audio, FrameCount position) noexcept
{
    return position >= 0 && position < audio.size() ? audio[(int) position] : 0.f;
}

// The energy (sum of squared samples) of the windows of a fixed length just
// before and just after each position of a range. Samples outside the audio
// count as silent.
class WindowEnergy
{
public:
    WindowEnergy(Span<const float> audio, FrameRange range, int windowToUse)
        : window(windowToUse)
        , first(range.start - window)
        , sums((int) range.length + 2 * window + 1)
    {
        for (auto index = 0; index < sums.size() - 1; ++index)
        {
            auto sample = (double) getSample(audio, first + index);
            sums[index + 1] = sums[index] + sample * sample;
        }
    }

    double getBefore(FrameCount position) const noexcept
    {
        return getSum(position - window, position);
    }

    double getAfter(FrameCount position) const noexcept
    {
        return getSum(position, position + window);
    }

    double getMeanPowerBefore(FrameCount position) const noexcept
    {
        return getBefore(position) / window;
    }

    int getWindow() const noexcept { return window; }

private:
    double getSum(FrameCount start, FrameCount end) const noexcept
    {
        return sums[(int) (end - first)] - sums[(int) (start - first)];
    }

    int window;
    FrameCount first;
    Vector<double> sums;
};

// The position whose following window most outweighs its preceding one, among
// those followed by at least minimumAttackLevel of the loudest window.
FrameCount findSteepestRise(const WindowEnergy& energy, FrameRange range) noexcept
{
    auto loudest = 0.0;

    for (auto position = range.start; position < range.end(); ++position)
        loudest = std::max(loudest, energy.getAfter(position));

    auto floor = silenceLevel * energy.getWindow();
    auto best = range.start;
    auto bestRatio = 0.0;

    for (auto position = range.start; position < range.end(); ++position)
    {
        auto after = energy.getAfter(position);
        auto ratio = (after + floor) / (energy.getBefore(position) + floor);

        if (after >= minimumAttackLevel * loudest && ratio > bestRatio)
        {
            best = position;
            bestRatio = ratio;
        }
    }

    return best;
}

// The first sample near a rise that stands clearly above the level before it,
// which places the attack to the sample; the rise itself when none does, as
// when the attack starts over a louder tail.
FrameCount findFirstLoudSample(Span<const float> audio,
                               const WindowEnergy& energy,
                               FrameCount rise) noexcept
{
    auto background = energy.getMeanPowerBefore(rise) + silenceLevel;
    auto halfWindow = energy.getWindow() / 2;

    for (auto position = rise - halfWindow; position <= rise + halfWindow;
         ++position)
    {
        auto sample = getSample(audio, position);

        if (sample * sample > loudSampleRatio * background)
            return position;
    }

    return rise;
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

        for (auto& magnitude: magnitudes)
            magnitude = std::log1p(scale * magnitude);

        flux[index] = getRiseOverNeighbours(magnitudes, previous);
        std::swap(magnitudes, previous);
    }

    return flux;
}

FrameCount findAttackStart(Span<const float> audio,
                           FrameRange searchRange,
                           int energyWindowLength)
{
    if (searchRange.empty())
        return searchRange.start;

    auto energy = WindowEnergy(audio, searchRange, std::max(1, energyWindowLength));
    auto rise = findSteepestRise(energy, searchRange);
    return findFirstLoudSample(audio, energy, rise);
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
    auto mono = mixToMono(source);
    return detectOnsets(mono, source.getSampleRate(), settings);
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
