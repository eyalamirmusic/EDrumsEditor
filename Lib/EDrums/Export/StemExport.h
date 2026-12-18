#pragma once

#include <EDrums/Audio/Audio.h>
#include <EDrums/Edit/Edit.h>

#include <eacp/Core/Threads/ThreadPool.h>

#include <string>

namespace EDrums
{
enum class StemBitDepth
{
    Int24,
    Float32
};

// One track to export. Its original file is never written over. A guide plays
// untouched beside the edit, so its stem is its source as it is.
struct StemSource
{
    std::string name;
    SourceAudio audio;
    FilePath originalFile;
    ChannelSettings mix;
    bool isGuide = false;
};

// A plain aggregate, so it can be saved with the project.
struct StemExportOptions
{
    FilePath folder;

    // Each stem is "<track name><nameSuffix>.wav" in the folder.
    std::string nameSuffix = " (edited)";
    StemBitDepth bitDepth = StemBitDepth::Int24;
    bool overwriteExisting = false;

    // Scales each stem by the gain its track plays at (fader, mute and solo);
    // otherwise the stems are the raw edited sources.
    bool applyMix = false;
    bool includeGuides = false;
};

// Everything an export needs, as plain values: the drum tracks are rendered
// through the edit, at the project's rate, each with its source's channels.
struct StemExportRequest
{
    Vector<StemSource> sources;
    EditList edit;
    double sampleRate = 0.0;
    StemExportOptions options;
};

enum class StemStatus
{
    Written,
    Failed,
    Cancelled
};

struct StemResult
{
    bool succeeded() const noexcept { return status == StemStatus::Written; }

    std::string name;
    FilePath file;
    StemStatus status = StemStatus::Failed;

    // What the user is told when the stem was not written.
    std::string error;
};

// onProgress is called from the worker threads, one call at a time, with the
// fraction of all stems' frames written so far. shouldStop is polled from them
// all at once; once it returns true, every stem not yet written is abandoned.
struct StemExportMonitor
{
    std::function<void(double fraction)> onProgress = [](double) {};
    std::function<bool()> shouldStop = [] { return false; };
};

// Where the named track's stem goes: its name and the suffix, made legal for a
// file name, as a WAV file in the options' folder.
FilePath getStemFile(const StemExportOptions& options, std::string_view trackName);

// Writes one WAV stem per exported track, one task per track on the pool, and
// blocks until all are done; any thread, a pool thread included. A stem is
// written in blocks to a temporary name beside its target and renamed over it
// once complete, so a failed or cancelled stem leaves no file behind.
//
// A stem is refused, and nothing written for it, when it has no audio, is not
// at the project's rate, would replace any source's original file or another
// stem, or exists already and the options do not allow overwriting it.
//
// One result per exported track, in the order of the sources.
Vector<StemResult> exportStems(const StemExportRequest& request,
                               const StemExportMonitor& monitor = {});
Vector<StemResult> exportStems(const StemExportRequest& request,
                               const StemExportMonitor& monitor,
                               eacp::Threads::ThreadPool& pool);
} // namespace EDrums
