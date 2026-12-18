#include "ProjectLoading.h"

namespace EDrums
{
namespace
{
std::optional<FilePath> findMidiFile(const TempoDocument& tempo,
                                     const FilePath& projectFile)
{
    if (!tempo.midiFile)
        return {};

    return resolveFileReference(*tempo.midiFile, projectFile)
        .value_or(FilePath(tempo.midiFile->absolutePath));
}

void restoreSettings(Project& project,
                     const ProjectDocument& document,
                     const FilePath& projectFile)
{
    project.setTempoMap(fromDocument(document.tempo),
                        findMidiFile(document.tempo, projectFile));
    project.setGridSettings(fromDocument(document.grid));
    project.setTransientSettings(fromDocument(document.transients));

    if (document.quantize)
        project.setQuantizeSettings(fromDocument(*document.quantize));
}

std::optional<EditList> findFittingEdit(const EditDocument& document,
                                        FrameCount drumLength)
{
    auto edit = fromDocument(document);

    if (!edit || edit->getSourceLength() != drumLength)
        return {};

    return edit;
}
} // namespace

std::string describeEditReset()
{
    return "The saved edit does not fit the drum tracks that were loaded, so they "
           "start unedited.";
}

LoadedProject loadProject(const ProjectDocument& document,
                          const FilePath& projectFile)
{
    auto tracks = loadTracks(document, projectFile);
    auto loaded = LoadedProject {.project = std::move(tracks.project),
                                 .problems = std::move(tracks.problems)};

    restoreSettings(loaded.project, document, projectFile);

    auto drumLength = loaded.project.getLength(TrackKind::Drum);

    if (auto edit = findFittingEdit(document.edit, drumLength))
    {
        loaded.edit = std::move(*edit);
    }
    else
    {
        loaded.edit = EditList(drumLength);
        loaded.problems.add(describeEditReset());
    }

    loaded.hits = remapHitTracks(fromDocument(document.hits), tracks.trackIndices);
    return loaded;
}
} // namespace EDrums
