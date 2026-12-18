#pragma once

#include "TempoMap.h"

#include <optional>

namespace EDrums
{
// The tempo and meter changes of a MIDI file, with quarter note 0 at its tick 0.
// Nothing for an SMPTE-timed file, which has no musical time.
std::optional<TempoMap> makeTempoMap(const MS::MIDI::File& file);

// Reads a MIDI file's tempo map. Nothing when the file cannot be read, is not a
// MIDI file or is SMPTE-timed.
std::optional<TempoMap> loadMidiTempoMap(const FilePath& path);
} // namespace EDrums
