#include "ProjectConversion.h"

namespace EDrums
{
namespace
{
std::optional<FileReference> makeMidiFileReference(const Project& project,
                                                   const FilePath& projectFile)
{
    if (auto& midiFile = project.getTempoMidiFile())
        return makeFileReference(*midiFile, projectFile);

    return {};
}

std::optional<QuantizeSettingsDocument>
    makeChosenQuantizeDocument(const std::optional<QuantizeSettings>& settings)
{
    if (settings)
        return toDocument(*settings);

    return {};
}
} // namespace

ProjectDocument toDocument(const Project& project,
                           const EditList& edit,
                           const Vector<Hit>& hits,
                           const FilePath& projectFile)
{
    return {.sampleRate = project.getSampleRate(),
            .tracks = project.getTracks().transform(
                [&](const Track& track) { return toDocument(track, projectFile); }),
            .edit = toDocument(edit),
            .tempo = toDocument(project.getTempoMap(),
                                makeMidiFileReference(project, projectFile)),
            .grid = toDocument(project.getGridSettings()),
            .transients = toDocument(project.getTransientSettings()),
            .hits = toDocument(hits),
            .quantize =
                makeChosenQuantizeDocument(project.getChosenQuantizeSettings())};
}
} // namespace EDrums
