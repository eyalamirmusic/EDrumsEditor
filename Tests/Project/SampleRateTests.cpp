#include <EDrums/Project/Project.h>

#include <NanoTest/NanoTest.h>

using namespace nano;
using namespace EDrums;

namespace SampleRateTests
{
auto tFirstFileSetsRate = test("SampleRate/theFirstFileSetsTheProjectRate") = []
{
    check(matchSampleRate(std::nullopt, 44100.0)
          == SampleRateMatch::SetsProjectRate);
};

auto tSameRateMatches = test("SampleRate/theSameRateMatches") = []
{ check(matchSampleRate(48000.0, 48000.0) == SampleRateMatch::Matches); };

auto tOtherRateMismatches = test("SampleRate/anyOtherRateIsAMismatch") = []
{
    check(matchSampleRate(48000.0, 44100.0) == SampleRateMatch::Mismatch);
    check(matchSampleRate(48000.0, 96000.0) == SampleRateMatch::Mismatch);
};

auto tDescribesMismatch = test("SampleRate/describesAMismatchWithBothRates") = []
{
    auto message = describeSampleRateMismatch("Snare.wav", 44100.0, 48000.0);

    check(eacp::Strings::contains(message, "Snare.wav"));
    check(eacp::Strings::contains(message, "44100 Hz"));
    check(eacp::Strings::contains(message, "48000 Hz"));
};
} // namespace SampleRateTests
