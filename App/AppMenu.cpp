#include "AppMenu.h"

namespace EDrums::App
{
namespace
{
Graphics::Menu makeEditMenu(MainView& view)
{
    using Graphics::MenuItem;

    auto menu = Graphics::Menu("Edit");

    menu.add(MenuItem::withAction(
        "Undo",
        [&view] { view.undo(); },
        Graphics::commandKey("z"),
        [&view] { return view.canUndo(); }));
    menu.add(MenuItem::withAction(
        "Redo",
        [&view] { view.redo(); },
        Graphics::commandShiftKey("z"),
        [&view] { return view.canRedo(); }));
    menu.addSeparator();
    menu.add(MenuItem::withAction("Split at Playhead (S)",
                                  [&view] { view.splitAtPlayhead(); }));
    menu.add(MenuItem::withAction("Delete Segment (Delete)",
                                  [&view] { view.deleteSelectedSegment(); }));

    return menu;
}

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
    bar.add(makeEditMenu(view));
    bar.add(makeViewMenu(view.getTimeline()));

    return bar;
}
} // namespace EDrums::App
