# Changelog

## 1.0.0 — 2026-12-23
- Built and tested on Windows x64 (MSVC, GitHub Actions) and Linux x64: 0 errors, tests 0 failures.
- CI: Windows + Linux only, newest installed Visual Studio.
- Live modulation ring on main-view knobs (set value → modulated value).
- MIDI Program Change selects presets (factory first, then user presets).
- Release scripts: macOS (codesign, pkg, notarization), Windows (Inno Setup), Linux (install).
- CMake: version 1.0.0; consistent defines for `TAPECRAFT_MINIMAL_LINUX_DEPS`.

## 0.9.1 — 2026-12-20/21
- First authorised Linux x64 build (GCC 13, JUCE 8.0.15): VST3, Standalone, tests, demo renderer; 0 errors.
- Clang 18 build check: 0 errors; tests 0 failures.
- Gain-staging fixes after measuring renders (Classic auto-gain, granular normalisation, Cinema space, Unity Sum N^-0.75).
- GUI fixes: value formatting, VU meter geometry (centred, clipped to the housing), reels, labels.
- Added `Tools/DemoRenderer.cpp` (demo audio + screenshots).

## 0.9.0 — 2026-12-20
- Initial complete source: three engines, mixer, routing, send matrix, master effects, mod matrix,
  morph, randomize, MIDI learn, presets, custom GUI, tests, documentation.
