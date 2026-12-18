#pragma once

#include "MainView.h"

namespace EDrums::App
{
// The menu bar: the application menu and View (zoom in, out and to fit).
Graphics::MenuBar makeMenuBar(MainView& view);
} // namespace EDrums::App
