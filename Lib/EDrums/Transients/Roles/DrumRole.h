#pragma once

#include <string>
#include <string_view>

namespace EDrums
{
// What a drum track records. Close mics sit on one drum; ambient mics
// (overheads, room) hear the whole kit, later, from further away.
enum class DrumRole
{
    Kick,
    Snare,
    Tom,
    HiHat,
    Other,
    Overhead,
    Room
};

bool isCloseMic(DrumRole role) noexcept;
bool isAmbient(DrumRole role) noexcept;

// Which track triggers a hit when several hear it at the same moment: lower
// goes first. Close mics in the enum's order, then ambient mics.
int getTriggerPriority(DrumRole role) noexcept;

// "Kick", "Snare", ..., for display.
std::string getRoleName(DrumRole role);

// A guess from a track or file name, such as "Kick In", "SNR_top", "OH L" or
// "Room Mono": ambient words first, then each close mic's; Other when nothing
// matches.
DrumRole guessRoleFromName(std::string_view name);
} // namespace EDrums
