#pragma once

#include "../Model/ProjectDocument.h"

#include <string_view>

namespace EDrums
{
// Why a project file was not written, or nothing when it was.
struct SaveResult
{
    bool succeeded() const noexcept { return error.empty(); }

    std::string error;
};

// A project file's document, or why it could not be read.
struct LoadResult
{
    bool succeeded() const noexcept { return error.empty(); }

    ProjectDocument document;
    std::string error;
};

// The document as indented JSON.
std::string toJSONText(const ProjectDocument& document);

// The document in the JSON text. Refused, with the reason, when the text is not
// JSON, is not a project or was written by a newer version. `fileName` names
// the source in the message.
LoadResult parseProjectDocument(std::string_view text, const std::string& fileName);

// Writes the document atomically: a failed save leaves any earlier file whole.
SaveResult saveProjectFile(const ProjectDocument& document, const FilePath& file);

// Reads a project file. The tracks' audio is not loaded: see loadTracks.
LoadResult loadProjectFile(const FilePath& file);
} // namespace EDrums
