#pragma once

#include "HitMap.h"

#include <EDrums/Quantize/Quantize.h>

namespace EDrums
{
// The drum group's edit as an undo step keeps it and a project file saves it:
// the list every drum track plays, the hits it is cut at, and what the quantize
// that made the list started from and warned about. Kept whole, so one undo
// takes back a segment edit, a hit edit, a detection or a quantize alike.
// Copies are cheap: a HitMap shares its detection.
struct DrumEdit
{
    EditList edit;
    HitMap hits;

    // When quantize made the list: the list it quantized, and what it warned
    // about at the result's timeline frames. The next change to the list clears
    // both.
    std::optional<EditList> unquantizedEdit;
    Vector<QuantizeWarning> quantizeWarnings;
};
} // namespace EDrums
