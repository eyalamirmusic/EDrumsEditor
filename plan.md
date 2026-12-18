# EDrumsEditor: Plan

An app for editing and quantizing multitrack drum recordings, built on eacp and MakeASound.

## Scope for the first version
- Import multitrack drums as WAV only, plus one or more optional guide tracks (also WAV).
- The project's sample rate is the rate of its source files, and the audio device and exports use that same rate.
  - Every imported file must have that rate. A file with a different rate is refused with a clear message.
  - Resampling comes later.
- Guide tracks can be muted and soloed, but not edited.
- Tempo: either a fixed BPM and time signature, or a tempo map imported from a MIDI file.
- Platforms: macOS and Windows first.
  - All code stays cross-platform, with platform-specific code isolated as eacp and MakeASound already do, so more platforms can be added later.

## Starting point
- Template: ESeq (a sequencer built on eacp and MakeASound). Reuse its CMake/CPM setup, Find modules, Lib + App + Tests layout and AudioEngine pattern.
- Develop in a workspace containing eacp, MakeASound and EDrumsEditor, so all three build from the local checkouts (MSWorkspace is an example).
- Already available:
  - from MakeASound: audio device I/O, WAV reading and writing, MIDI file parsing with a TempoMap
  - from eacp: native and GPU UI, file drag-and-drop, timers and threads
  - from Miro: JSON reflection, used to save projects
- Still to build or bring in:
  - an FFT (chowdsp_fft, as ESeq uses)
  - undo/redo
  - a waveform peak cache and waveform view
  - a timeline UI

## Core model
- Original audio is never altered. Every drum track keeps its source file untouched.
- The whole drum group shares one edit list: segments, each with a source range, a timeline position and fade-in and fade-out lengths.
- Every edit changes this list, so all drum tracks move together by construction and stay phase-coherent.
- Guide tracks are outside the group. They play from their original position and are never cut.
- The grid comes from the tempo map, which is either built from the fixed BPM or imported from MIDI.
- Undo/redo keeps snapshots of the edit list. The list is small, so whole snapshots are cheap and simple.

## Transient detection and choosing the best track
- Find onsets on each track separately: spectral flux finds them, and a high-resolution energy check places each one precisely. Sensitivity is set per track.
- Each track gets a role: kick, snare, tom, hats, overheads or room. Close mics get priority.
- Measure each overhead and room mic's fixed delay once, by cross-correlating it with the close mics. Distance makes a hit reach those mics later, and this keeps the delay from being taken for a separate hit.
- Group onsets from all tracks that fall within about 20–40 ms of each other into one hit.
- The cut point for a hit is the earliest confident close-mic onset, minus a small pre-roll. That puts the cut where the snare actually happens, not where it reaches the overheads.
- Hits are shown on the timeline. The user can add, delete or nudge a hit, and change which track triggers it.

## Quantize and closing gaps
- Slice at every hit, then move each segment toward its grid line. Controls: strength, a capture window, and swing/groove.
- Closing gaps: lengthen the earlier segment's tail to meet the next segment, using more of its original audio. Overlaps are trimmed the same way. No time-stretching.
- Crossfade at every join: a short equal-power fade placed just before the next transient, so the attack stays clean.
- Safety checks:
  - Warn when a fill would play past the next hit's original audio, which would sound like a double hit.
  - Limit how long a fill can be.

## Playback and export
- The audio engine plays the edit list in real time, with fades accurate to the sample.
- A worker thread reads audio ahead, and the audio callback never locks.
- Export renders the edited drum tracks to WAV stems at the project's sample rate.
- The project is saved as JSON that refers to the original WAV files.

## Milestones
1. Skeleton: the workspace, an app window, WAV import with the sample-rate check, and multitrack playback with mute, solo and gain.
2. Timeline: waveforms, zoom and scroll, track headers, a tempo and grid ruler, and MIDI tempo-map import.
3. Shared edit list: manual split, move and fades applied to all drum tracks at once, with undo.
4. Transients: onset detection, grouping into hits, choosing the best track, and a UI for editing hits.
5. Quantize: closing gaps and crossfades, checked against real multitrack sessions.
6. Finish: export, saving and loading projects, polish, and checks on macOS and Windows.

## Later
- Resampling and mixed sample rates
- Formats other than WAV
- Editable guide tracks
- More platforms
