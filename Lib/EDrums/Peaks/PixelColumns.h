#pragma once

#include "../Core/Core.h"

namespace EDrums
{
using ColumnRange = eacp::Range<int>;

// A run of frames drawn across `numPixels` columns, left to right. Column i
// covers the frames from offset floor(i * length / numPixels) up to the next
// column's; zoomed in past one frame per column, a column covers the one
// frame it falls in, so no column is ever empty.
struct PixelColumns
{
    FrameRange frames;
    int numPixels = 0;
};

double getFramesPerPixel(const PixelColumns& columns) noexcept;

// Empty for a column outside the columns.
FrameRange getColumnFrames(const PixelColumns& columns, int column) noexcept;

// Every column that shows at least one frame of `range`.
ColumnRange getColumnsShowing(const PixelColumns& columns,
                              FrameRange range) noexcept;
} // namespace EDrums
