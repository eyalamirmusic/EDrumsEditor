#include "StemExport.h"
#include "StemWriting.h"

#include <mutex>
#include <optional>

namespace EDrums
{
namespace
{
// A stem either refused up front, with its result, or ready to write.
struct PlannedStem
{
    StemResult refused;
    std::optional<StemToWrite> toWrite;
};

// Adds up the frames every stem writes and reports them as one fraction, in
// order, one call at a time.
class ExportProgress
{
public:
    ExportProgress(const StemExportMonitor& monitorToUse, FrameCount totalToUse)
        : monitor(monitorToUse)
        , total(std::max(totalToUse, FrameCount(1)))
    {
    }

    bool addFrames(FrameCount frames)
    {
        report(frames);
        return !shouldStop();
    }

    void finish() { report(0, true); }

    bool shouldStop() const { return monitor.shouldStop(); }

private:
    void report(FrameCount frames, bool finished = false)
    {
        auto lock = std::scoped_lock(mutex);
        written += frames;
        monitor.onProgress(finished ? 1.0 : (double) written / (double) total);
    }

    const StemExportMonitor& monitor;
    const FrameCount total;
    FrameCount written = 0;
    std::mutex mutex;
};

bool isExported(const StemSource& source, const StemExportOptions& options)
{
    return !source.isGuide || options.includeGuides;
}

bool isAnyTrackSoloed(Span<const StemSource> sources)
{
    for (auto& source: sources)
        if (source.mix.soloed)
            return true;

    return false;
}

std::string findSourceProblem(const StemSource& source, double sampleRate)
{
    if (source.audio == nullptr)
        return eacp::Strings::format("{} has no audio to export.", source.name);

    if (source.audio->getSampleRate() != sampleRate)
        return eacp::Strings::format("{} is at {}, not the project's {}.",
                                     source.name,
                                     formatSampleRate(source.audio->getSampleRate()),
                                     formatSampleRate(sampleRate));

    return {};
}

bool isOriginalFile(const FilePath& file, Span<const StemSource> sources)
{
    for (auto& source: sources)
        if (!source.originalFile.empty()
            && (file == source.originalFile
                || eacp::Files::isSameFile(file, source.originalFile)))
            return true;

    return false;
}

std::string findTargetProblem(const FilePath& file,
                              const StemExportRequest& request,
                              Span<const PlannedStem> earlierStems)
{
    if (isOriginalFile(file, request.sources))
        return eacp::Strings::format(
            "{} is an original recording and is never written over.",
            file.fileName());

    for (auto& earlier: earlierStems)
        if (earlier.toWrite && earlier.toWrite->file == file)
            return eacp::Strings::format("Another track already exports to {}.",
                                         file.fileName());

    if (!request.options.overwriteExisting && eacp::Files::exists(file))
        return eacp::Strings::format("{} already exists.", file.fileName());

    return {};
}

std::string findFolderProblem(const FilePath& folder)
{
    if (folder.empty())
        return "No export folder was chosen.";

    if (!eacp::Files::createDirectories(folder))
        return eacp::Strings::format("The folder {} could not be created.",
                                     folder.str());

    return {};
}

EditList getEditFor(const StemSource& source, const EditList& edit)
{
    if (source.isGuide)
        return EditList((FrameCount) source.audio->getNumFrames());

    return edit;
}

PlannedStem planStem(const StemSource& source,
                     const StemExportRequest& request,
                     Span<const PlannedStem> earlierStems,
                     const std::string& folderProblem,
                     bool anySoloed)
{
    auto& options = request.options;
    auto file = getStemFile(options, source.name);
    auto problem = folderProblem;

    if (problem.empty())
        problem = findSourceProblem(source, request.sampleRate);

    if (problem.empty())
        problem = findTargetProblem(file, request, earlierStems);

    if (!problem.empty())
        return {.refused = {.name = source.name, .file = file, .error = problem}};

    auto gain = options.applyMix ? getAudibleGain(source.mix, anySoloed) : 1.f;

    return {.toWrite = StemToWrite {.name = source.name,
                                    .audio = source.audio,
                                    .edit = getEditFor(source, request.edit),
                                    .gain = gain,
                                    .file = file,
                                    .bitDepth = options.bitDepth,
                                    .sampleRate = request.sampleRate}};
}

Vector<PlannedStem> planStems(const StemExportRequest& request)
{
    auto folderProblem = findFolderProblem(request.options.folder);
    auto anySoloed = isAnyTrackSoloed(request.sources);
    auto stems = Vector<PlannedStem>();

    for (auto& source: request.sources)
        if (isExported(source, request.options))
            stems.add(planStem(source, request, stems, folderProblem, anySoloed));

    return stems;
}

FrameCount getTotalFrames(Span<const PlannedStem> stems)
{
    auto total = FrameCount(0);

    for (auto& stem: stems)
        if (stem.toWrite)
            total += stem.toWrite->edit.getTimelineLength();

    return total;
}

StemResult writeUnlessStopped(const StemToWrite& stem, ExportProgress& progress)
{
    if (progress.shouldStop())
        return makeStemResult(stem, StemStatus::Cancelled);

    return writeStem(
        stem, [&progress](FrameCount frames) { return progress.addFrames(frames); });
}
} // namespace

FilePath getStemFile(const StemExportOptions& options, std::string_view trackName)
{
    auto name = std::string(trackName) + options.nameSuffix + ".wav";
    return options.folder / eacp::Files::legalFileName(name);
}

Vector<StemResult> exportStems(const StemExportRequest& request,
                               const StemExportMonitor& monitor)
{
    return exportStems(request, monitor, eacp::Threads::ThreadPool::shared());
}

Vector<StemResult> exportStems(const StemExportRequest& request,
                               const StemExportMonitor& monitor,
                               eacp::Threads::ThreadPool& pool)
{
    auto stems = planStems(request);
    auto results = Vector<StemResult>(stems.size());
    auto progress = ExportProgress(monitor, getTotalFrames(stems));
    auto group = eacp::Threads::TaskGroup(pool);

    for (auto index = 0; index < stems.size(); ++index)
    {
        if (!stems[index].toWrite)
        {
            results[index] = stems[index].refused;
            continue;
        }

        group.submit(
            [&, index]
            {
                results[index] = writeUnlessStopped(*stems[index].toWrite, progress);
            });
    }

    group.wait();

    if (!progress.shouldStop())
        progress.finish();

    return results;
}
} // namespace EDrums
