#pragma once

#include "ProjectDocument.h"

namespace EDrums
{
// The whole project as a project file at `projectFile` saves it: its tracks,
// timing and settings, the drum edit and the hits. Quantize settings are saved
// only once the user chose them.
ProjectDocument toDocument(const Project& project,
                           const EditList& edit,
                           const Vector<Hit>& hits,
                           const FilePath& projectFile);
} // namespace EDrums
