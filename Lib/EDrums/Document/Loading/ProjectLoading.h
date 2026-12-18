#pragma once

#include "TrackLoading.h"

namespace EDrums
{
// A project rebuilt from its document, ready to open, and what could not be
// restored as it was saved.
struct LoadedProject
{
    Project project;
    EditList edit;
    Vector<Hit> hits;

    // One message for each track that did not load, then one when the edit did
    // not fit the drum tracks that did.
    Vector<std::string> problems;
};

// Everything the document saved: its tracks through loadTracks, the tempo map
// and the MIDI file it came from, the grid, transient and quantize settings,
// the edit and the hits (remapHitTracks onto the tracks that loaded). A saved
// edit that is not valid for the loaded drum tracks' length is replaced by a
// fresh one covering them, and reported. Loads audio: message thread only.
LoadedProject loadProject(const ProjectDocument& document,
                          const FilePath& projectFile);

// What the user is told when the saved edit no longer fits the drum tracks.
std::string describeEditReset();
} // namespace EDrums
