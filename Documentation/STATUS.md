# Implementation status report

**Update 2026-12-23 — v1.0.0 built and tested on Windows x64 and Linux x64:**
* Linux x64 (local, GCC 13.3): all targets built, 0 errors; TapecraftTests 0 failures.
* GitHub Actions run 51396859547 (commit 431960a): **Windows x64** (Visual Studio 18 / MSVC 14.52) and
  **Linux x64** (Ubuntu 22.04, full system dependencies): VST3 + Standalone + tests built, 0 errors;
  TapecraftTests **0 failures on both**. Artefacts: `TAPECRAFT-Windows-x64`, `TAPECRAFT-Linux-x64`.
* macOS intentionally not built (by decision). Windows/Linux still need pluginval, DAW tests and listening.
* The v1.0.0 additions listed below are therefore now compiled and covered by the automated tests on
  Windows and Linux (the modulation ring is GUI drawing and has not been looked at visually yet).

**Update 2026-12-23 — version 1.0.0 source completion:**
* Added: live modulation ring on main-view knobs, MIDI Program Change → preset, release/packaging
  scripts (macOS codesign + pkg + notarization, Windows Inno Setup, Linux install), CHANGELOG.
* These additions were written after the last verified build and have **not been compiled yet**.
  Everything else is the code that was built and tested on 2026-12-20/21.

**Update 2026-12-21 — Clang check:** plugin (VST3) and tests also built with Clang 18 (the compiler
family used on macOS): 0 errors, 226 warnings (mostly int→float conversions in GUI drawing code, harmless),
tests 0 failures.

**Update 2026-12-20 — Linux x64 build authorised and done:**
* Configured and built with JUCE 8.0.15, GCC 13.3, CMake 3.28, Ninja: **VST3, Standalone, TapecraftTests,
  TapecraftDemo** — first compile had zero errors.
* `TapecraftTests`: **119 test sections, 0 failures** (parameters, 8 engine masks × all routings,
  latency for Off/2x/4x/8x, feedback/granular/limiter safety, every factory preset, 5 sample rates × 6
  block sizes, mono layout, state round-trip).
* VST3 `moduleinfo.json` generated (plugin instantiates); Standalone launched and rendered on a virtual display.
* Demo audio rendered offline through the real processor (`Tools/DemoRenderer.cpp`); GUI screenshots
  captured from the real editor. Gain staging of Classic auto-gain, granular normalisation, Cinema space
  and Unity Sum was corrected after measuring the renders.
* Still **not done**: Windows/macOS builds, pluginval / VST3 validator / auval, DAW tests, listening
  calibration by ear, CPU profiling, audio-device playback (this machine has no ALSA headers/sound card).

Everything else below remains as written: "not validated" now means "builds and passes automated tests
on Linux, but not yet validated by ear / in DAWs / on other platforms". Categories used:

* **Implemented — not validated**: complete code path, every control connected; awaiting compilation, tests and listening.
* **Partial**: works, but simpler than the brief describes (detail given).
* **Not implemented**: absent; listed so nothing is hidden.

Expect a first compile pass to surface typos / API mismatches; the code was reviewed statically only
(identifier cross-checks, parameter-ID checks, API signature review against JUCE 8).

## Core framework
| Item | Status | Notes |
|---|---|---|
| CMake project, VST3 / AU / Standalone, Win / macOS (Intel, ARM, Universal) / Linux | Implemented — not validated | AAX: prepared option only (needs SDK) |
| Parameter system (358 params, stable IDs, single table) | Implemented — not validated | |
| Lock-free GUI ↔ audio communication | Implemented — not validated | atomics + SPSC FIFOs |
| Sub-block control rate (64 samples), smoothing | Implemented — not validated | |
| Latency reporting, constant across routing | Implemented — not validated | see LATENCY.md |
| Oversampling Off/2x/4x/8x | Implemented — not validated | Classic magnetic stage + Master Saturation only |
| Low Latency Mode | Implemented — not validated | removes Experimental instability & tape stop |
| 64-bit processing | Partial | double for filter states, hysteresis solver, accumulators; audio buffers float |
| SIMD | Partial | no hand-written SIMD; relies on compiler auto-vectorisation |
| Denormal protection | Implemented — not validated | `ScopedNoDenormals`, DC blockers, sanitising |

## Engine 1 — CLASSIC
| Item | Status | Notes |
|---|---|---|
| 5 machine profiles, 5 formulations, 3 speeds, width, track format, NAB/IEC, alignment | Implemented — not validated | coefficients are design targets, not measurements of real machines |
| Record → tape → playback architecture | Implemented — not validated | |
| Jiles–Atherton hysteresis (RK2, oversampled) | Implemented — not validated | not a validated physical model of any specific tape |
| Bias, saturation, hysteresis, compression, headroom | Implemented — not validated | |
| Head bump, gap loss, HF roll-off, LF loss | Implemented — not validated | |
| Wow, flutter, speed instability, Tape Stop / Start | Implemented — not validated | |
| Noise, modulation noise, hum, crosstalk, dropouts, wear/age | Implemented — not validated | |
| Print-through | Partial | post-echo only (pre-echo would require ~1 s look-ahead latency) |
| Full Track format | Implemented — not validated | sums to mono (authentic, may surprise users) |

