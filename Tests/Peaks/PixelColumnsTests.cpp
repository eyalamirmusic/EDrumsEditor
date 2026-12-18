#include <EDrums/Peaks/PixelColumns.h>

#include <NanoTest/NanoTest.h>

using namespace nano;
using namespace EDrums;

namespace PixelColumnsTests
{
ColumnRange findColumnsShowingOneByOne(const PixelColumns& columns, FrameRange range)
{
    auto first = -1;
    auto end = -1;

    for (auto column = 0; column < columns.numPixels; ++column)
    {
        if (!overlaps(getColumnFrames(columns, column), range))
            continue;

        if (first < 0)
            first = column;

        end = column + 1;
    }

    if (first < 0)
        return {};

    return {.start = first, .length = end - first};
}

bool columnsTileTheirFrames(const PixelColumns& columns)
{
    auto expectedStart = columns.frames.start;

    for (auto column = 0; column < columns.numPixels; ++column)
    {
        auto frames = getColumnFrames(columns, column);

        if (frames.start != expectedStart || frames.empty())
            return false;

        expectedStart = frames.end();
    }

    return expectedStart == columns.frames.end();
}

auto tEvenSplit = test("PixelColumns/splitsEvenlyWhenTheFramesDivide") = []
{
    auto columns =
        PixelColumns {.frames = makeFrameRange(500, 1500), .numPixels = 10};

    check(getFramesPerPixel(columns) == 100.0);
    check(getColumnFrames(columns, 3) == makeFrameRange(800, 900));
    check(columnsTileTheirFrames(columns));
};

auto tUnevenSplit = test("PixelColumns/roundsColumnStartsDown") = []
{
    auto columns = PixelColumns {.frames = makeFrameRange(0, 10), .numPixels = 3};

    check(getColumnFrames(columns, 0) == makeFrameRange(0, 3));
    check(getColumnFrames(columns, 1) == makeFrameRange(3, 6));
    check(getColumnFrames(columns, 2) == makeFrameRange(6, 10));
};

auto tZoomedIn = test("PixelColumns/zoomedInColumnsCoverTheFrameTheyFallIn") = []
{
    auto columns = PixelColumns {.frames = makeFrameRange(20, 24), .numPixels = 8};

    for (auto column = 0; column < 8; ++column)
        check(getColumnFrames(columns, column)
              == FrameRange {.start = 20 + column / 2, .length = 1});
};

auto tOutside = test("PixelColumns/outsideColumnsAndRangesAreEmpty") = []
{
    auto columns = PixelColumns {.frames = makeFrameRange(0, 100), .numPixels = 10};

    check(getColumnFrames(columns, -1).empty());
    check(getColumnFrames(columns, 10).empty());
    check(getColumnsShowing(columns, makeFrameRange(100, 200)).empty());
    check(getColumnsShowing(PixelColumns {}, makeFrameRange(0, 10)).empty());
};

auto tShowing =
    test("PixelColumns/columnsShowingARangeMatchAColumnByColumnSearch") = []
{
    auto layouts = {
        PixelColumns {.frames = makeFrameRange(0, 1000), .numPixels = 7},
        PixelColumns {.frames = makeFrameRange(-30, 70), .numPixels = 100},
        PixelColumns {.frames = makeFrameRange(5, 12), .numPixels = 40},
        PixelColumns {.frames = makeFrameRange(1000, 1013), .numPixels = 13}};

    for (auto& columns: layouts)
        for (auto start = columns.frames.start - 3; start < columns.frames.end() + 3;
             ++start)
            for (auto length = 1; length < 40; length += 3)
            {
                auto range = FrameRange {.start = start, .length = length};
                check(getColumnsShowing(columns, range)
                      == findColumnsShowingOneByOne(columns, range));
            }
};
} // namespace PixelColumnsTests
