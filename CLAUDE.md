# CLAUDE.md

Guidance for Claude Code in this repository.

## Project

EDrumsEditor is a C++20 desktop app for editing and quantizing multitrack drum
recordings. `plan.md` is the product plan and its milestones; build only what
the current milestone asks for, and lay code out so the next ones slot in.

It is built on two libraries, and uses them rather than re-implementing what
they already do:

- **eacp** (`eacp-core`, `eacp-ui`): app lifecycle, windows, the GPU component
  UI and its widgets, file drag-and-drop (`UI::FileDropTarget`), file choosers
  (`Apps::chooseFilesAsync`), alerts (`Apps::showAlert`), timers, threads,
  strings and files. Read `eacp/Docs/Toolbox.md` before writing any helper.
- **MakeASound**: the audio device (`DeviceManager`, `Engine`, `Processor`),
  WAV reading and writing (`MakeASoundFiles`: `WavReader`, `WavWriter`,
  `FileSource`, `FileSink`), immutable audio-thread-safe samples
  (`MSampler::Sample`, `loadWav`, `makeMessageThreadPtr`), realtime helpers
  (`SPSCQueue`, `Smoother`), MIDI files and `TempoMap`.

## Build

Develop in the workspace `~/Code/EDrumsWorkspace`, which builds eacp,
MakeASound and EDrumsEditor from sibling checkouts. **Configure from the
workspace root, never from this directory**: configuring here fetches eacp and
MakeASound from GitHub instead of using the local checkouts.

Miro (JSON reflection) is a workspace sibling too, `Miro` on `main`, set with
`CPM_Miro_SOURCE`. EDrumsEditor has no Find module for it: eacp and MakeASound
each fetch it under CPM name `Miro`, `eacp-core` links it publicly, and the
override makes both use the one checkout.

```bash
cd ~/Code/EDrumsWorkspace
cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Debug
cmake --build build
ctest --test-dir build --output-on-failure
```

The app is `build/EDrumsEditor/App/EDrumsEditor.app` (macOS) or
`build\EDrumsEditor\App\EDrumsEditor.exe` (Windows). A standalone build of this
repo alone (CI, another machine) works the same from this directory and fetches
the dependencies at the `GIT_TAG`s in `CMake/Find*.cmake`.

Options: `EDRUMS_ENABLE_TESTS`, `EDRUMS_ENABLE_APP` (both ON),
`EDRUMS_UNITY_BUILD` (OFF; keep it off so `compile_commands.json` stays per
file).

## Layout

```
Lib/EDrums/<Module>/   one static library per module, target edrums-<module>
App/                   the app: Main.cpp and its UI components
Tests/<Module>/        one NanoTest executable per module, <Module>Tests
Tests/TestSupport/     helpers the suites share (test buffers, WAV files)
CMake/                 Find modules (CPM), EDrumsTargetSetup.cmake
```

- A module is declared with `edrums_add_module(<Module> SOURCES ... PUBLIC ...)`
  (`CMake/EDrumsTargetSetup.cmake`). The include root is `Lib/`: consumers write
  `#include <EDrums/Audio/Audio.h>`; inside a module, include siblings as
  `"Name.h"` and other folders as `"../Folder/Name.h"`. Every source file is
  listed in its module's `CMakeLists.txt`.
- Modules depend in one direction: `Core` <- `Edit` <- `Audio` <- `Project` <-
  `Session`.
  Model and engine logic live in `Lib` with no UI so they are testable; UI lives
  in `App`.