## Engine 2 — EXPERIMENTAL
| Item | Status | Notes |
|---|---|---|
| Tape degradation (all 9 parameters) | Implemented — not validated | tempo-synced dropouts on a fixed 1/16 grid |
| Magnetic instability (all 12 parameters, 6 LFO shapes, sync) | Implemented — not validated | ±7 ms deviation range |
| Granular processor (all 15 parameters) | Implemented — not validated | 48 voices, 6 s buffer; crossfade = Tukey taper |
| Glitch mode | Implemented — not validated | |
| Freeze / Reverse / Half / Double / Loop / Infinite / Tape Stop-Start | Implemented — not validated | |
| Magnetic feedback (7 parameters + safety governor) | Implemented — not validated | single band filter |
| Spectral processor (8 functions) | Implemented — not validated | phase vocoder; frequency shift resolution = 1 FFT bin (~23 Hz @ 48 kHz); 2048-sample wet latency, uncompensated |

## Engine 3 — TAPE CINEMA
| Item | Status | Notes |
|---|---|---|
| Cinematic space (all 10 functions) | Implemented — not validated | 8-line FDN |
| Infinite sustain (8 parameters) | Implemented — not validated | |
| Spectral atmosphere (7 functions) | Implemented — not validated | shares the phase-vocoder engine |
| 4 texture layers × 9 controls | Implemented — not validated | |
| Time evolution (9 parameters, DAW sync) | Implemented — not validated | |

## Mixer, routing, sends, master
| Item | Status | Notes |
|---|---|---|
| Engine mixer (on/mute/solo/level/input/pan/width/dry-wet/meters) | Implemented — not validated | |
| Parallel / Serial (6 orders) / Hybrid (6 topologies), click-free switching | Implemented — not validated | Hybrid is a fixed set of 6 topologies, not a free routing graph |
| Send matrix: 4 sends + master, pre/post, on/off, shared buses | Implemented — not validated | |
| Saturation / EQ alternative routing | Not implemented | they are master inserts only |
| Reverb (7 modes, 9 params), Delay (7 modes, 10 params), Modulation (6, 7), Spatial (6), Saturation (4, 7), EQ (13) | Implemented — not validated | shimmer interval fixed at +12 st |
| Master volume, look-ahead limiter, peak/RMS meters, clip LED, mono, bypass, A/B | Implemented — not validated | sample-peak limiter (not true-peak) |

## Modulation, morph, randomize, presets, MIDI
| Item | Status | Notes |
|---|---|---|
| Mod matrix: 8 sources, 8 slots, amount, polarity, sync, on/off, 62 destinations | Implemented — not validated | rates are per source (global), not per slot |
| Modulation visual feedback | Implemented — not compiled | main-view knobs show a petrol-blue ring from the set value to the live modulated value; matrix page shows source activity |
| Morph A ↔ B | Implemented — not validated | knobs show the live set, the interpolated state is heard |
| Randomize / Mutate / intensity / locks / scopes / undo | Implemented — not validated | one-level undo (toggles undo/redo) |
| Presets: factory (26), user, save, save as, rename, delete, import, export, categories, search, favorites, prev/next | Implemented — not validated | |
| MIDI Learn / Unlearn / CC assignment, automation | Implemented — not validated | |
| MIDI Program Change → preset | Implemented — not compiled | program n loads entry n of the preset list (factory first, then user) |

## GUI
| Item | Status | Notes |
|---|---|---|
| Main view (header, 3 engines, mixer, send matrix, routing diagram, reels, master FX, master out) | Implemented — not validated | never rendered; layout coordinates may need visual tuning |
| Custom LookAndFeel, knobs, faders, LEDs, VU meters, displays, reels | Implemented — not validated | no bitmap assets; everything is vector-drawn |
| Scaling 50–150 % | Implemented — not validated | |
| Advanced View (every parameter, mod matrix, morph/random, settings, MIDI map) | Implemented — not validated | pages are generated grids: functional, less styled than the main view |
| Preset browser | Implemented — not validated | |

## Tests & tooling
| Item | Status |
|---|---|
| Unit / integration tests (parameters, all engine × routing combinations, latency, feedback & granular safety, limiter, presets, state, SR/block changes, mono) | **Executed on Linux: 0 failures** |
| CI (GitHub Actions, manual trigger, Windows x64 + Linux x64) | **Run: both green** |
| pluginval / VST3 validator / auval | Not run |
| Release scripts (macOS sign/pkg/notarize, Windows Inno Setup, Linux install) | Written — never run |

## Known limitations / risks to check first after authorisation
1. Windows (MSVC) and macOS (Clang/Xcode) compilers have not seen the code yet.
2. All tonal calibration (levels, curves, machine differences) needs listening tests and measurement.
3. CPU cost with all engines + 8x oversampling at 192 kHz is unmeasured.
4. GUI layout was designed numerically on a 1500 × 1000 canvas and needs a visual pass.
5. Trademarked machine/tape names must be cleared before commercial release.
