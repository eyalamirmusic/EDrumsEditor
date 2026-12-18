#include <EDrums/Timeline/Timeline.h>

#include <NanoTest/NanoTest.h>

using namespace nano;
using namespace EDrums;

namespace HitMarkersTests
{
constexpr auto sourceLength = FrameCount {100'000};

Hit makeHit(FrameCount position, int triggerTrack = 0)
{
    return {.triggerTrack = triggerTrack,
            .position = position,
            .cutPoint = position - 480};
}

TimeAxis makeAxis()
{
    auto axis = TimeAxis();
    axis.setWidth(1000.f);
    axis.setContentLength(sourceLength);
    axis.setFramesPerPoint(100.0);
    return axis;
}

auto tUnedited = test("HitMarkers/anUneditedListShowsHitsWhereTheyWereRecorded") = []
{
    auto hits = Vector<Hit> {makeHit(10'000), makeHit(30'000, 2)};

    auto markers = placeHitMarkers(hits, EditList(sourceLength));

    check(markers.size() == 2);
    check(markers[0]
          == HitMarker {.hit = 0, .cut = 9'520, .onset = 10'000, .triggerTrack = 0});
    check(markers[1].triggerTrack == 2);
};

auto tMoved = test("HitMarkers/aMovedSegmentCarriesItsHits") = []
{
    auto edit = EditList(sourceLength);
    edit.split(29'520);
    edit.moveSegment(1, 500);

    auto markers = placeHitMarkers({makeHit(10'000), makeHit(30'000)}, edit);

    check(markers[0].onset == 10'000);
    check(markers[1].onset == 30'500);
    check(markers[1].cut == 30'020);
};

auto tCutSegment = test("HitMarkers/theSegmentCutAtAHitPlacesIt") = []
{
    auto edit = EditList(sourceLength);
    edit.split(29'520);
    edit.setTimelineEnd(0, 40'000);
    edit.moveSegment(1, -200);

    auto markers = placeHitMarkers({makeHit(30'000)}, edit);

    check(markers[0].onset == 29'800);
};

auto tRemoved = test("HitMarkers/hitsTheEditDoesNotPlayHaveNoMarker") = []
{
    auto edit = EditList(sourceLength);
    edit.split(20'000);
    edit.remove(0);

    auto markers = placeHitMarkers({makeHit(10'000), makeHit(30'000)}, edit);

    check(markers.size() == 1);
    check(markers[0].hit == 1);
};

auto tFind = test("HitMarkers/findsTheNearestMarkerWithinTheTolerance") = []
{
    auto axis = makeAxis();
    auto markers =
        placeHitMarkers({makeHit(10'000), makeHit(11'000)}, EditList(sourceLength));

    check(findHitMarkerAt(markers, axis, axis.frameToX(10'100), 4.f) == 0);
    check(findHitMarkerAt(markers, axis, axis.frameToX(10'900), 4.f) == 1);
    check(findHitMarkerAt(markers, axis, axis.frameToX(10'500), 4.f) == -1);
};
} // namespace HitMarkersTests
