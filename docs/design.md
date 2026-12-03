# PMM - Perpetual Motion Music

Project Design Document v0.3 - 3 December 2026 - Draft

(Copy kept in the repository. The Claude Doc "Perpetual Motion Music - Design Document" is where it is edited first; keep the two in step.)

## 1. Vision

PMM is a portable, offline, song-first music workstation for Android tablets. It is built for writing complete songs quickly: record or step in notes, build reusable patterns, arrange them into sections, and hear them played by realistic sampled instruments. It is a modern take on devices such as the Yamaha QY70, designed for a 10-11 inch tablet used in landscape.

PMM is not a synthesiser, a DAW replacement or a recording studio. It is a personal project, not planned for public release, but everything is built on open-source terms so it could be shared later.

## 2. Core Principles

- **Song first.** Composing complete songs is the focus.
- **Reusable patterns.** A pattern is written once and used many times.
- **Patterns of different lengths.** Patterns are any whole number of bars. They do not loop by themselves; the arranger places and repeats them on a shared timeline (for example, a 2-bar drum pattern repeated 4 times under an 8-bar melody pattern).
- **Instruments separate from composition.** Notes say what to play; instruments say how it sounds. Changing an instrument never changes the music.
- **Few taps.** Create pattern, enter notes, add to section, play. No deep settings screens.
- **Offline.** No internet needed after install. Projects are saved locally.

## 3. Decisions Made

**Platform and input**

- Reference device: OnePlus Pad (10-11 inch), landscape.
- Android tablet first; phones and foldables later. Windows, Linux, macOS and embedded devices (FM-1) are future targets.
- Input from the touchscreen only. No external MIDI in early versions.
- Latency is not a concern because PMM is the only audio app running.

**Music model**

- Pattern length: whole bars, any number of bars.
- Time signature and tempo can change per section.
- Editing a pattern changes it everywhere it is used. A separate "Copy pattern" action creates an independent version for one specific use.
- A pattern reference (a pattern placed in the song) holds: repeat count, transpose, start offset, mute and velocity scaling.
- Each track can use a different instrument in different sections, so fewer tracks are needed.
- 8 tracks to start, with the design allowing more later.
- The drum track follows the General MIDI drum note map.

**Editing**

- Version 1: step entry.
- Later: full piano roll (zoom, multi-select, drag editing, velocity display).

**Sounds**

- A core traditional set, not full General MIDI: piano, bass, strings, drums, guitars, organs, brass and leads.
- Free and open source, with the ability to load your own WAV files.
- Velocity-layered samples are wanted later; the instrument format must allow for them from the start.

**Licensing**

- Open-source licensing throughout, so sharing later is legal.

**Added in v0.3**

- Sections are reusable like patterns. The song is an ordered list of section references; editing a section changes every use, and Copy section makes an independent version.
- A pattern with the wrong time signature is blocked from a section. Trim to fit makes a trimmed copy of the pattern, used in that spot; the original and its links are untouched.
- Time signatures offered: 3/4, 4/4, 6/8, 12/8, plus 5/4 and 7/4. More can be added later.
- Undo/redo and a mixer page (per-track volume, pan, mute, solo) are in the MVP. Effects wait for a later version.
- Sounds start with free sample libraries, plus your own WAVs through the instrument folder format.
- App name: Perpetual Motion Music (short name PMM). Android package ID: io.github.paulf707code.pmm.
- Development is tablet-first after a one-time Windows setup, and several AI tools may work on the project (section 10.1).

**Decided since**

- First instrument list: acoustic drum kit, electric fingered bass, electric slap bass, piano, electric piano, Hammond organ, string section, synth pad, synth lead, acoustic guitar, clean electric guitar, overdriven electric guitar, brass section.
- Volume and pan belong to the track for the whole song.
- Each section has an expression control (a secondary volume) so sections can be balanced against each other, applied on top of the track volumes.
- Step resolutions: from quarter notes down to 32nd notes, including triplets. No swing in the first version.
- Reference tablet: the original OnePlus Pad.

## 4. Architecture

### 4.1 Layers

```text
Song
└─ Section list (ordered)
   └─ Section: name, length in bars, time signature, tempo
      └─ Track slots (8, expandable)
         ├─ Instrument for this section
         └─ Pattern references (position, pattern, repeat, transpose, offset, mute, velocity)
            └─ Pattern: length in bars, note events
```

Example:

