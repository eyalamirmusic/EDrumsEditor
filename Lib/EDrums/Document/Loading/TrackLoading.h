#pragma once

#include "../Model/ProjectDocument.h"

namespace EDrums
{
constexpr auto trackNotLoaded = -1;

// A document's tracks imported into a new project, and what went wrong.
struct LoadedTracks
{
    Project project;

    // For each of the document's tracks, its index in the project, or
    // trackNotLoaded.
    Vector<int> trackIndices;

    // Why tracks were not loaded, one message for each, in document order.
    Vector<std::string> problems;
};

// Imports every track the document names, found as resolveFileReference finds
// it, with its saved name, role, onset settings and mix, through
// Project::importWav and its sample-rate rule.
// A file that cannot be found, read, or is not at the document's sample rate is
// left out and described in the problems. Loads and decodes audio: message
// thread only.
LoadedTracks loadTracks(const ProjectDocument& document,
                        const FilePath& projectFile);

// The hits with each onset's track and each trigger track renumbered through
// `trackIndices` (as LoadedTracks has them). Onsets on tracks that were not
// loaded are dropped, and a hit whose trigger track was not loaded keeps its
// position with no trigger, as a hit placed by hand.
Vector<Hit> remapHitTracks(const Vector<Hit>& hits, Span<const int> trackIndices);
} // namespace EDrums
