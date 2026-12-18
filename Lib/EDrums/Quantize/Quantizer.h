#pragma once

#include "QuantizeSettings.h"

#include <EDrums/Edit/Edit.h>
#include <EDrums/Timing/Timing.h>

namespace EDrums
{
// One hit as quantize sees it, in source frames: where its segment is cut, and
// its onset, the attack that is aligned to the grid. The cut lies a pre-roll
// before the onset, so the attack is never cut or faded.
struct QuantizeAnchor
{
    FrameCount cut = 0;
    FrameCount onset = 0;

    bool operator==(const QuantizeAnchor&) const = default;
};

enum class QuantizeWarningKind
{
    // A fill plays the next hit's onset from the earlier segment's audio, so the
    // hit sounds twice.
    DoubleHit,

    // A gap was longer than the longest fill allowed, so it was left open.
    FillTooLong,

    // A hit moved less than asked so it kept its distance from the previous one.
    HitTooClose
};

struct QuantizeWarning
{
    QuantizeWarningKind kind = QuantizeWarningKind::DoubleHit;

    // The timeline frame of the result the warning is about: where the double
    // hit sounds, where the open gap starts, or the onset that moved less.
    FrameCount position = 0;

    bool operator==(const QuantizeWarning&) const = default;
};

struct QuantizeResult
{
    EditList edit;
    Vector<QuantizeWarning> warnings;
};

// How far quantizing moves a hit whose onset is at the timeline frame: toward
// the grid's nearest line by the strength, or nowhere when the line lies outside
// the capture window.
FrameCount getQuantizeOffset(FrameCount onset,
                             const Grid& grid,
                             const QuantizeSettings& settings);

// The edit with every hit moved toward the grid, without time-stretching:
//
// 1. It is cut at each anchor's cut point. Anchors are sorted by source frame,
//    and placed where the edit plays them; one it does not play is skipped.
// 2. Each hit's segments move so its onset goes toward its nearest grid line.
// 3. Where two neighbouring hits moved apart or together, the earlier one's tail
//    is lengthened or trimmed with its own audio to meet the later one, which
//    crossfades in before its onset. Where they moved alike, the join is left
//    as it was, so unmoved audio plays exactly as before.
//
// A pure function: deterministic, and safe on any thread but the audio thread.
QuantizeResult quantize(const EditList& original,
                        Span<const QuantizeAnchor> anchors,
                        const Grid& grid,
                        const QuantizeSettings& settings);
} // namespace EDrums
