#include "MainView.h"

namespace EDrums::App
{
constexpr auto refreshRateHz = 30;

Graphics::WindowOptions makeWindowOptions()
{
    return {.title = "EDrums Editor",
            .width = 960,
            .height = 600,
            .minWidth = 720,
            .minHeight = 400};
}

// The session, its window and the timer that keeps the transport display
// current. Destroyed in reverse: the window and view go before the session
// they show.
struct EditorApp
{
    Session session;
    UI::HostFor<MainView> host {{.fontPointSize = 13.f, .focusRoot = true}, session};
    Graphics::Window window {host, makeWindowOptions()};
    Threads::Timer refreshTimer {[this] { host.root.refresh(); }, refreshRateHz};
};
} // namespace EDrums::App

int main()
{
    return eacp::Apps::run<EDrums::App::EditorApp>();
}
