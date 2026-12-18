#include "TimingLabels.h"

namespace EDrums
{
std::optional<double> parseBpm(std::string_view text)
{
    auto bpm = eacp::Strings::tryParse<double>(eacp::Strings::trimmedView(text));

    if (!bpm || *bpm < minBpm || *bpm > maxBpm)
        return {};

    return bpm;
}

std::string formatBpm(double bpm)
{
    if (bpm == std::round(bpm))
        return eacp::Strings::format("{:.0f}", bpm);

    return eacp::Strings::format("{:.2f}", bpm);
}

std::string formatTimeSignature(TimeSignature signature)
{
    return eacp::Strings::format(
        "{}/{}", signature.numerator, signature.denominator);
}

const Vector<TimeSignature>& getCommonTimeSignatures()
{
    static const auto signatures = Vector<TimeSignature> {{2, 4},
                                                          {3, 4},
                                                          {4, 4},
                                                          {5, 4},
                                                          {6, 4},
                                                          {7, 4},
                                                          {3, 8},
                                                          {5, 8},
                                                          {6, 8},
                                                          {7, 8},
                                                          {9, 8},
                                                          {12, 8}};

    return signatures;
}

int getTimeSignatureIndex(TimeSignature signature) noexcept
{
    auto& signatures = getCommonTimeSignatures();

    for (auto index = 0; index < signatures.size(); ++index)
        if (signatures[index] == signature)
            return index;

    return -1;
}

bool isFixedTempo(const TempoMap& tempoMap,
                  double bpm,
                  TimeSignature signature) noexcept
{
    return tempoMap.getTempoSegments().size() == 1
           && tempoMap.getMeterSegments().size() == 1
           && tempoMap.getTempoAt(0.0) == bpm
           && tempoMap.getTimeSignatureAt(0.0) == signature;
}

const Vector<GridDivision>& getGridDivisions()
{
    static const auto divisions =
        Vector<GridDivision> {GridDivision::Bar,
                              GridDivision::Beat,
                              GridDivision::Eighth,
                              GridDivision::Sixteenth,
                              GridDivision::ThirtySecond,
                              GridDivision::QuarterTriplet,
                              GridDivision::EighthTriplet,
                              GridDivision::SixteenthTriplet};

    return divisions;
}

std::string getDivisionName(GridDivision division)
{
    switch (division)
    {
        case GridDivision::Bar:
            return "Bar";
        case GridDivision::Beat:
            return "Beat";
        case GridDivision::Eighth:
            return "1/8";
        case GridDivision::Sixteenth:
            return "1/16";
        case GridDivision::ThirtySecond:
            return "1/32";
        case GridDivision::QuarterTriplet:
            return "1/4T";
        case GridDivision::EighthTriplet:
            return "1/8T";
        case GridDivision::SixteenthTriplet:
            return "1/16T";
    }

    return {};
}

int getDivisionIndex(GridDivision division) noexcept
{
    auto& divisions = getGridDivisions();

    for (auto index = 0; index < divisions.size(); ++index)
        if (divisions[index] == division)
            return index;

    return -1;
}
} // namespace EDrums
