# AGENTS.md - Instructions for AI tools working on PMM

Applies to any AI coding tool (Claude, Claude Code, or others).

## Read first

- `docs/design.md` is the source of truth. If a request conflicts with it, stop and ask, or update the design document in the same change.
- The owner is Paul (GitHub: PaulF707-Code). He is new to Android development and to GitHub. Explain steps in plain language, give exact click paths, and explain any jargon.
- Day-to-day work happens on an Android tablet (OnePlus Pad) with no PC. The app's own interface must also work by touch alone, in landscape, on a 10-11 inch screen.

## Project summary

Perpetual Motion Music (PMM) is an offline, song-first music workstation. Songs are built from reusable patterns arranged into reusable sections, played by sampled instruments. It is not a synthesiser or a DAW.

## Tech stack

- App and UI: Kotlin and Jetpack Compose (`app/`), package `io.github.paulf707code.pmm`, minimum SDK 26.
- Audio engine and sequencer: C++17 in `engine/` (added at Milestone 1), using Google's Oboe for audio output. Keep the engine free of Android-specific code so it can be reused on desktop.
- Project files: versioned JSON. Instruments: folders of WAV files plus a JSON description (key zones, velocity layers, loop points, envelope).

## Repository layout

```text
app/          Android app (Kotlin, Compose)
engine/       C++ sampler and sequencer (from Milestone 1)
docs/         design documents
instruments/  small example instruments
.github/      cloud build recipe
```

## Rules

1. **Small changes.** One area per change (engine, interface, instruments, documents). Work on a branch and open a pull request.
2. **Cloud build only.** Assume nobody can run a local build. Double-check imports, Gradle syntax and file paths before handing work over. The pull request must pass the build.
3. **Complete files.** When giving the owner files to paste, give whole files with their full paths, not fragments.
4. **No secrets.** Never commit passwords, tokens or personal data. The one exception is `debug.keystore`, which is committed deliberately for private testing.
5. **Licences.** Add no dependency without checking its licence. Allowed: Apache-2.0, MIT, BSD, CC0. Anything else: ask first. Record each dependency in `docs/licences.md`.
6. **Samples.** Only CC0, CC-BY, or the owner's own recordings. Each instrument folder carries a licence note.
7. **Audio thread.** No memory allocation, locks, file access, network access or logging inside the audio callback.
8. **Tests.** Engine and sequencer logic needs unit tests. The build runs `./gradlew testDebugUnitTest`.
9. **No restructuring.** Do not rename or reorganise the repository without asking.
10. **Keep docs current.** If behaviour changes, update `docs/design.md` in the same change.

## Domain rules (summary - see docs/design.md)

- Hierarchy: Song, Sections, Tracks, Pattern references, Patterns. Sections and patterns are reusable; editing one changes every use. Separate Copy actions make independent versions.
- Time is stored in ticks, 480 per quarter note. Pattern notes are relative to the start of their pattern.
- Patterns are whole bars, any number. They do not loop by themselves; the arranger places and repeats them.
- Tempo and time signature belong to the section. Time signatures offered: 3/4, 4/4, 6/8, 12/8, 5/4, 7/4.
- A pattern whose time signature does not match its section is blocked. A Trim to fit action cuts it to size.
- A pattern reference holds: repeat count, transpose, start offset, mute, velocity scaling.
- Instrument assignment is per track, per section. 8 tracks to start, design for more.
- The drum track follows the General MIDI drum note map.
- MVP: step entry, mixer page (volume, pan, mute, solo), undo and redo, WAV export. Piano roll, effects, MIDI and velocity layers come later.

## Current milestone

Milestone 0: the starter app builds in the cloud and installs on the tablet. Update this line as milestones complete.

## Definition of done

- The build passes, including tests.
- The design document matches the code.
- The owner has plain-language instructions for anything he needs to do by hand.
