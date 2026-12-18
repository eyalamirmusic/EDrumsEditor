#pragma once

#include "TempoMap.h"

#include <string>

namespace EDrums
{
// A position as one-based bar, beat and sixteenth within the beat: "12.3.2".
// Beats count in the meter (eighths in 6/8); a beat shorter than a sixteenth
// shows a sixteenth of 1.
std::string formatBarPosition(const BarPosition& position, TimeSignature signature);

// The bar position of a frame, formatted as above. A bar, beat or sixteenth whose
// position rounds to the frame shows as on it.
std::string formatFramesAsBarPosition(const TempoMap& tempoMap,
                                      FrameCount frames,
                                      double sampleRate);
} // namespace EDrums
