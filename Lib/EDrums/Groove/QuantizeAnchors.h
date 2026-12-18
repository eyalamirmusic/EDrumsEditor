#pragma once

#include <EDrums/Quantize/Quantize.h>
#include <EDrums/Transients/Transients.h>

namespace EDrums
{
// Each hit as quantize sees it: cut at its cut point, its position aligned to
// the grid. Hits are in source frames, so the anchors are too.
Vector<QuantizeAnchor> toQuantizeAnchors(const Vector<Hit>& hits);

// The edit quantized at the hits: quantize() on their anchors.
QuantizeResult quantizeHits(const EditList& original,
                            const Vector<Hit>& hits,
                            const Grid& grid,
                            const QuantizeSettings& settings);
} // namespace EDrums
