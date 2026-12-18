# EDrumsEditor

An app for editing and quantizing multitrack drum recordings, built on
[eacp](https://github.com/eyalamirmusic/eacp) and
[MakeASound](https://github.com/eyalamirmusic/MakeASound). See `plan.md` for
the plan and milestones.

## What it does today

- Import multitrack drum WAVs and guide-track WAVs, by dropping them on the
  window or choosing them in a file chooser.
- The first file sets the project's sample rate; a file at any other rate is
  refused with a message saying why. The audio device opens at that rate.
- Play every track together with per-track mute, solo and gain; space bar or
  the Play button starts and stops, `|<` returns to the start.

## Build

```bash
cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Debug
cmake --build build
ctest --test-dir build --output-on-failure
```

CPM fetches eacp, MakeASound and their dependencies on the first configure. For
development against local eacp and MakeASound checkouts, build from a workspace
that sets `CPM_eacp_SOURCE` and `CPM_MakeASound_SOURCE` (see `CLAUDE.md`).
