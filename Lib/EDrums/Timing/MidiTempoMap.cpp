#include "MidiTempoMap.h"

namespace EDrums
{
constexpr auto microsecondsPerMinute = 60'000'000.0;

namespace
{
double toBpm(int microsecondsPerQuarterNote) noexcept
{
    return microsecondsPerQuarterNote > 0
               ? microsecondsPerMinute / microsecondsPerQuarterNote
               : 0.0;
}
} // namespace

std::optional<TempoMap> makeTempoMap(const MS::MIDI::File& file)
{
    auto midiTempoMap = file.tempoMap();
    auto ticksPerQuarterNote = (double) midiTempoMap.timeFormat;

    if (ticksPerQuarterNote <= 0.0)
        return std::nullopt;

    auto tempoChanges = Vector<TempoChange> {};
    auto meterChanges = Vector<MeterChange> {};

    for (auto& event: midiTempoMap.events)
    {
        auto& message = event.message;
        auto quarterNotes = message.time / ticksPerQuarterNote;

        if (message.isTempo())
            tempoChanges.add({.quarterNotes = quarterNotes,
                              .bpm = toBpm(message.microsecondsPerQuarterNote())});
        else if (message.isTimeSignature())
            meterChanges.add(
                {.quarterNotes = quarterNotes,
                 .signature = {.numerator = message.timeSignatureNumerator(),
                               .denominator = message.timeSignatureDenominator()}});
    }

    return TempoMap(tempoChanges, meterChanges);
}

std::optional<TempoMap> loadMidiTempoMap(const FilePath& path)
{
    auto bytes = eacp::Files::readFile(path);
    auto file = MS::MIDI::File();

    if (!file.readFrom(eacp::Strings::asBytes(bytes)))
        return std::nullopt;

    return makeTempoMap(file);
}
} // namespace EDrums
