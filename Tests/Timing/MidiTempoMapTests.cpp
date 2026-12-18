#include <EDrums/Timing/Timing.h>
#include <TestSupport/TestMidi.h>

#include <eacp/Core/Maths/Constants.h>

#include <NanoTest/NanoTest.h>

using namespace nano;
using namespace EDrums;
using namespace EDrums::Testing;

namespace MidiTempoMapTests
{
using Message = MS::MIDI::TimedMessage;

constexpr auto ticksPerQuarterNote = 480;

// 120 bpm in 4/4, 60 bpm from bar 1 and 3/4 from bar 2.
MS::MIDI::File makeSongWithChanges()
{
    auto quarterNote = (double) ticksPerQuarterNote;

    return makeMidiFile({Message::tempo(0.0, 500'000),
                         Message::timeSignature(0.0, 4, 4),
                         Message::tempo(4.0 * quarterNote, 1'000'000),
                         Message::timeSignature(8.0 * quarterNote, 3, 4)},
                        ticksPerQuarterNote);
}

auto tReadsChanges = test("MidiTempoMap/readsTempoAndMeterChanges") = []
{
    auto map = makeTempoMap(makeSongWithChanges());

    check(map.has_value());
    check(map->getTempoAt(0.0) == 120.0);
    check(map->getTempoAt(5.0) == 60.0);
    check(map->quarterNotesToSeconds(8.0) == 6.0);
    check(map->getBarStart(3) == 11.0);
    check(map->getTimeSignatureOfBar(2) == TimeSignature {3, 4});
};

auto tMatchesMidiSeconds = test("MidiTempoMap/matchesTheMidiFilesOwnSeconds") = []
{
    auto file = makeSongWithChanges();
    auto midiTempoMap = file.tempoMap();
    auto map = makeTempoMap(file);

    for (auto ticks = 0.0; ticks < 20.0 * ticksPerQuarterNote; ticks += 120.0)
        check(eacp::Maths::nearlyEqual(
            map->quarterNotesToSeconds(ticks / ticksPerQuarterNote),
            midiTempoMap.ticksToSeconds(ticks),
            1e-9));
};

auto tNoTempoEvents = test("MidiTempoMap/aFileWithoutTempoEventsIs120In4_4") = []
{
    auto map = makeTempoMap(makeMidiFile({}));

    check(map.has_value());
    check(map->getTempoAt(10.0) == 120.0);
    check(map->getTimeSignatureAt(10.0) == TimeSignature {4, 4});
};

auto tRefusesSmpte = test("MidiTempoMap/refusesAnSmpteTimedFile") = []
{
    auto file = makeMidiFile({Message::tempo(0.0, 500'000)},
                             MS::MIDI::smpteTimeFormat(25, 40));

    check(!makeTempoMap(file).has_value());
};

auto tLoadsFile = test("MidiTempoMap/loadsAMidiFile") = []
{
    auto midi = writeMidi(makeSongWithChanges());
    auto map = loadMidiTempoMap(midi.path());

    check(map.has_value());
    check(map->getTempoAt(5.0) == 60.0);
    check(map->getTimeSignatureOfBar(2) == TimeSignature {3, 4});
};

auto tMissingFile = test("MidiTempoMap/aMissingFileLoadsNothing") = []
{
    auto path = eacp::TemporaryFile(".mid").path();

    check(!loadMidiTempoMap(path).has_value());
};
} // namespace MidiTempoMapTests
