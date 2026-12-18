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

std::optional<EditDocument>
    makeUnquantizedDocument(const std::optional<EditList>& unquantizedEdit)
{
    if (unquantizedEdit)
        return toDocument(*unquantizedEdit);

    return {};
}
} // namespace

ProjectDocument toDocument(const Project& project,
                           const DrumEdit& drumEdit,
                           const FilePath& projectFile)
{
    return {.sampleRate = project.getSampleRate(),
            .tracks = project.getTracks().transform(
                [&](const Track& track) { return toDocument(track, projectFile); }),
            .edit = toDocument(drumEdit.edit),
            .unquantizedEdit = makeUnquantizedDocument(drumEdit.unquantizedEdit),
            .tempo = toDocument(project.getTempoMap(),
                                makeMidiFileReference(project, projectFile)),
            .grid = toDocument(project.getGridSettings()),
            .transients = toDocument(project.getTransientSettings()),
            .hits = toDocument(drumEdit.hits),
            .quantize =
                makeChosenQuantizeDocument(project.getChosenQuantizeSettings())};
}
} // namespace EDrums
