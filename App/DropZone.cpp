#include "DropZone.h"

namespace EDrums::App
{
constexpr auto cornerRadius = 6.f;
constexpr auto outlineThickness = 1.5f;

bool areAllWavFiles(const Vector<std::string>& files)
{
    if (files.empty())
        return false;

    for (auto& file: files)
        if (!Strings::endsWithCaseInsensitive(file, ".wav"))
            return false;

    return true;
}

DropZone::DropZone(std::string captionToUse)
    : caption(std::move(captionToUse))
{
    // eacp components ignore the mouse unless they ask for it, and the click
    // that opens the chooser lands here.
    setInterceptsMouseClicks(true);
}

void DropZone::paint(UI::Graphics& g)
{
    auto& theme = getHostTheme();
    auto area = getLocalBounds();

    g.setColour(
        theme.get(highlighted ? UI::ThemeKeys::accentDim : UI::ThemeKeys::panel));
    g.fillRoundedRect(area, cornerRadius);

    g.setColour(
        theme.get(highlighted ? UI::ThemeKeys::accent : UI::ThemeKeys::outline));
    g.drawRoundedRect(area, cornerRadius, outlineThickness);

    g.setColour(theme.get(UI::ThemeKeys::text));
    g.drawText(caption, area, UI::Justification::Centred);
}

void DropZone::mouseUp(const UI::MouseEvent&)
{
    chooseFiles();
}

bool DropZone::isInterestedInFileDrop(const Vector<std::string>& files)
{
    return areAllWavFiles(files);
}

void DropZone::fileDragEnter(const Vector<std::string>&, UI::Point)
{
    setHighlighted(true);
}

void DropZone::fileDragExit(const Vector<std::string>&)
{
    setHighlighted(false);
}

void DropZone::filesDropped(const Vector<std::string>& files, UI::Point)
{
    setHighlighted(false);
    onFilesChosen(files);
}

void DropZone::setHighlighted(bool shouldHighlight)
{
    highlighted = shouldHighlight;
    repaint();
}

void DropZone::chooseFiles()
{
    auto options = Apps::FilePickerOptions {
        .allowedExtensions = {"wav"}, .title = caption, .allowMultiple = true};

    Apps::chooseFilesAsync(options,
                           [this](const Vector<std::string>& files)
                           {
                               if (!files.empty())
                                   onFilesChosen(files);
                           });
}
} // namespace EDrums::App
