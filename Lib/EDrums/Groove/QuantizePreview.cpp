#include "QuantizePreview.h"

#include <cstdlib>

namespace EDrums
{
Vector<HitQuantizePreview> previewQuantize(const Vector<Hit>& hits,
                                           const EditList& edit,
                                           const Grid& grid,
                                           const QuantizeSettings& settings)
{
    auto previews = Vector<HitQuantizePreview>();

    for (auto index = 0; index < hits.size(); ++index)
    {
        auto& hit = hits[index];
        auto cut = findTimelineFrame(edit, hit.cutPoint);

        if (!cut)
            continue;

        auto onset = *cut + hit.position - hit.cutPoint;
        auto line = grid.getNearestLine(onset);

        previews.add({.hit = index,
                      .onset = onset,
                      .line = line,
                      .offset = getQuantizeOffset(onset, grid, settings),
                      .isCaptured = std::llabs(line.position - onset)
                                    <= settings.captureWindow});
    }

    return previews;
}
} // namespace EDrums
