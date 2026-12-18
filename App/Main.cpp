#include "AppMenu.h"

namespace EDrums::App
{
constexpr auto refreshRateHz = 30;

Graphics::WindowOptions makeWindowOptions()
{
    return {.title = "EDrums Editor",
            .width = 1280,
            .height = 760,
            .minWidth = 900,
            .minHeight = 480};
}

Vector<std::string> getArgumentsAfterProgram()
{
    auto arguments = Apps::commandLineArgs();

    if (!arguments.empty())
        arguments.removeAt(0);

    return arguments;
}

// The session, its window and the timer that keeps the transport display and
// the window title current. Destroyed in reverse: the window and view go before
// the session they show. Opens the files named on the command line.
struct EditorApp
{
    EditorApp()
    {
        host.root.onTitleChange = [this](const std::string& title)
        { window.setTitle(title); };
        Apps::setQuitHandler([this] { return host.root.allowQuit(); });

        Graphics::setApplicationMenuBar(makeMenuBar(host.root), window);
        host.root.openLaunchFiles(parseLaunchFiles(getArgumentsAfterProgram()));
    }

    Session session;
    UI::HostFor<MainView> host {{.fontPointSize = 13.f, .focusRoot = true}, session};
    Graphics::Window window {host, makeWindowOptions()};
    Threads::Timer refreshTimer {[this] { host.root.refresh(); }, refreshRateHz};
};
} // namespace EDrums::App

int main(int argc, char* argv[])
{
    return eacp::Apps::run<EDrums::App::EditorApp>(argc, argv);
}
