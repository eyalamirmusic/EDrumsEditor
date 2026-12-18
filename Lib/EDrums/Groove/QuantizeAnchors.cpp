#include "QuantizeAnchors.h"

namespace EDrums
{
Vector<QuantizeAnchor> toQuantizeAnchors(const Vector<Hit>& hits)
{
    return EA::Vectors::transform(
        hits,
        [](const Hit& hit)
        { return QuantizeAnchor {.cut = hit.cutPoint, .onset = hit.position}; });
}

QuantizeResult quantizeHits(const EditList& original,
                            const Vector<Hit>& hits,
                            const Grid& grid,
                            const QuantizeSettings& settings)
{
    auto anchors = toQuantizeAnchors(hits);
    return quantize(original, anchors, grid, settings);
}
} // namespace EDrums
