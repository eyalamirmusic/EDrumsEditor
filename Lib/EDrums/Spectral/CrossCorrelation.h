#pragma once

#include <EDrums/Core/Core.h>

namespace EDrums::Spectral
{
// How much `delayed` resembles `reference` shifted later by each lag from 0 to
// maxLag: result[lag] = sum over n of reference[n] * delayed[n + lag]. Computed
// block by block with FFTs, so it stays fast on whole tracks. A copy of the
// reference with inverted polarity gives the same values negated.
Vector<float> crossCorrelate(Span<const float> reference,
                             Span<const float> delayed,
                             int maxLag);

// The index of the largest absolute value, so a correlation peak is found
// whatever its polarity; 0 for an empty span.
int getIndexOfLargestMagnitude(Span<const float> values) noexcept;
} // namespace EDrums::Spectral
