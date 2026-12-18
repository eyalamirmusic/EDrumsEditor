#pragma once

namespace EDrums
{
constexpr auto quarterNotesPerWholeNote = 4.0;

// A meter: `numerator` beats to the bar, each beat a 1/`denominator` note. Lengths
// are in quarter notes, the unit every musical position in Timing is measured in.
struct TimeSignature
{
    int numerator = 4;
    int denominator = 4;

    bool operator==(const TimeSignature&) const = default;

    constexpr bool isValid() const noexcept
    {
        return numerator > 0 && denominator > 0;
    }

    constexpr double getBeatLength() const noexcept
    {
        return quarterNotesPerWholeNote / denominator;
    }

    constexpr double getBarLength() const noexcept
    {
        return numerator * getBeatLength();
    }
};
} // namespace EDrums
