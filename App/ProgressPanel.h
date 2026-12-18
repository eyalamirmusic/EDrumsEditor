#pragma once

#include <eacp/UI/UI.h>

namespace EDrums::App
{
using namespace eacp;

// A task running in the background: what it is, a bar showing how far along it
// is, and a button to cancel it. Hidden until started, and again once finished.
class ProgressPanel final : public UI::Component
{
public:
    ProgressPanel();

    // Shows the task with no progress yet. The Cancel button calls cancelTask.
    void start(std::string taskName, std::function<void()> cancelTask);
    void setProgress(double fraction);
    void finish();
    bool isRunning() const { return isVisible(); }

    void paint(UI::Graphics& g) override;
    void resized() override;

private:
    UI::Rect getBarArea() const;

    std::string task;
    std::function<void()> cancelTask = [] {};
    double progress = 0.0;
    UI::Button cancel {"Cancel"};
};
} // namespace EDrums::App
