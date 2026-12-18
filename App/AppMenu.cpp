#include "AppMenu.h"

namespace EDrums::App
{
namespace
{
Graphics::Menu makeViewMenu(TimelineView& timeline)
{
    using Graphics::MenuItem;

    auto menu = Graphics::Menu("View");

    menu.add(MenuItem::withAction(
        "Zoom In", [&timeline] { timeline.zoomIn(); }, Graphics::commandKey("=")));
    menu.add(MenuItem::withAction(
        "Zoom Out", [&timeline] { timeline.zoomOut(); }, Graphics::commandKey("-")));
    menu.add(MenuItem::withAction(
        "Zoom to Fit",
        [&timeline] { timeline.zoomToFit(); },
        Graphics::commandKey("0")));

    return menu;
}
} // namespace

Graphics::MenuBar makeMenuBar(MainView& view)
{
    auto bar = Graphics::MenuBar();

    bar.add(Graphics::standardApplicationMenu("EDrums Editor"));
    bar.add(makeViewMenu(view.getTimeline()));

    return bar;
}
} // namespace EDrums::App
