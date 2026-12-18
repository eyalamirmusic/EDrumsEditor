#include <EDrums/Transients/Transients.h>

#include <NanoTest/NanoTest.h>

using namespace nano;
using namespace EDrums;

namespace DrumRoleTests
{
auto tGuesses = test("DrumRole/guessesTheRoleFromCommonNames") = []
{
    check(guessRoleFromName("Kick In") == DrumRole::Kick);
    check(guessRoleFromName("KickOut.wav") == DrumRole::Kick);
    check(guessRoleFromName("01_KIK") == DrumRole::Kick);
    check(guessRoleFromName("BD") == DrumRole::Kick);
    check(guessRoleFromName("Snare Top") == DrumRole::Snare);
    check(guessRoleFromName("SNR_btm") == DrumRole::Snare);
    check(guessRoleFromName("Snare Bottom") == DrumRole::Snare);
    check(guessRoleFromName("Tom1") == DrumRole::Tom);
    check(guessRoleFromName("Floor Tom") == DrumRole::Tom);
    check(guessRoleFromName("Rack") == DrumRole::Tom);
    check(guessRoleFromName("HiHat") == DrumRole::HiHat);
    check(guessRoleFromName("hh") == DrumRole::HiHat);
    check(guessRoleFromName("Hats") == DrumRole::HiHat);
    check(guessRoleFromName("OH L") == DrumRole::Overhead);
    check(guessRoleFromName("OHR") == DrumRole::Overhead);
    check(guessRoleFromName("Overheads") == DrumRole::Overhead);
    check(guessRoleFromName("Room Mono") == DrumRole::Room);
    check(guessRoleFromName("Ambience") == DrumRole::Room);
    check(guessRoleFromName("Kick Room") == DrumRole::Room);
};

auto tUnknown = test("DrumRole/fallsBackToOther") = []
{
    check(guessRoleFromName("Tambourine") == DrumRole::Other);
    check(guessRoleFromName("Sample") == DrumRole::Other);
    check(guessRoleFromName("") == DrumRole::Other);
};

auto tCloseMics = test("DrumRole/closeMicsComeBeforeAmbientMics") = []
{
    check(isCloseMic(DrumRole::Kick));
    check(isCloseMic(DrumRole::Other));
    check(isAmbient(DrumRole::Overhead));
    check(isAmbient(DrumRole::Room));
    check(!isCloseMic(DrumRole::Room));

    check(getTriggerPriority(DrumRole::Kick) < getTriggerPriority(DrumRole::Snare));
    check(getTriggerPriority(DrumRole::Other)
          < getTriggerPriority(DrumRole::Overhead));
    check(getTriggerPriority(DrumRole::Overhead)
          < getTriggerPriority(DrumRole::Room));
};

auto tNames = test("DrumRole/hasADisplayName") = []
{
    check(getRoleName(DrumRole::HiHat) == "Hi-Hat");
    check(getRoleName(DrumRole::Room) == "Room");
};
} // namespace DrumRoleTests
