#pragma once

#include <EDrums/Core/Core.h>

namespace EDrums
{
// Which source channel feeds an output channel: a mono source feeds every
// output channel; otherwise channel c feeds channel c. -1 when the source has no
// channel for it.
int getSourceChannelFor(int outputChannel, int numSourceChannels) noexcept;

// Adds the source's frames from `start` into the whole of `output`, every frame
// scaled by the next value of `gain`, which advances once per output frame
// whether or not the source still has audio there. Frames before 0 or past the
// source's end add nothing. Audio thread safe: never allocates or locks.
void addSourceToOutput(const MS::Buffer& source,
                       FrameCount start,
                       MS::Buffer& output,
                       MS::Smoother& gain) noexcept;
} // namespace EDrums
