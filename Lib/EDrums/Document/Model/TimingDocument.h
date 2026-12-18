#pragma once

#include "../Files/FileReference.h"

#include <EDrums/Timing/Timing.h>

namespace EDrums
{
struct TimeSignatureDocument
{
    bool operator==(const TimeSignatureDocument&) const = default;

    int numerator = 4;
    int denominator = 4;

    MIRO_REFLECT(numerator, denominator)
};

TimeSignatureDocument toDocument(const TimeSignature& signature) noexcept;
TimeSignature fromDocument(const TimeSignatureDocument& document) noexcept;

struct TempoChangeDocument
{
    bool operator==(const TempoChangeDocument&) const = default;

    double quarterNotes = 0.0;
    double bpm = defaultBpm;

    MIRO_REFLECT(quarterNotes, bpm)
};

struct MeterChangeDocument
{
    bool operator==(const MeterChangeDocument&) const = default;

    double quarterNotes = 0.0;
    TimeSignatureDocument signature;

    MIRO_REFLECT(quarterNotes, signature)
};

// The tempo map as its changes: one of each for a fixed tempo and meter. The
// MIDI file it was read from, when it was.
struct TempoDocument
{
    bool operator==(const TempoDocument&) const = default;

    Vector<TempoChangeDocument> tempoChanges;
    Vector<MeterChangeDocument> meterChanges;
    std::optional<FileReference> midiFile;

    MIRO_REFLECT(tempoChanges, meterChanges, midiFile)
};

TempoDocument toDocument(const TempoMap& tempoMap,
                         std::optional<FileReference> midiFile = {});

// The map, validated as TempoMap does: invalid changes are dropped.
TempoMap fromDocument(const TempoDocument& document);

struct GridDocument
{
    bool operator==(const GridDocument&) const = default;

    GridDivision division = GridDivision::Sixteenth;
    double swing = 0.0;

    MIRO_REFLECT(division, swing)
};

GridDocument toDocument(const Grid& grid) noexcept;
GridDocument toDocument(const GridSettings& settings) noexcept;
GridSettings fromDocument(const GridDocument& document) noexcept;
Grid fromDocument(const GridDocument& document,
                  TempoMap tempoMap,
                  double sampleRate);
} // namespace EDrums
