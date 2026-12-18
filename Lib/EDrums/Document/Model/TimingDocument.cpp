#include "TimingDocument.h"

namespace EDrums
{
TimeSignatureDocument toDocument(const TimeSignature& signature) noexcept
{
    return {.numerator = signature.numerator, .denominator = signature.denominator};
}

TimeSignature fromDocument(const TimeSignatureDocument& document) noexcept
{
    return {.numerator = document.numerator, .denominator = document.denominator};
}

TempoDocument toDocument(const TempoMap& tempoMap,
                         std::optional<FileReference> midiFile)
{
    auto toTempoChange = [](const TempoSegment& segment)
    {
        return TempoChangeDocument {.quarterNotes = segment.change.quarterNotes,
                                    .bpm = segment.change.bpm};
    };

    auto toMeterChange = [](const MeterSegment& segment)
    {
        return MeterChangeDocument {.quarterNotes = segment.change.quarterNotes,
                                    .signature =
                                        toDocument(segment.change.signature)};
    };

    return {.tempoChanges = tempoMap.getTempoSegments().transform(toTempoChange),
            .meterChanges = tempoMap.getMeterSegments().transform(toMeterChange),
            .midiFile = std::move(midiFile)};
}

TempoMap fromDocument(const TempoDocument& document)
{
    auto toTempoChange = [](const TempoChangeDocument& change)
    { return TempoChange {.quarterNotes = change.quarterNotes, .bpm = change.bpm}; };

    auto toMeterChange = [](const MeterChangeDocument& change)
    {
        return MeterChange {.quarterNotes = change.quarterNotes,
                            .signature = fromDocument(change.signature)};
    };

    return {document.tempoChanges.transform(toTempoChange),
            document.meterChanges.transform(toMeterChange)};
}

GridDocument toDocument(const Grid& grid) noexcept
{
    return toDocument(grid.getSettings());
}

GridDocument toDocument(const GridSettings& settings) noexcept
{
    return {.division = settings.division, .swing = settings.swing};
}

GridSettings fromDocument(const GridDocument& document) noexcept
{
    return {.division = document.division, .swing = document.swing};
}

Grid fromDocument(const GridDocument& document, TempoMap tempoMap, double sampleRate)
{
    return {std::move(tempoMap), sampleRate, fromDocument(document)};
}
} // namespace EDrums
