#include <EDrums/Groove/Groove.h>

#include <NanoTest/NanoTest.h>

using namespace nano;
using namespace EDrums;

namespace QuantizeAnchorsTests
{
auto tAnchors = test("QuantizeAnchors/cutAtEachCutPointAlignedByPosition") = []
{
    auto hits = Vector<Hit> {{.position = 1000, .cutPoint = 520},
                             {.position = 9000, .cutPoint = 8520}};

    auto anchors = toQuantizeAnchors(hits);

    check(anchors
          == Vector<QuantizeAnchor> {{.cut = 520, .onset = 1000},
                                     {.cut = 8520, .onset = 9000}});
    check(toQuantizeAnchors({}).empty());
};
} // namespace QuantizeAnchorsTests
