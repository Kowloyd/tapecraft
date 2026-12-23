# Build instructions

> **Do not run any of these steps until compilation has been explicitly authorised.**
> The project never downloads anything by itself; all dependencies are supplied locally.

## Common prerequisites

* CMake ≥ 3.22
* A local JUCE **8.0.x** checkout (tested API level: JUCE 8). Place it at `External/JUCE`
  (e.g. as a git submodule) or pass `-DTAPECRAFT_JUCE_DIR=/path/to/JUCE`.
* C++17 compiler.

Options:

| Option | Default | Meaning |
|---|---|---|
| `TAPECRAFT_JUCE_DIR` | `External/JUCE` | JUCE source directory |
| `TAPECRAFT_BUILD_TESTS` | `ON` | Build the `TapecraftTests` console app |
| `TAPECRAFT_BUILD_AAX` | `OFF` | Add AAX (needs `TAPECRAFT_AAX_SDK_DIR`, Avid agreement, PACE signing) |
| `CMAKE_OSX_ARCHITECTURES` | host | `arm64;x86_64` for a Universal Binary |

## Windows x64 (Visual Studio 2022)

```bat
cmake -B build -G "Visual Studio 17 2022" -A x64 -DTAPECRAFT_JUCE_DIR=C:\dev\JUCE
cmake --build build --config Release --target Tapecraft_VST3 Tapecraft_Standalone
```
Output: `build\Tapecraft_artefacts\Release\VST3\TAPECRAFT.vst3` → copy to `C:\Program Files\Common Files\VST3`.

## macOS (Xcode 15+), Intel, Apple Silicon or Universal

```bash
cmake -B build -G Xcode -DTAPECRAFT_JUCE_DIR=$HOME/dev/JUCE -DCMAKE_OSX_ARCHITECTURES="arm64;x86_64"
cmake --build build --config Release --target Tapecraft_VST3 Tapecraft_AU Tapecraft_Standalone
```
Use `-DCMAKE_OSX_ARCHITECTURES=arm64` or `x86_64` for single-architecture builds.
Install: `~/Library/Audio/Plug-Ins/VST3` and `~/Library/Audio/Plug-Ins/Components`.
Validate AU with `auval -v aumf Tpcf Mgnt`. Distribution requires codesigning + notarization
(hardened runtime is enabled in CMake).

## Linux x64 (GCC ≥ 9 or Clang ≥ 10)

JUCE system packages (Debian/Ubuntu names):
`libasound2-dev libjack-jackd2-dev libfreetype-dev libfontconfig1-dev libx11-dev libxcomposite-dev
libxcursor-dev libxext-dev libxinerama-dev libxrandr-dev libxrender-dev libgl1-mesa-dev`

```bash
cmake -B build -G Ninja -DCMAKE_BUILD_TYPE=Release -DTAPECRAFT_JUCE_DIR=$HOME/dev/JUCE
cmake --build build --target Tapecraft_VST3 Tapecraft_Standalone
```
Install: `~/.vst3/`.

**Machines without ALSA / Xrandr / Xinerama / Xcursor / Xcomposite dev packages** (CI, containers) —
this is how the verified build was made:
```bash
CXXFLAGS="-DJUCE_USE_XRANDR=0 -DJUCE_USE_XINERAMA=0 -DJUCE_USE_XCURSOR=0 -DJUCE_USE_XRENDER=0 -DJUCE_ALSA=0 -DJUCE_JACK=0" \
cmake -B build-linux -G Ninja -DCMAKE_BUILD_TYPE=Release -DTAPECRAFT_JUCE_DIR=External/JUCE \
      -DTAPECRAFT_MINIMAL_LINUX_DEPS=ON -DTAPECRAFT_BUILD_TOOLS=ON
cmake --build build-linux -j
```
(The Standalone then has no audio device; use a normal desktop with the packages above for real playback.)

## Demo renderer (optional, `-DTAPECRAFT_BUILD_TOOLS=ON`)
`TapecraftDemo <outDir>` renders demo WAVs through factory presets and saves GUI screenshots
(run under `xvfb-run` on headless Linux).

## Tests

```bash
cmake --build build --target TapecraftTests
./build/TapecraftTests_artefacts/Release/TapecraftTests      # exit code 0 = all passed
```

## Recommended validation after building

* Steinberg VST3 validator, `pluginval` (strictness 10), `auval` on macOS.
* Manual DAW checks: Logic Pro, Cubase, Reaper, Ableton Live, Bitwig, Studio One (see `TESTING.md`).

## Release packaging (scripts written, not run)

| Platform | Script | Result |
|---|---|---|
| macOS | `Packaging/macos/build_sign_notarize.sh` | Universal build, tests, codesign (hardened runtime), signed `.pkg`, notarization + staple. Needs `DEV_ID_APP`, `DEV_ID_INSTALL`, `NOTARY_PROFILE`. |
| Windows | `Packaging/windows/TAPECRAFT.iss` | Inno Setup 6 installer (VST3 to Common Files\VST3, Standalone to Program Files). Build first, optionally sign with `signtool`. |
| Linux | `Packaging/linux/install.sh` | Copies an existing build to `~/.vst3` and `~/.local/bin`. |
