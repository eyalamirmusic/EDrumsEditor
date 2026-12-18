#include "AppDialogs.h"

namespace EDrums::App
{
namespace
{
std::string getProjectExtensionSuffix()
{
    return std::string(".") + projectFileExtension;
}

FilePath withProjectExtension(const std::string& path)
{
    auto suffix = getProjectExtensionSuffix();

    if (Strings::endsWithCaseInsensitive(path, suffix))
        return FilePath(path);

    return FilePath(path + suffix);
}

std::string describeExportFailures(const Vector<StemResult>& results)
{
    auto failures = Vector<std::string>();

    for (auto& result: results)
        if (result.status == StemStatus::Failed)
            failures.add(result.error);

    return Strings::join(failures, "\n\n");
}

int countWritten(const Vector<StemResult>& results)
{
    auto written = 0;

    for (auto& result: results)
        if (result.succeeded())
            ++written;

    return written;
}
} // namespace

void chooseProjectToOpen(FileCallback onChosen)
{
    auto options = Apps::FilePickerOptions {
        .allowedExtensions = {projectFileExtension}, .title = "Open a project"};

    Apps::chooseFileAsync(options,
                          [onChosen](const std::optional<std::string>& file)
                          {
                              if (file)
                                  onChosen(FilePath(*file));
                          });
}

void chooseProjectToSave(const std::string& suggestedName, FileCallback onChosen)
{
    auto options = Apps::FileSaveOptions {
        .allowedExtensions = {projectFileExtension},
        .suggestedName = suggestedName + getProjectExtensionSuffix(),
        .title = "Save the project"};

    Apps::chooseSaveFileAsync(options,
                              [onChosen](const std::optional<std::string>& file)
                              {
                                  if (file)
                                      onChosen(withProjectExtension(*file));
                              });
}

void chooseStemFolder(FileCallback onChosen)
{
    auto options = Apps::FilePickerOptions {.title = "Export the stems to"};

    Apps::chooseDirectoryAsync(options,
                               [onChosen](const std::optional<std::string>& folder)
                               {
                                   if (folder)
                                       onChosen(FilePath(*folder));
                               });
}

void askAboutUnsavedChanges(const std::string& projectName,
                            std::function<void(UnsavedChangesChoice)> onChosen)
{
    auto choices = Vector<UnsavedChangesChoice> {UnsavedChangesChoice::Save,
                                                 UnsavedChangesChoice::Discard,
                                                 UnsavedChangesChoice::Cancel};

    Apps::showAlert(
        {.title = Strings::format("Save the changes to {}?", projectName),
         .message = "Your changes will be lost if you don't save them.",
         .icon = Apps::AlertIcon::warning,
         .buttons = {"Save", "Don't Save", "Cancel"},
         .defaultButton = 0,
         .cancelButton = 2},
        [choices, onChosen](int button) { onChosen(choices[button]); });
}

void showProblems(const std::string& title, const Vector<std::string>& problems)
{
    if (problems.empty())
        return;

    Apps::showAlert({.title = title,
                     .message = Strings::join(problems, "\n\n"),
                     .icon = Apps::AlertIcon::warning});
}

void showError(const std::string& title, const std::string& message)
{
    Apps::showAlert(
        {.title = title, .message = message, .icon = Apps::AlertIcon::error});
}

void showExportResults(const Vector<StemResult>& results, const FilePath& folder)
{
    auto written = countWritten(results);
    auto title = Strings::format("{} of {} stems exported", written, results.size());
    auto failures = describeExportFailures(results);

    auto message = failures.empty()
                       ? Strings::format("The stems are in {}.", folder.str())
                       : failures;

    Apps::showAlert({.title = title,
                     .message = message,
                     .icon = failures.empty() ? Apps::AlertIcon::info
                                              : Apps::AlertIcon::warning});
}
} // namespace EDrums::App
