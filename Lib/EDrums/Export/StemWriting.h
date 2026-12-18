#pragma once

#include "StemExport.h"

namespace EDrums
{
// One stem, ready to write: its whole timeline, as the edit plays it, scaled by
// the gain.
struct StemToWrite
{
    std::string name;
    SourceAudio audio;
    EditList edit;
    float gain = 1.f;
    FilePath file;
    StemBitDepth bitDepth = StemBitDepth::Int24;
    double sampleRate = 0.0;
};

// Called after each block is written with how many frames it held; returning
// false abandons the stem.
using StemBlockCallback = std::function<bool(FrameCount frames)>;

// The stem's result, with the message the user is told when it was not written.
StemResult makeStemResult(const StemToWrite& stem, StemStatus status);

// Renders the stem block by block into a temporary file beside its target and
// renames it over the target once it is complete. A stem that failed or was
// abandoned leaves no file behind. Any thread.
StemResult writeStem(
    const StemToWrite& stem,
    const StemBlockCallback& onBlockWritten = [](FrameCount) { return true; });
} // namespace EDrums
