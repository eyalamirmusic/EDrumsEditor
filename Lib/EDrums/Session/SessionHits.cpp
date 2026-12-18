#include "Session.h"

namespace EDrums
{
template <typename Change>
void Session::changeHits(std::string description, Change&& change)
{
    auto drumEdit = getDrumEdit();
    change(drumEdit.hits);
    commit(std::move(drumEdit), std::move(description));
}

void Session::wireAnalyser()
{
    analyser.onProgress = [this](double fraction)
    { onHitDetectionProgress(fraction); };

    analyser.onAnalysed = [this](const TransientAnalysis& analysis)
    { takeAnalysis(analysis); };

    analyser.onTrackRedetected = [this](int track, const Vector<Onset>& onsets)
    { takeTrackOnsets(track, onsets); };
}

bool Session::haveDetectedHits() const noexcept
{
    return hasDetectedHits(getHitMap());
}

bool Session::isValidHitIndex(int index) const noexcept
{
    return index >= 0 && index < getHits().size();
}

TrackToAnalyse Session::getTrackToAnalyse(int track) const
{
    auto& drumTrack = project.getTracks()[track];

    return {.audio = drumTrack.audio,
            .role = drumTrack.role,
            .onsets = drumTrack.onsets};
}

void Session::detectHits()
{
    auto tracks = Vector<TrackToAnalyse>();

    for (auto track = 0; track < project.getNumTracks(TrackKind::Drum); ++track)
        tracks.add(getTrackToAnalyse(track));

    if (!tracks.empty())
        analyser.analyse(std::move(tracks), project.getTransientSettings());
}

void Session::cancelHitDetection()
{
    analyser.cancel();
}

void Session::takeAnalysis(const TransientAnalysis& analysis)
{
    auto drumEdit = getDrumEdit();
    auto& hits = drumEdit.hits;

    hits.setAnalysis(analysis);

    for (auto track = 0; track < hits.getNumTracks(); ++track)
        hits.setOnsetSettings(track, project.getTracks()[track].onsets);

    if (isRestoringHits)
    {
        history.reset(std::move(drumEdit));
        isRestoringHits = false;
    }
    else
    {
        commit(std::move(drumEdit), "Detect hits");
    }

    onHitsDetected();
}

void Session::takeTrackOnsets(int track, const Vector<Onset>& onsets)
{
    if (track >= getHitMap().getNumTracks())
        return;

    auto& drumTrack = project.getTracks()[track];

    changeHits("Detect hits on " + drumTrack.name,
               [&](HitMap& hits)
               {
                   hits.setOnsetSettings(track, drumTrack.onsets);
                   hits.setTrackOnsets(track, onsets);
               });

    onHitsDetected();
}

void Session::setHitSettings(const HitSettings& settings)
{
    auto transientSettings = project.getTransientSettings();
    transientSettings.hits = settings;
    project.setTransientSettings(transientSettings);

    changeHits("Change hit settings",
               [&](HitMap& hits) { hits.setHitSettings(settings); });
}

bool Session::addHit(FrameCount sourcePosition)
{
    if (sourcePosition < 0 || sourcePosition >= getEditList().getSourceLength())
        return false;

    changeHits("Add hit", [&](HitMap& hits) { hits.addHit(sourcePosition); });
    return true;
}

bool Session::removeHit(int index)
{
    if (!isValidHitIndex(index))
        return false;

    changeHits("Delete hit", [&](HitMap& hits) { hits.removeHit(index); });
    return true;
}

bool Session::nudgeHit(int index, FrameCount offset)
{
    if (!isValidHitIndex(index) || offset == 0)
        return false;

    changeHits("Nudge hit", [&](HitMap& hits) { hits.nudgeHit(index, offset); });
    return true;
}

bool Session::setTriggerTrack(int index, int track)
{
    if (!isValidHitIndex(index) || getHits()[index].triggerTrack == track)
        return false;

    changeHits("Change trigger track",
               [&](HitMap& hits) { hits.setTriggerTrack(index, track); });
    return true;
}

Vector<HitQuantizePreview> Session::previewQuantize() const
{
    auto grid = project.getGrid();

    if (!grid)
        return {};

    return EDrums::previewQuantize(
        getHits(), getEditToQuantize(), *grid, project.getQuantizeSettings());
}

const EditList& Session::getEditToQuantize() const noexcept
{
    auto& drumEdit = getDrumEdit();
    return drumEdit.unquantizedEdit ? *drumEdit.unquantizedEdit : drumEdit.edit;
}

bool Session::quantize()
{
    auto grid = project.getGrid();

    if (!grid || getHits().empty())
        return false;

    auto& original = getEditToQuantize();
    auto result =
        quantizeHits(original, getHits(), *grid, project.getQuantizeSettings());

    if (!canReplaceEdit(result.edit))
        return false;

    commit({.edit = std::move(result.edit),
            .hits = getHitMap(),
            .unquantizedEdit = original,
            .quantizeWarnings = std::move(result.warnings)},
           "Quantize");
    return true;
}
} // namespace EDrums
