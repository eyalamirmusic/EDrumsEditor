#include <EDrums/Document/Document.h>

#include <eacp/Core/Utils/TemporaryFile.h>

#include <NanoTest/NanoTest.h>

using namespace nano;
using namespace EDrums;

namespace FileReferenceTests
{
// A file with some text, at `path`, its folders created.
void writeFileAt(const FilePath& path)
{
    eacp::Files::writeFile(path, std::string_view("audio"));
}

auto tRelativeBeside = test("FileReference/relativeToTheProjectFolder") = []
{
    auto reference =
        makeFileReference("/Songs/One/Audio/kick.wav", "/Songs/One/One.edrums");

    check(reference.relativePath == "Audio/kick.wav");
};

auto tRelativeAbove = test("FileReference/relativeToAFolderAboveTheProject") = []
{
    auto reference =
        makeFileReference("/Songs/Audio/kick.wav", "/Songs/One/One.edrums");

    check(reference.relativePath == "../Audio/kick.wav");
};

auto tAbsoluteKept = test("FileReference/keepsTheAbsolutePath") = []
{
    auto root = eacp::TemporaryFile();
    auto file = root.path() / "Audio" / "kick.wav";

    auto reference = makeFileReference(file, root.path() / "One.edrums");

    check(FilePath(reference.absolutePath) == file.lexicallyNormal());
};

auto tResolvesRelative =
    test("FileReference/findsTheFileWhereTheProjectFolderMoved") = []
{
    auto root = eacp::TemporaryFile();
    auto reference = makeFileReference(root.path() / "Old" / "Audio" / "kick.wav",
                                       root.path() / "Old" / "One.edrums");
    auto moved = root.path() / "New" / "Audio" / "kick.wav";
    writeFileAt(moved);

    auto found = resolveFileReference(reference, root.path() / "New" / "One.edrums");

    check(found.has_value());
    check(eacp::Files::isSameFile(*found, moved));
};

auto tFallsBackToAbsolute =
    test("FileReference/fallsBackToTheAbsolutePathWhenOnlyTheProjectMoved") = []
{
    auto root = eacp::TemporaryFile();
    auto file = root.path() / "Audio" / "kick.wav";
    writeFileAt(file);
    auto reference = makeFileReference(file, root.path() / "One.edrums");

    auto found = resolveFileReference(
        reference, root.path() / "Elsewhere" / "Deeper" / "One.edrums");

    check(found.has_value());
    check(eacp::Files::isSameFile(*found, file));
};

auto tMissing = test("FileReference/nothingWhenNeitherPathHasTheFile") = []
{
    auto root = eacp::TemporaryFile();
    auto reference = makeFileReference(root.path() / "Audio" / "kick.wav",
                                       root.path() / "One.edrums");

    check(!resolveFileReference(reference, root.path() / "One.edrums").has_value());
};

auto tMissingMessage = test("FileReference/missingFileMessageNamesTheFile") = []
{
    auto reference = FileReference {.relativePath = "Audio/kick.wav",
                                    .absolutePath = "/Songs/One/Audio/kick.wav"};

    auto message = describeMissingFile(reference);

    check(eacp::Strings::contains(message, "kick.wav"));
    check(eacp::Strings::contains(message, "/Songs/One/Audio/kick.wav"));
};
} // namespace FileReferenceTests
