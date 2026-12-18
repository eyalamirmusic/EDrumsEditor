#pragma once

#include <eacp/Core/Core.h>
#include <MakeASound/MakeASound.h>
#include <MakeASound/Files/MakeASoundFiles.h>
#include <MakeASound/MSampler/MSampler.h>

#include <cstdint>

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

// A position or a length in sample frames, at the project's sample rate.
using FrameCount = std::int64_t;
} // namespace EDrums
