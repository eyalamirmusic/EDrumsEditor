#pragma once

#include "EditDocument.h"
#include "HitEditsDocument.h"
#include "QuantizeDocument.h"
#include "TimingDocument.h"
#include "TrackDocument.h"
#include "TransientDocument.h"

namespace EDrums
{
// The file format this build writes, and the newest it reads. Bump it, and
// teach the loader the old layout, whenever a saved field changes meaning.
constexpr auto currentDocumentVersion = 1;

// A project file's extension, without the dot.
constexpr auto projectFileExtension = "edrums";

// Everything a project file holds: the tracks by the files they play, never
// their audio, and every edit and setting made on them. Plain reflected data,
// kept apart from the runtime types so the file format only changes on
// purpose; each area converts with its own toDocument and fromDocument.
struct ProjectDocument
{
    bool operator==(const ProjectDocument&) const = default;

    int version = currentDocumentVersion;

    // Unset until the project has a track.
    std::optional<double> sampleRate;

    // In project order: drum tracks first, then guides. A hit change's trigger
    // track is an index into this list.
    Vector<TrackDocument> tracks;

    EditDocument edit;

    // The edit quantize started from, while `edit` is its result.
    std::optional<EditDocument> unquantizedEdit;

    TempoDocument tempo;
    GridDocument grid;
    TransientSettingsDocument transients;
    HitEditsDocument hits;

    // Unset until the user changes them: getDefaultQuantizeSettings at the
    // project's rate applies.
    std::optional<QuantizeSettingsDocument> quantize;

    MIRO_REFLECT(version,
                 sampleRate,
                 tracks,
                 edit,
                 unquantizedEdit,
                 tempo,
                 grid,
                 transients,
                 hits,
                 quantize)
};
} // namespace EDrums
