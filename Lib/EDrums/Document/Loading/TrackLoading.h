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
} // namespace EDrums
