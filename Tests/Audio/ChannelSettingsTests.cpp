#include <EDrums/Audio/Audio.h>

#include <eacp/Core/Maths/Constants.h>

#include <NanoTest/NanoTest.h>

using namespace nano;
using namespace EDrums;

namespace ChannelSettingsTests
{
constexpr auto gainTolerance = 1e-4f;

auto tUnityAtZeroDecibels =
    test("ChannelSettings/playsAtUnityGainAtZeroDecibels") = []
{ check(getAudibleGain({}, false) == 1.f); };

auto tAppliesDecibels = test("ChannelSettings/convertsDecibelsToLinearGain") = []
{
    auto channel = ChannelSettings {.gainDecibels = -20.f};
    check(eacp::Maths::nearlyEqual(
        getAudibleGain(channel, false), 0.1f, gainTolerance));
};

auto tMuteSilences = test("ChannelSettings/muteSilencesTheChannel") = []
{ check(getAudibleGain({.muted = true}, false) == 0.f); };

auto tSoloSilencesOthers = test("ChannelSettings/soloSilencesUnsoloedChannels") = []
{
    check(getAudibleGain({}, true) == 0.f);
    check(getAudibleGain({.soloed = true}, true) == 1.f);
};

auto tMuteBeatsSolo = test("ChannelSettings/muteWinsOverSolo") = []
{ check(getAudibleGain({.muted = true, .soloed = true}, true) == 0.f); };

auto tFindsSolo = test("ChannelSettings/findsAnySoloedChannel") = []
{
    auto noSolo = Vector<ChannelSettings> {{}, {.muted = true}};
    auto oneSolo = Vector<ChannelSettings> {{}, {.soloed = true}};

    check(!isAnySoloed(noSolo));
    check(isAnySoloed(oneSolo));
    check(!isAnySoloed({}));
};
} // namespace ChannelSettingsTests
