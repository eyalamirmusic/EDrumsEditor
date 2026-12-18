#pragma once

#include "Common.h"

#include <string>

namespace EDrums
{
// A position as minutes, seconds and milliseconds: "1:05.250". Zero for a
// sample rate that is not positive.
std::string formatFramesAsTime(FrameCount frames, double sampleRate);

// A sample rate as whole hertz: "48000 Hz".
std::string formatSampleRate(double sampleRate);
} // namespace EDrums
