#pragma once

#include "MainView.h"

namespace EDrums::App
{
// The menu bar: the application menu, File (new, open, save, save as, export
// stems), Edit (undo, redo, split at the playhead, delete the selected segment)
// and View (zoom in, out and to fit).
Graphics::MenuBar makeMenuBar(MainView& view);
} // namespace EDrums::App
