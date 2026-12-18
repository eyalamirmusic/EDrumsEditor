#include "ProjectFile.h"

#include <Miro/Json.h>

#include <cstdint>
#include <stdexcept>

namespace EDrums
{
namespace
{
constexpr auto jsonIndent = 4;

LoadResult refuse(std::string error)
{
    return {.error = std::move(error)};
}

std::optional<std::int64_t> readVersion(const Miro::JSON& json)
{
    if (!json.isObject())
        return {};

    auto* version = Miro::Json::find(json.asObject(), "version");

    if (version == nullptr || !version->isInteger())
        return {};

    return version->asInteger();
}

std::string describeNewerVersion(const std::string& fileName, std::int64_t version)
{
    return eacp::Strings::format(
        "{} was saved by a newer version of EDrums Editor (file format {}; this "
        "version reads up to {}). Update EDrums Editor to open it.",
        fileName,
        version,
        currentDocumentVersion);
}
} // namespace

std::string toJSONText(const ProjectDocument& document)
{
    return Miro::toJSONString(document, jsonIndent);
}

LoadResult parseProjectDocument(std::string_view text, const std::string& fileName)
{
    auto json = Miro::JSON();

    try
    {
        json = Miro::Json::parse(text);
    }
    catch (const Miro::Json::Error& error)
    {
        return refuse(eacp::Strings::format(
            "{} is not a valid project file: {}", fileName, error.what()));
    }

    auto version = readVersion(json);

    if (!version)
        return refuse(
            eacp::Strings::format("{} is not an EDrums project file.", fileName));

    if (*version > currentDocumentVersion)
        return refuse(describeNewerVersion(fileName, *version));

    if (*version < 1)
        return refuse(eacp::Strings::format(
            "{} has an unknown file format version, {}.", fileName, *version));

    auto result = LoadResult();
    Miro::fromJSON(result.document, json);
    return result;
}

SaveResult saveProjectFile(const ProjectDocument& document, const FilePath& file)
{
    try
    {
        eacp::Files::writeFileAtomically(file, toJSONText(document));
        return {};
    }
    catch (const std::runtime_error& error)
    {
        return {eacp::Strings::format(
            "{} could not be saved: {}", file.fileName(), error.what())};
    }
}

LoadResult loadProjectFile(const FilePath& file)
{
    if (!eacp::Files::isFile(file))
        return refuse(eacp::Strings::format("{} could not be found.", file.str()));

    return parseProjectDocument(eacp::Files::readFile(file), file.fileName());
}
} // namespace EDrums
