#include <EDrums/Audio/Audio.h>
#include <TestSupport/TestAudio.h>

#include <NanoTest/NanoTest.h>

using namespace nano;
using namespace EDrums;
using namespace EDrums::Testing;

namespace AudioFileTests
{
constexpr auto numChannels = 2;
constexpr auto numFrames = 100;

auto tReadsFormat = test("AudioFile/readsTheFormatFromTheHeader") = []
{
    auto file = writeConstantWav(44100.0, numChannels, numFrames);
    auto format = readWavFormat(file.path());

    check(format.has_value());
    check(format->sampleRate == 44100.0);
    check(format->numChannels == numChannels);
    check(format->numFrames == numFrames);
};

auto tLoadsSamples = test("AudioFile/loadsEverySampleExactly") = []
{
    auto file = writeWav(makeBuffer(numChannels, numFrames, getRampSample), 48000.0);
    auto audio = loadWav(file.path());

    check(audio != nullptr);
    check(audio->getSampleRate() == 48000.0);
    check(audio->getNumChannels() == numChannels);
    check(audio->getNumFrames() == numFrames);

    for (auto channel = 0; channel < numChannels; ++channel)
        for (auto frame = 0; frame < numFrames; ++frame)
            check(audio->getChannel(channel)[(std::size_t) frame]
                  == getRampSample(channel, frame));
};

auto tRefusesMissingFile = test("AudioFile/refusesAMissingFile") = []
{
    auto missing = eacp::TemporaryFile(".wav");

    check(!readWavFormat(missing.path()).has_value());
    check(loadWav(missing.path()) == nullptr);
};

auto tRefusesNonWav = test("AudioFile/refusesAFileThatIsNotAWav") = []
{
    auto text = eacp::TemporaryFile(".wav");
    eacp::Files::writeFile(text.path(), std::string("not a wav file"));

    check(!readWavFormat(text.path()).has_value());
    check(loadWav(text.path()) == nullptr);
};
} // namespace AudioFileTests
