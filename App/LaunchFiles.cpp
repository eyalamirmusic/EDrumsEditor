#include "LaunchFiles.h"

namespace EDrums::App
{
constexpr auto guideFlag = "--guide";
constexpr auto tempoFlag = "--tempo";

LaunchFiles parseLaunchFiles(const Vector<std::string>& arguments)
{
    auto files = LaunchFiles();
    auto areGuides = false;

    for (auto index = 0; index < arguments.size(); ++index)
    {
        auto& argument = arguments[index];

        if (argument == guideFlag)
            areGuides = true;
        else if (argument == tempoFlag && index + 1 < arguments.size())
            files.tempoMidi = FilePath(arguments[++index]);
        else if (eacp::Strings::endsWithCaseInsensitive(argument, ".edrums"))
            files.project = FilePath(argument);
        else if (eacp::Strings::endsWithCaseInsensitive(argument, ".wav"))
            (areGuides ? files.guides : files.drums).add(FilePath(argument));
    }

    return files;
}
} // namespace EDrums::App
