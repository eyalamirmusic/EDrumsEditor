#pragma once

#include <EDrums/Core/Core.h>

#include <eacp/Core/Utils/TemporaryFile.h>

#include <stdexcept>

namespace EDrums::Testing
{
// A one-track MIDI file holding the given events (with times in ticks) and its
// end of track after the last of them.
inline MS::MIDI::File makeMidiFile(const Vector<MS::MIDI::TimedMessage>& events,
                                   int ticksPerQuarterNote = 480)
{
    auto track = MS::MIDI::Track();
    auto endTime = 0.0;

    for (auto& event: events)
    {
        track.events.push_back(event);
        endTime = std::max(endTime, event.time);
    }

    track.events.push_back(MS::MIDI::TimedMessage::endOfTrack(endTime));

    return {.timeFormat = ticksPerQuarterNote, .fileType = 1, .tracks = {track}};
}

// Writes the file into a temporary .mid file removed when the returned object
// goes.
inline eacp::TemporaryFile writeMidi(const MS::MIDI::File& midi)
{
    auto bytes = midi.toBytes();

    if (bytes.empty())
        throw std::runtime_error("Could not encode the test MIDI file");

    auto file = eacp::TemporaryFile(".mid");
    eacp::Files::writeFile(file.path(), Span<const std::uint8_t>(bytes));
    return file;
}
} // namespace EDrums::Testing
