#pragma once

#include <eacp/UI/UI.h>

namespace EDrums::App
{
using namespace eacp;

// A box that takes WAV files: dropped on it from the OS, or chosen in the file
// chooser it opens when clicked. Highlights while WAV files hover over it.
class DropZone final
    : public UI::Component
    , public UI::FileDropTarget
{
public:
    explicit DropZone(std::string captionToUse);

    std::function<void(const Vector<std::string>& files)> onFilesChosen =
        [](const Vector<std::string>&) {};

    void paint(UI::Graphics& g) override;
    void mouseUp(const UI::MouseEvent& event) override;

    bool isInterestedInFileDrop(const Vector<std::string>& files) override;
    void fileDragEnter(const Vector<std::string>&, UI::Point) override;
    void fileDragExit(const Vector<std::string>&) override;
    void filesDropped(const Vector<std::string>& files, UI::Point) override;

private:
    void setHighlighted(bool shouldHighlight);
    void chooseFiles();

    std::string caption;
    bool highlighted = false;
};

// Whether every path names a .wav file, by its extension.
bool areAllWavFiles(const Vector<std::string>& files);
} // namespace EDrums::App
