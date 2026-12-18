#pragma once

#include <EDrums/Quantize/Quantize.h>
#include <EDrums/Transients/Transients.h>

namespace EDrums
{
// Where quantize would move one hit, for drawing it before quantizing.
struct HitQuantizePreview
{
    FrameCount getTarget() const noexcept { return onset + offset; }

    // The hit's index in the hits previewed.
    int hit = 0;

    // The timeline frame where the edit plays the hit's onset.
    FrameCount onset = 0;

    // The grid line nearest the onset.
    GridLine line;

    // How far quantize moves the onset (getQuantizeOffset); 0 when the line is
    // outside the capture window.
    FrameCount offset = 0;

    // Whether the line lies within the capture window, so the hit is quantized
    // at all.
    bool isCaptured = false;

    bool operator==(const HitQuantizePreview&) const = default;
};

// The planned move of every hit the edit plays, in the hits' order: each placed
// where quantize places it, at its cut's timeline frame plus its pre-roll.
// Hits the edit does not play are left out. It does not foresee quantize's
// HitTooClose limit.
Vector<HitQuantizePreview> previewQuantize(const Vector<Hit>& hits,
                                           const EditList& edit,
                                           const Grid& grid,
                                           const QuantizeSettings& settings);
} // namespace EDrums