```text
Verse (8 bars, 4/4, 100 bpm)
  Drums   : Pattern "Verse Groove" (2 bars) x4
  Bass    : Pattern "Verse Bass" (4 bars) x2
  Melody  : Pattern "Verse Melody" (8 bars) x1
```

### 4.2 Timing model

- Music time is stored in ticks, with 480 ticks per quarter note.
- Pattern notes are stored relative to the start of their pattern: start tick, length, pitch, velocity.
- The arranger resolves a pattern reference into absolute song positions at playback time.
- Tempo and time signature belong to the section. The tempo changes instantly at a section boundary. Sections are reusable: the song is an ordered list of section references, editing a section changes every use, and a Copy section action makes an independent version. A pattern whose time signature does not match its section is blocked; Trim to fit makes a trimmed copy of the pattern at the section length and uses that copy.
- Playback runs inside the audio engine so timing is sample-accurate and not affected by the UI.

### 4.3 Tracks and voices

- Each track has: volume, pan, mute, solo, polyphony limit.
- Instrument assignment is per section, so it lives on the track slot inside a section.
- Planned polyphony: drum kit with many simultaneous voices, organ or piano up to 6 notes, guitar up to 6, brass 3, leads 1-2.
- The engine uses a shared pool of voices (aim for 64 to 128 total) with each track's limit applied and the oldest note stolen when full. This is comfortable for sample playback on a OnePlus Pad.

### 4.4 Instruments

An instrument is a folder containing WAV files and a small description file (JSON) that says:

- which sample plays for which note range (key zones),
- which sample plays for which velocity range (velocity layers, optional in v1),
- loop points for sustained sounds such as organ and strings,
- a simple envelope (attack and release).

This format is deliberately simple, open and ours, so that your own WAV files can be dropped in. Converters from SF2 or SFZ files can be added later.

## 5. Sound Engine - Recommendation

Options considered:

1. **FluidSynth (SoundFont/SF2).** Free (LGPL), mature, supports velocity layers. Downsides: your own WAVs must first be turned into an SF2 with a separate tool, and it is harder to tailor to PMM's needs.
2. **An existing SFZ player library.** Open format that maps WAVs to keys and velocities, but Android support and size of the dependency need checking.
3. **A small custom sampler (recommended).** Written in C++ on top of Google's Oboe audio library (open source, Apache 2.0). Plays WAVs at the right pitch, handles voices, loops and envelopes, and loads PMM's own instrument format directly.

**Recommendation:** option 3. A basic sampler is a modest amount of code, gives full control, makes "drop in your own WAVs" natural, and can add velocity layers later without changing the file format. The engine core is kept free of Android-specific code so it can be reused on desktop; only the thin audio-output layer changes per platform.

Free sample sources must be checked individually for licence (CC0 and CC-BY are the easiest to live with). Your own recordings avoid the question entirely.

## 6. Application Stack - Recommendation

