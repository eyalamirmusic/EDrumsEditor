#include "PixelColumns.h"

namespace EDrums
{
namespace
{
bool hasColumns(const PixelColumns& columns) noexcept
{
    return columns.numPixels > 0 && !columns.frames.empty();
}

FrameCount divideRoundingUp(FrameCount numerator, FrameCount denominator) noexcept
{
    return (numerator + denominator - 1) / denominator;
}

FrameCount getColumnStartOffset(const PixelColumns& columns, int column) noexcept
{
    return (FrameCount) column * columns.frames.length / columns.numPixels;
}

// The last column starting at or before the frame at `offset`.
FrameCount getLastColumnStartingBy(const PixelColumns& columns,
                                   FrameCount offset) noexcept
{
    return divideRoundingUp((offset + 1) * columns.numPixels, columns.frames.length)
           - 1;
}

// The first column starting at or after the frame at `offset`.
FrameCount getFirstColumnStartingFrom(const PixelColumns& columns,
                                      FrameCount offset) noexcept
{
    return divideRoundingUp(offset * columns.numPixels, columns.frames.length);
}
} // namespace

double getFramesPerPixel(const PixelColumns& columns) noexcept
{
    if (!hasColumns(columns))
        return 0.0;

    return (double) columns.frames.length / (double) columns.numPixels;
}

FrameRange getColumnFrames(const PixelColumns& columns, int column) noexcept
{
    if (!hasColumns(columns) || column < 0 || column >= columns.numPixels)
        return {};

    auto start = getColumnStartOffset(columns, column);
    auto end = std::max(getColumnStartOffset(columns, column + 1), start + 1);

    return shifted(makeFrameRange(start, end), columns.frames.start);
}

ColumnRange getColumnsShowing(const PixelColumns& columns, FrameRange range) noexcept
{
    auto shown = getIntersection(range, columns.frames);

    if (!hasColumns(columns) || shown.empty())
        return {};

    auto startOffset = shown.start - columns.frames.start;
    auto endOffset = shown.end() - columns.frames.start;

    auto first = std::min(getLastColumnStartingBy(columns, startOffset),
                          getFirstColumnStartingFrom(columns, startOffset));
    auto end = std::min(getFirstColumnStartingFrom(columns, endOffset),
                        (FrameCount) columns.numPixels);

    return {.start = (int) first, .length = (int) (end - first)};
}
} // namespace EDrums
