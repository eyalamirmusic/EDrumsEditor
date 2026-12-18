#pragma once

#include <eacp/Core/Core.h>
#include <MakeASound/MakeASound.h>
#include <MakeASound/Files/MakeASoundFiles.h>
#include <MakeASound/MSampler/MSampler.h>

#include "../Types/Frames.h"

namespace EDrums
{
using EA::Array;
using EA::makeOwned;
using EA::OwnedVector;
using EA::OwningPointer;
using EA::Span;
using EA::Vector;

using eacp::Callback;
using eacp::FilePath;

namespace MS = MakeASound;
} // namespace EDrums
