#pragma once

#include "TrackLoading.h"

namespace EDrums
{
// A project rebuilt from its document, ready to open, and what could not be
// restored as it was saved.
struct LoadedProject
{
    Project project;

    // Its hits hold the saved edits to them, waiting for detection to run
    // again when hitsWereDetected says it had.
    DrumEdit edit;
    bool hitsWereDetected = false;

    // One message for each track that did not load, then one when the edit did
    // not fit the drum tracks that did.
    Vector<std::string> problems;
};

// A hit map for the project's drum tracks, with their roles and onset settings
// and the project's transient settings, and nothing detected yet.
HitMap makeHitMap(const Project& project);

// Everything the document saved: its tracks through loadTracks, the tempo map
// and the MIDI file it came from, the grid, transient and quantize settings,
// the edit and what quantize started from, and the edits to the hits
// (restoreHitEdits onto the tracks that loaded). A saved edit that is not valid for the loaded drum tracks' length is
// replaced by a fresh one covering them, and reported. Loads audio: message
// thread only.
LoadedProject loadProject(const ProjectDocument& document,
                          const FilePath& projectFile);

// What the user is told when the saved edit no longer fits the drum tracks.
std::string describeEditReset();
} // namespace EDrums
