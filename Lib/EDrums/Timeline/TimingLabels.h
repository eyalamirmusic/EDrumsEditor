#pragma once

#include <EDrums/Timing/Grid.h>

#include <optional>
#include <string>

namespace EDrums
{
constexpr auto minBpm = 20.0;
constexpr auto maxBpm = 400.0;
constexpr auto defaultGridDivision = GridSettings().division;

// A tempo typed by the user: a number of quarter notes a minute in
// [minBpm, maxBpm], surrounding spaces allowed. Nothing for anything else.
std::optional<double> parseBpm(std::string_view text);

// "120", or "92.5" for a tempo off the whole number.
std::string formatBpm(double bpm);

// "4/4".
std::string formatTimeSignature(TimeSignature signature);

// The meters offered for a fixed tempo, in menu order, and where the meter is in
// it: -1 for one not offered.
const Vector<TimeSignature>& getCommonTimeSignatures();
int getTimeSignatureIndex(TimeSignature signature) noexcept;

// Whether the map is one tempo and one meter throughout, these.
bool isFixedTempo(const TempoMap& tempoMap,
                  double bpm,
                  TimeSignature signature) noexcept;

// Every division, coarsest first, and how each is written: "Bar", "Beat",
// "1/16", "1/8T".
const Vector<GridDivision>& getGridDivisions();
std::string getDivisionName(GridDivision division);

// The division's place in getGridDivisions().
int getDivisionIndex(GridDivision division) noexcept;
} // namespace EDrums