- **App and UI:** Kotlin with Jetpack Compose (Google's modern Android UI toolkit).
- **Audio engine and sequencer:** C++ called from Kotlin through the NDK, using Oboe for audio output.
- **Project files:** JSON with a version number, human-readable and easy to upgrade. Instruments are separate folders referenced by name.
- **Export:** offline WAV render, faster than real time, using the same engine.
- **Tooling:** Android Studio (free) on a Windows PC for one-time setup only. Day-to-day work happens on the tablet through GitHub and cloud builds (section 10.1).

Note: the engine, project format and instrument format will carry over to desktop ports. The tablet UI would need to be rebuilt for each desktop platform.

## 7. User Interface (Landscape, 10-11 inch)

MVP screens:

- **Arranger:** sections along the top, tracks down the side, pattern blocks on a grid. Tap to place, drag to repeat, long-press for transpose, offset and mute.
- **Pattern editor:** a step grid (pitch rows by time columns) with selectable resolution from quarter notes down to 32nd notes, including triplets. This is the foundation of the later piano roll.
- **Instrument picker:** choose the instrument for a track within a section.
- **Transport bar:** play, stop, tempo, position, always visible.
- **Project screen:** new, open, save, export WAV.

Also in the MVP: a mixer page and undo/redo. Later: piano roll, automation lanes, effects.

## 8. MVP Scope

- 8 tracks, with sample playback from the core instrument set
- Pattern creation, step editing, copy pattern
- Arranger with sections, per-section tempo and time signature, per-section instruments
- Pattern reference options: repeat, transpose, offset, mute, velocity scaling
- Mixer page (per-track volume, pan, mute, solo) and undo/redo
- Save and load projects
- WAV export
- User WAV import through the instrument folder format

## 9. Roadmap

- Piano roll with real-time recording
- Velocity-layered samples
- More than 8 tracks
- Effects (reverb first), then automation
- MIDI file import and export, then external MIDI
- Instrument editing inside the app
- Phone and foldable layouts; desktop ports; embedded (FM-1)

## 10. Repository and Workflow

You will not need to learn Git deeply. The plan:

- A **private** GitHub repository now, made public later only after checking sample licences.
- Use **GitHub Desktop** (a point-and-click app) for saving versions, or the Git tools built into Android Studio.
- Proposed layout:

```text
pmm/
├─ app/          Android app (Kotlin, Compose)
├─ engine/       C++ sampler and sequencer
├─ docs/         design documents
├─ instruments/  small example instruments
├─ LICENSE
└─ README.md
```

- **Licence:** Apache 2.0 for the code (permissive, matches Oboe, allows sharing later). Each sample instrument keeps its own licence noted in its folder.
- Large sample files stay out of the main repository (or use Git LFS) to keep it small.
- Claude in chat can write the code files and explain each step. Once the repository exists, Claude Code (which works directly inside a project folder) is the smoother way to build and change the code.

### 10.1 Tablet-first workflow

A Windows PC is used once for setup. After that, day-to-day work happens on the OnePlus Pad.

- The code, design documents and instrument descriptions live in the private repository PaulF707-Code/pmm.
- Every change to the main branch starts a cloud build (GitHub Actions) that publishes an installable APK on the repository's Releases page. Install it on the tablet, test, and report back.
- Changes are made by AI tools, or by hand in github.dev (GitHub's browser editor), then reviewed and approved in the GitHub mobile app or the browser.
- Automated tests for the engine and sequencer run on every build, so a faulty change fails before it reaches the tablet.
- A debug signing key is stored in the private repository so each new APK installs over the last one without losing saved projects. This is for private use only and is replaced by a proper key for any public release.

**Using several AI tools**

- All shared context lives in the repository: docs/design.md and AGENTS.md (CLAUDE.md points to it).
- One tool works on one area at a time (engine, UI, instruments, documents), and each change goes on its own branch for review.
- The design document is the source of truth; if a tool changes the design, the document is updated in the same change.

## 11. Build Plan

- **Milestone 0 - Setup:** one Windows session to create the project, push it to the private GitHub repository, add the cloud build, and install the first APK on the OnePlus Pad.
- **Milestone 1 - Sound:** tap a button, hear a sampled note through Oboe at the correct pitch.
- **Milestone 2 - Polyphony:** multiple voices, envelope, loops, drum kit on the GM map.
- **Milestone 3 - Sequencer:** play a hard-coded pattern at a set tempo with transport controls.
- **Milestone 4 - Data model:** songs, sections, tracks, patterns and references; save and load.
- **Milestone 5 - Step editor.**
- **Milestone 6 - Arranger.**
- **Milestone 7 - Instruments:** load from folders, user WAV import, per-section instrument changes.
- **Milestone 8 - Export and polish:** WAV export, per-track mixer, undo and redo.

## 12. Outstanding Questions

**Sounds**

1. Do you already have any of your own WAV recordings, and what format are they (44.1 or 48 kHz, 16 or 24 bit)? Sustained sounds such as organ, strings and pads need loop points.

**Music model**

2. Should a section's expression be set once on the section, or separately each time the section is placed in the song? Recommended: a default on the section that each placement can override.
3. Is there a maximum song length or number of patterns to design around?

**Workflow**

4. Which other AI tools do you plan to use, so AGENTS.md covers them?
5. What Android version does the tablet show under Settings, About tablet?

## 13. Changes from Earlier Drafts

- Merged the QY70-style songwriting spec with the PMM v0.1 outline.
- Per-pattern tempo override replaced by per-section tempo and time signature.
- Mixer, effects sends and automation moved out of the MVP.
- MIDI sequencing replaced by MIDI file support on the roadmap; external MIDI not needed yet.
- Instrument assignment moved from track to track-per-section.
- Sound engine recommendation added (custom sampler on Oboe).

**Changes in v0.3**

- Sections made reusable; time-signature rules and Trim to fit added.
- Mixer page and undo/redo moved into the MVP.
- Tablet-first workflow added: one-time Windows setup, GitHub cloud builds, browser editing, several AI tools.
- App name and package ID settled.
- Outstanding questions rewritten; answered ones removed.
