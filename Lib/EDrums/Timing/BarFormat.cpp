#include "BarFormat.h"

#include <cmath>

namespace EDrums
{
constexpr auto sixteenthsPerQuarterNote = 4.0;

namespace
{
// The latest musical position that rounds to the frame, so a bar or beat whose
// line rounds to it already shows.
double getLastQuarterNoteRoundingTo(const TempoMap& tempoMap,
                                    FrameCount frames,
                                    double sampleRate) noexcept
{
    auto halfFrame = sampleRate > 0.0 ? 0.5 / sampleRate : 0.0;
    auto seconds = framesToSeconds(frames, sampleRate) + halfFrame;
    return tempoMap.secondsToQuarterNotes(seconds) - 2.0 * quarterNoteTolerance;
}
} // namespace

std::string formatBarPosition(const BarPosition& position, TimeSignature signature)
{
    auto beatLength = signature.getBeatLength();
    auto beat = position.beat + quarterNoteTolerance / (2.0 * beatLength);
    auto wholeBeats = std::floor(beat);
    auto sixteenthsPerBeat = std::max(beatLength * sixteenthsPerQuarterNote, 1.0);
    auto sixteenth = std::floor((beat - wholeBeats) * sixteenthsPerBeat);

    return eacp::Strings::format(
        "{}.{}.{}", position.bar + 1, (int) wholeBeats + 1, (int) sixteenth + 1);
}

std::string formatFramesAsBarPosition(const TempoMap& tempoMap,
                                      FrameCount frames,
                                      double sampleRate)
{
    auto quarterNotes = getLastQuarterNoteRoundingTo(tempoMap, frames, sampleRate);
    auto position = tempoMap.toBarPosition(quarterNotes);

    return formatBarPosition(position, tempoMap.getTimeSignatureOfBar(position.bar));
}
} // namespace EDrums
