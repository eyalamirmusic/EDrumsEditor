#pragma once

#include <EDrums/Core/Core.h>

#include <Miro/Reflect.h>

#include <optional>
#include <string>

namespace EDrums
{
// Where a file a project uses lives, both relative to the project file's folder
// and absolute. The relative path finds the file when the project folder moved
// along with it; the absolute one when only the project file moved. Paths use
// '/' on every platform.
struct FileReference
{
    bool operator==(const FileReference&) const = default;

    std::string relativePath;
    std::string absolutePath;

    MIRO_REFLECT(relativePath, absolutePath)
};

// The reference to `file` from a project saved at `projectFile`. A relative
// `file` is taken from the working directory. The relative path is empty when
// none joins the two, such as on another drive.
FileReference makeFileReference(const FilePath& file, const FilePath& projectFile);

// The file the reference names, from a project at `projectFile`: the relative
// path when a file is there, else the absolute one when a file is there.
// Nothing when neither exists.
std::optional<FilePath> resolveFileReference(const FileReference& reference,
                                             const FilePath& projectFile);

// The file's name, for messages.
std::string getFileName(const FileReference& reference);

// What the user is told when neither path finds the file.
std::string describeMissingFile(const FileReference& reference);
} // namespace EDrums
