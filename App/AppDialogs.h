#pragma once

#include <EDrums/Session/Session.h>

#include <eacp/UI/UI.h>

namespace EDrums::App
{
using namespace eacp;

using FileCallback = std::function<void(const FilePath&)>;

// The native choosers the File menu uses. Each calls back on the message
// thread, and only when the user chose something.
void chooseProjectToOpen(FileCallback onChosen);

// The file always ends in the project extension.
void chooseProjectToSave(const std::string& suggestedName, FileCallback onChosen);

void chooseStemFolder(FileCallback onChosen);

enum class UnsavedChangesChoice
{
    Save,
    Discard,
    Cancel
};

// Asks whether to save the project's changes before they would be lost.
void askAboutUnsavedChanges(const std::string& projectName,
                            std::function<void(UnsavedChangesChoice)> onChosen);

// A warning listing each problem on its own paragraph; nothing when there are
// none.
void showProblems(const std::string& title, const Vector<std::string>& problems);

void showError(const std::string& title, const std::string& message);

// How many stems were written to the folder, and why any were not.
void showExportResults(const Vector<StemResult>& results, const FilePath& folder);
} // namespace EDrums::App