- Namespace `EDrums` (the app's components in `EDrums::App`). `MS` is
  `MakeASound`. Shared aliases (`Vector`, `Span`, `OwningPointer`, `FilePath`,
  `FrameCount`) are in `Core/Utils/Common.h`; add new ones there.

### Modules

- **Core**: `Types/Frames.h` (the shared time vocabulary every module builds
  on: `FrameCount`, `FrameRange` = `eacp::Range<FrameCount>`, `makeFrameRange`,
  `getIntersection`, `overlaps`, `shifted`, `clampPosition`, seconds/frames
  conversion), `Common.h` (aliases, the eacp and MakeASound umbrellas) and
  `TimeFormat` (positions and sample rates for display).
- **Edit**: the drum group's shared edit (milestone 3's model). `Segment`
  (source range, timeline start, fades), `EditList` (the sorted segments one
  edit gives every drum track: split, move, fades, head and tail trims against
  the source, `isValid`), equal-power `Fades`, `renderChannel` (realtime
  render of a timeline block through a `SourceReader`, such as
  `BufferSourceReader` over a `SourceAudio`'s buffer) and the generic
  snapshot `UndoHistory<T>`. Depends on Core only, so Audio can use it.
- **Audio**: `AudioFile` (`readWavFormat`, `loadWav` into `SourceAudio`, an
  `MSampler::SamplePtr`), `Mixing/ChannelSettings` (gain in dB, mute, solo, and
  the pure `getAudibleGain` rule), `Mixing/SourceRendering` (source-to-output
  channel mapping and per-frame gain helpers), `Engine/MultitrackPlayer` (the
  `MS::Processor` that plays every source from one shared position: each
  `PlayerSource` that `followsEdit` (drums) through the one shared `EditList`
  via `renderChannel`, the rest (guides) as recorded; playback length is
  `getPlaybackLength`; a new edit list while playing crossfades in from the
  old one), `Engine/TransportFade` (the few-ms equal-power fade around play,
  stop and seek, so the transport never clicks), `Engine/Crossfade` (the
  equal-gain crossfade between edit lists) and
  `Engine/AudioEngine` (the player on the default output device).
- **Peaks**: the waveform peak cache the timeline draws from. `PeakCache`
  (min, max and RMS mip levels per channel; exact `getPeak` for any source
  range, falling back to the samples when zoomed in), `PixelColumns` (which
  frames each pixel column covers), `PeakSegment`/`addSegmentPeaks` (a source
  range placed on the timeline, drawn into its columns), `buildPeakCache`
  (synchronous, any thread) and `AsyncPeakBuilder` (builds on the shared
  thread pool, reports progress and the finished `PeakCachePtr` on the message
  thread).
- **Export** (on `Audio` and `Edit`, not `Session`, so it takes plain
  inputs): `StemExport` (`exportStems`: a `StemExportRequest` of
  `StemSource`s, the shared `EditList`, the project rate and
  `StemExportOptions` becomes one WAV stem per drum track, guides untouched
  when asked, 24-bit or float, one pool task per track, streamed in blocks to
  a `.part` file renamed into place; refuses originals and existing files;
  `StemExportMonitor` for progress and cancellation; `getStemFile` for the
  naming), `StemWriting` (`writeStem`, one stem) and `AsyncStemExporter`
  (progress and per-stem `StemResult`s on the message thread, the
  `AsyncPeakBuilder` shape).
- **Project** (on `Audio`, `Timing`, `Transients`, `Quantize`): `Track` (drum
  or guide, name, mix, `DrumRole` guessed from the file name, `OnsetSettings`),
  `SampleRate` (the project-rate rule and its message) and `Project` (import
  with the sample-rate check; drum tracks first, then guides; a track's index
  is its mixer channel), the song's `TempoMap` and the MIDI file it came from
  (120 bpm in 4/4 until set), `GridSettings` (division, swing; `getGrid` at
  the project rate), `TransientSettings` and the quantize settings the user
  chose (`getQuantizeSettings` falls back to `getDefaultQuantizeSettings`).
  Everything a project file saves but the edit and the hits.
- **Session** (on `Project`, `Document`, `Export`): `Session` ties a `Project`
  to an `AudioEngine`: imports, keeps the player's sources, channels and edit
  list in step, opens the device at the project rate, runs the transport. It
  owns a `DrumEdit` (the edit list, the `HitMap`, the pre-quantize edit and
  quantize's warnings) in one `UndoHistory<DrumEdit>`, restarted when drum
  tracks are imported or a project is opened; every edit (`splitAt`,
  `moveSegments`, `setSegmentFades`, `removeSegment`, or a whole list through
  `applyEdit(list, description)`) is one undo step and reaches the player at
  once. `SessionHits.cpp`: `detectHits` (background, one "Detect hits" step;
  the detection after opening a project restores hits without a step),
  `addHit`/`removeHit`/`nudgeHit`/`setTriggerTrack`/`setHitSettings` (each a
  step), role changes re-detect everything and onset-settings changes
  re-detect that track (roles and onset settings live on the tracks, like
  the mix, and are not undoable). `quantize` always starts from
  `getEditToQuantize` (the edit before the last quantize, while quantized),
  as does `previewQuantize`. Project files: `newProject`, `open(LoadedProject)` (adopts a project
  already loaded), `loadProject(file)` (an `OpenResult`: an error leaves the
  session as it was; problems list what did not load) and `saveProject(file)`;
  `hasUnsavedChanges` is set by every change and cleared by saving or opening.
  `makeStemExportRequest` hands Export every track and the edit.
  `AudioOutput::None` leaves the device closed so tests render the player
  directly.
- **Timing** (on `Core` only): `TempoMap` (piecewise-constant tempo and meter
  changes; quarter notes to and from seconds, frames and `BarPosition`s, each
  computed from its own segment so nothing drifts; `TempoMap::fixed`),
  `MidiTempoMap` (`makeTempoMap` / `loadMidiTempoMap` on MakeASound's MIDI
  file and its `TempoMap`), `Grid` (a `GridDivision`'s lines with bar and beat
  kinds over a `FrameRange`, the nearest line, swing) and `BarFormat`
  ("12.3.2"). Musical positions are quarter notes from the song's start.
- **Spectral** and **Transients** (offline analysis, no UI; Transients needs
  only `Audio`): `Spectral::FFT` (chowdsp_fft behind aligned buffers),
  `crossCorrelate`, `makeHannWindow`. `Onsets/OnsetDetection` (`detectOnsets`:
  spectral flux peaks placed to the sample, per-track `OnsetSettings`),
  `Roles/DrumRole` (close vs ambient, trigger priority, `guessRoleFromName`),
  `Delay/AmbientDelay` (an ambient mic's delay by cross-correlation),
  `Hits/` (`groupIntoHits`, `HitSettings`, and the pure edits `addHit`,
  `removeHit`, `nudgeHit`, `setTriggerTrack`) and `Analysis/TransientAnalysis`
  (`analyseTransients`: every track in parallel on eacp's thread pool, with a
  `TransientAnalysisMonitor` for progress and stopping).
- **Quantize** (on `Edit` and `Timing`): `QuantizeSettings` (strength, capture
  window, crossfade, longest fill, minimum segment length, all in frames;
  `getDefaultQuantizeSettings`), `QuantizeAnchor` (a hit's cut and onset in
  source frames; the hits module adapts to it), `getQuantizeOffset` and the
  pure `quantize` (slices at each cut, moves each hit's onset toward its grid
  line, fills or trims the earlier tail with its own audio and crossfades in
  the hit's pre-roll; joins between hits that moved alike stay bit-exact) with
  its `QuantizeWarning`s (double hit, fill too long, hit too close). Segment
  cutting and tail moves reuse `getHeadUpTo`, `getTailFrom` and
  `withTimelineEnd` from `Edit/Model/Segment.h`.
- **Document** (on `Project`, `Edit`, `Timing`, `Transients`, `Quantize`): the
  project file, `.edrums` JSON written with Miro. `Model/` holds the reflected
  `ProjectDocument` (`version`, sample rate, tracks, edit, tempo, grid,
  transient settings, the hit edits as `HitEditsDocument` (whether hits were
  detected, the user's `HitChange`s and added hits; detection runs again on
  load and the edits are re-applied), the pre-quantize edit, quantize
  settings once changed), kept apart from
  the runtime types; each area converts with overloaded `toDocument` /
  `fromDocument` (the edit through `EditList::fromSegments`). `Files/`:
  `FileReference` (each WAV relative to the project file and absolute, resolved
  relative first) and `ProjectFile` (`saveProjectFile`, atomic;
  `loadProjectFile` / `parseProjectDocument`, errors as values, refusing a newer
  `currentDocumentVersion`). `Model/ProjectConversion` (`toDocument` of a whole
  `Project` with its `DrumEdit`). `Loading/TrackLoading` (`loadTracks` into
  a `Project` with each track's name, role, onset settings and mix, reporting
  missing files and rate mismatches with Project's message) and
  `Loading/ProjectLoading` (`loadProject`: a `LoadedProject` of the project,
  its settings and a `DrumEdit` whose edit is fresh, and reported, when it no
  longer fits the drum tracks; `restoreHitEdits` remaps trigger tracks of
  tracks that did not load; `hitsWereDetected` asks Session to detect again).
- **Timeline** (on `Edit`, `Peaks`, `Timing`; no UI): the timeline view's
  testable maths. `TimeAxis` (frames to x and back, zoom around an anchor,
  scroll limits, page-follow), `LaneLayout` (lane spans, vertical scroll, lane
  under a point), `SegmentHitTest` (fade handles, edges and bodies of the
  edit's segments), `SegmentDrag` (`applyDrag` from the edit the drag began
  with, `snapDragFrame` to the grid, `findDraggedSegment`, undo
  descriptions), `HitMarkers` (where the edit plays each hit's cut and onset,
  preferring the segment cut at the hit; `findHitMarkerAt`), `RulerMarks` (grid lines
  thinned by spacing, bar label stride, round time ticks), `LanePeaks`
  (segments to `PeakSegment`s and the per-column peaks cached per zoom) and
  `TimingLabels` (bpm parsing, signature and division names).
- **Groove** (on `Transients` and `Quantize`; what Session and the UI call):
  `HitMap` (the kit's hits as a value: per-track roles and onset settings,
  detected onsets shared between copies, and the user's edits kept as
  `HitChange`s and added positions so they survive a re-analysis, a re-detected
  track or a regroup), `AsyncTransientAnalyser` (a whole analysis or one
  track's re-detection on the thread pool, delivered on the message thread;
  the `AsyncPeakBuilder` pattern), `toQuantizeAnchors` / `quantizeHits` and
  `previewQuantize` (each hit's planned offset and whether it is captured),
  `DrumEdit` (what Session's undo history and the project file hold).
  Defaults go together: a 10 ms pre-roll holds quantize's 5 ms crossfade and
  lets a hit move up to 5 ms later than the one before without a double hit.

The app (`App/`): `MainView` holds the `TransportBar`, the `TempoBar` (fixed
bpm and signature, MIDI tempo import, grid division), the `QuantizePanel`
(Detect Hits / Cancel with progress, Snap, Preview, Quantize, hit and warning
counts; strength, capture window, swing, crossfade and longest fill sliders)
and the `TimelineView`: `TrackList` headers (`TrackRow`: mix, and for drums
role and sensitivity) beside `TrackLanes` (waveforms, grid, segments, editing
drags; `TrackLanesHits.cpp` draws hit markers, the quantize preview's arrows
and warning flags and handles the marker strip: click adds, drag nudges,
Shift/right-click sets the trigger track, Delete removes the selected hit),
the `TimelineRuler` and the playhead. Edits go through `Session`.
`AppMenu` has File (New, Open, Save, Save As, Export Stems on Cmd+N/O/S/
Shift+S/E), Edit (Undo/Redo on Cmd+Z / Cmd+Shift+Z) and Groove (Detect Hits
Cmd+D, Quantize Cmd+U). `MainView` asks before
New or Open loses unsaved changes, keeps the window title ("Song* - EDrums
Editor") through `onTitleChange`, and runs the `AsyncStemExporter` with a
`ProgressPanel` (task name, bar, Cancel) over the transport bar's right side.
`AppDialogs` wraps eacp's choosers and alerts. `LaunchFiles` opens
`EDrumsEditor a.wav b.wav --guide click.wav --tempo song.mid`, or
`EDrumsEditor song.edrums`. Quitting asks about unsaved changes through
`Apps::setQuitHandler` (macOS only); closing the window does not ask yet, since
eacp's window close cannot be refused.

Every session change the UI makes ends in `MainView::showEdit`, which pushes
the edit, hits, warnings and (when Preview is on) the quantize preview to the
timeline.

## Realtime rules

- The audio callback (`Processor::process`, everything it calls) never
  allocates, locks, frees or throws. Mark it `noexcept`.
- The message thread talks to the audio thread through a MakeASound
  `SPSCQueue` of commands, as `MultitrackPlayer` does; the audio thread
  publishes state back through atomics. Latest-value state (channel settings)
  goes through lock-free atomics instead of the queue, and a command the queue
  has no room for waits on the message thread until there is, replacing any
  waiting command of its kind, so the latest of each always arrives and the
  backlog stays bounded.
- Anything the audio thread holds by `shared_ptr` is made with
  `MS::MSampler::makeMessageThreadPtr` (or is an `MSampler::Sample`), so the
  audio thread never drops the last reference.

## Code style

The eacp and MakeASound style:

- Modern C++20 and RAII. `auto` for every variable, never for function return
  types.
- No comments unless they are needed: name functions so the code documents
  itself. Header comments describe what a class or function promises, threads
  included.
- Everything that does not allocate is `noexcept`. Sizes and indices are `int`;
  frame positions and lengths are `FrameCount`.
- Give `std::function` members a no-op default so call sites invoke them
  without null checks.
- Prefer eacp/MakeASound helpers and types (`Vector`, `OwnedVector`,
  `Strings::format`, `FilePath`, `TemporaryFile`, `Maths::nearlyEqual`) over
  hand-rolled ones and over the std equivalents.
- Platform-specific code goes in per-platform files (`Name-macOS.mm`,
  `Name-Windows.cpp`) selected in CMake, never `#if` in shared code.
- `.clang-format`: Allman, 4 spaces, 85 columns, pointer left. Run
  `clang-format -i` on every edited file.

## Tests

NanoTest, one executable per module, every case registered with CTest. A case
is named `Group/whatItChecks`. Test sources keep their helpers inside a
namespace named after the file so a unity build never collides. Tests that need
files write them with `TestSupport/TestAudio.h` (`writeWav`,
`writeConstantWav`) into `eacp::TemporaryFile`s, since ctest runs cases in
parallel processes.

## Git

- Commit messages are plain sentences in the past tense ("Added ...",
  "Fixed ..."), with no attribution lines.
- Claude must never be the author, committer or co-author of a commit, and
  never adds a `Co-Authored-By` or "Generated with" line.
- Commit and push only when the user asks.
