#include "FileReference.h"

namespace EDrums
{
namespace
{
FilePath makeAbsolute(const FilePath& file)
{
    if (file.isAbsolute())
        return file.lexicallyNormal();

    return (FilePath::currentDirectory() / file).lexicallyNormal();
}

FilePath getProjectFolder(const FilePath& projectFile)
{
    return makeAbsolute(projectFile).parentDirectory();
}

std::optional<FilePath> findFile(const FilePath& file)
{
    if (eacp::Files::isFile(file))
        return file;

    return {};
}
} // namespace

FileReference makeFileReference(const FilePath& file, const FilePath& projectFile)
{
    auto absolute = makeAbsolute(file);

    return {.relativePath = absolute.relativeTo(getProjectFolder(projectFile)).str(),
            .absolutePath = absolute.str()};
}

std::optional<FilePath> resolveFileReference(const FileReference& reference,
                                             const FilePath& projectFile)
{
    if (!reference.relativePath.empty())
    {
        auto relative = getProjectFolder(projectFile) / reference.relativePath;

        if (auto found = findFile(relative.lexicallyNormal()))
            return found;
    }

    if (!reference.absolutePath.empty())
        return findFile(FilePath(reference.absolutePath));

    return {};
}

std::string getFileName(const FileReference& reference)
{
    auto& path = reference.absolutePath.empty() ? reference.relativePath
                                                : reference.absolutePath;
    return FilePath(path).fileName();
}

std::string describeMissingFile(const FileReference& reference)
{
    return eacp::Strings::format(
        "{} could not be found, either beside the project or at {}.",
        getFileName(reference),
        reference.absolutePath);
}
} // namespace EDrums
