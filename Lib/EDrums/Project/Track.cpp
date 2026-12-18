#include "Track.h"

namespace EDrums
{
std::string getKindName(TrackKind kind)
{
    return kind == TrackKind::Drum ? "Drums" : "Guide";
}
} // namespace EDrums
