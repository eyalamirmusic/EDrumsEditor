#include "AppMenu.h"

namespace EDrums::App
{
namespace
{
Graphics::Menu makeFileMenu(MainView& view)
{
    using Graphics::MenuItem;

    auto menu = Graphics::Menu("File");

    menu.add(MenuItem::withAction(
        "New", [&view] { view.newProject(); }, Graphics::commandKey("n")));
    menu.add(MenuItem::withAction(
        "Open...", [&view] { view.openProject(); }, Graphics::commandKey("o")));
    menu.addSeparator();
    menu.add(MenuItem::withAction(
        "Save", [&view] { view.saveProject(); }, Graphics::commandKey("s")));
    menu.add(MenuItem::withAction(
        "Save As...",
        [&view] { view.saveProjectAs(); },
        Graphics::commandShiftKey("s")));
    menu.addSeparator();
    menu.add(MenuItem::withAction(
        "Export Stems...",
        [&view] { view.exportStems(); },
        Graphics::commandKey("e"),
        [&view] { return view.canExportStems(); }));

    return menu;
}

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
    menu.add(MenuItem::withAction("Delete Hit or Segment (Delete)",
                                  [&view] { view.deleteSelection(); }));

    return menu;
}

Graphics::Menu makeGrooveMenu(MainView& view)
{
    using Graphics::MenuItem;

    auto menu = Graphics::Menu("Groove");

    menu.add(MenuItem::withAction(
        "Detect Hits",
        [&view] { view.detectHits(); },
        Graphics::commandKey("d"),
        [&view] { return view.canDetectHits(); }));
    menu.add(MenuItem::withAction(
        "Quantize",
        [&view] { view.quantize(); },
        Graphics::commandKey("u"),
        [&view] { return view.canQuantize(); }));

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
    bar.add(makeFileMenu(view));
    bar.add(makeEditMenu(view));
    bar.add(makeGrooveMenu(view));
    bar.add(makeViewMenu(view.getTimeline()));

    return bar;
}
} // namespace EDrums::App
