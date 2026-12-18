#pragma once

#include <EDrums/Core/Core.h>

namespace EDrums
{
// How many frames later than the close mics an ambient mic hears the kit,
// between 0 and maxDelay: the lag where the ambient track correlates best with
// the close mics, whatever the polarity of each.
//
// Each close mic is correlated on its own and the absolute correlations are
// added, energy-normalised, so close mics of opposite polarity reinforce rather
// than cancel. 0 when there are no close mics or nothing correlates.
FrameCount estimateAmbientDelay(Span<const Span<const float>> closeMics,
                                Span<const float> ambient,
                                FrameCount maxDelay);
} // namespace EDrums
