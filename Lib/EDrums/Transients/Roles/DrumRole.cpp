#include "DrumRole.h"

#include <EDrums/Core/Core.h>

#include <algorithm>
#include <cctype>

namespace EDrums
{
namespace
{
struct RoleWords
{
    DrumRole role;

    // A word matches when it starts with one of these...
    Vector<std::string_view> prefixes;

    // ...or is one of these short forms exactly.
    Vector<std::string_view> abbreviations;
};

// In the order they are tried, so "Kick Room" is a room mic and "Snare Bottom"
// a snare, never a tom.
const Vector<RoleWords>& getRoleWords()
{
    static const auto words = Vector<RoleWords> {
        {DrumRole::Room, {"room", "amb"}, {"rm", "far", "hall"}},
        {DrumRole::Overhead,
         {"overhead", "ovhd"},
         {"oh", "ohl", "ohr", "ohs", "ovh"}},
        {DrumRole::Kick, {"kick"}, {"kik", "kck", "bd", "kd", "bassdrum"}},
        {DrumRole::Snare, {"snare"}, {"snr", "sn", "sd", "snar"}},
        {DrumRole::HiHat, {"hihat", "hat"}, {"hh", "hhat"}},
        {DrumRole::Tom, {"tom", "floor"}, {"tt", "ft", "rack"}},
    };

    return words;
}

bool startsNewWord(char previous, char current)
{
    auto isLetter = [](char c) { return std::isalpha((unsigned char) c) != 0; };
    auto isDigit = [](char c) { return std::isdigit((unsigned char) c) != 0; };

    return (isLetter(previous) && isDigit(current))
           || (isDigit(previous) && isLetter(current))
           || (std::islower((unsigned char) previous)
               && std::isupper((unsigned char) current));
}

// Lowercase words, split at anything not a letter or digit, between letters
// and digits and where camel case starts a new word.
Vector<std::string> splitIntoWords(std::string_view name)
{
    auto words = Vector<std::string>();
    auto word = std::string();

    auto finishWord = [&]
    {
        if (!word.empty())
            words.add(eacp::Strings::toLower(word));

        word.clear();
    };

    for (auto index = std::size_t {0}; index < name.size(); ++index)
    {
        auto current = name[index];

        if (std::isalnum((unsigned char) current) == 0)
        {
            finishWord();
            continue;
        }

        if (index > 0 && startsNewWord(name[index - 1], current))
            finishWord();

        word += current;
    }

    finishWord();
    return words;
}

bool matches(const RoleWords& roleWords, std::string_view word)
{
    auto isPrefix = [word](std::string_view prefix)
    { return word.starts_with(prefix); };

    return roleWords.abbreviations.contains(word)
           || std::ranges::any_of(roleWords.prefixes, isPrefix);
}
} // namespace

bool isCloseMic(DrumRole role) noexcept
{
    return !isAmbient(role);
}

bool isAmbient(DrumRole role) noexcept
{
    return role == DrumRole::Overhead || role == DrumRole::Room;
}

int getTriggerPriority(DrumRole role) noexcept
{
    return (int) role;
}

std::string getRoleName(DrumRole role)
{
    switch (role)
    {
        case DrumRole::Kick:
            return "Kick";
        case DrumRole::Snare:
            return "Snare";
        case DrumRole::Tom:
            return "Tom";
        case DrumRole::HiHat:
            return "Hi-Hat";
        case DrumRole::Other:
            return "Other";
        case DrumRole::Overhead:
            return "Overhead";
        case DrumRole::Room:
            return "Room";
    }

    return "Other";
}

DrumRole guessRoleFromName(std::string_view name)
{
    auto words = splitIntoWords(name);

    for (auto& roleWords: getRoleWords())
        for (auto& word: words)
            if (matches(roleWords, word))
                return roleWords.role;

    return DrumRole::Other;
}
} // namespace EDrums
