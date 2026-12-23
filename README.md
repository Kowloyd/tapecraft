# TAPECRAFT — Multi-Engine Analog Tape Processor

Universal, platform-independent C++17 / JUCE 8 source code for a professional audio effect plugin:
three independent processing engines (**CLASSIC**, **EXPERIMENTAL**, **TAPE CINEMA**), an engine mixer,
Parallel / Serial / Hybrid routing, a shared send matrix, six master effects, a modulation matrix,
morphing, randomization, MIDI learn and a complete preset system. The GUI is a custom-rendered
vintage-industrial hardware face (1500 × 1000, scalable 50–150 %).

Targets: **VST3, AU, Standalone** on Windows x64, macOS Intel / Apple Silicon / Universal, Linux x64.
Built binaries: GitHub → Actions → *TAPECRAFT build* → latest run → Artifacts.
AAX is prepared as an optional target (requires the Avid AAX SDK and licence).

> **Status (v1.0.0):** builds on **Windows x64** (MSVC) and **Linux x64** (GCC; Clang also checked);
> automated tests pass on both (0 failures). macOS is prepared but not built. Plugin validators, DAW tests
> and listening calibration are still pending.
> Windows/macOS builds, plugin validators, DAW tests and listening calibration are still pending.
> See `Documentation/STATUS.md` for an honest per-module status report.

## Brzi start (srpski / crnogorski)

1. Nabavite JUCE 8 lokalno (npr. `git clone https://github.com/juce-framework/JUCE External/JUCE`) — projekat **ništa ne preuzima sam**.
2. Kada odobrite kompajliranje: `cmake -B build -DTAPECRAFT_JUCE_DIR=External/JUCE` pa `cmake --build build --config Release`.
3. Detaljna uputstva po platformama: `Documentation/BUILD.md`.

## Repository layout

```
TAPECRAFT/
├── CMakeLists.txt                 Universal CMake project (JUCE supplied locally)
├── Source/
│   ├── Core/                      Processor, parameter table, ParamBridge, presets, MIDI learn, A/B, randomize
│   ├── DSP/                       Reusable real-time DSP blocks (filters, delays, LFOs, FDN reverb, phase vocoder, transport)
│   ├── Engines/Classic/           Engine 1 — Jiles-Atherton tape model, machine/tape/speed profiles
│   ├── Engines/Experimental/      Engine 2 — degradation, instability, granular, glitch, looper, feedback, spectral
│   ├── Engines/Cinema/            Engine 3 — space, infinite sustain, spectral atmosphere, 4 layers, time evolution
│   ├── Mixer/                     Channel strips & send buses
│   ├── Routing/                   Parallel / Serial / Hybrid router with constant latency
│   ├── MasterEffects/             Reverb, Delay, Modulation, Spatial (send buses), Saturation, EQ (inserts), Limiter
│   ├── Modulation/                Global modulation matrix (8 slots, 8 sources)
│   └── GUI/                       LookAndFeel, widgets, meters, panels, Advanced View, preset browser
├── Tests/                         JUCE UnitTest console runner + tests (not yet executed)
├── Tools/                         TapecraftDemo: offline demo-audio renderer + GUI screenshots
├── Packaging/                     macOS sign/pkg/notarize, Windows Inno Setup, Linux install (not run)
├── Documentation/                 Architecture, signal flow, parameters, build, dependencies, latency, status, testing
└── .github/workflows/             CI template (manual trigger only, not run)
```

## Documentation

| File | Content |
|---|---|
| `Documentation/ARCHITECTURE.md` | Architecture, module responsibilities, threading model, signal flow |
| `Documentation/PARAMETERS.md` | All 358 parameters (generated from the parameter table) |
| `Documentation/BUILD.md` | Build instructions for every platform |
| `Documentation/DEPENDENCIES.md` | Dependencies and licensing notes |
| `Documentation/LATENCY.md` | Latency budget and reporting |
| `Documentation/STATUS.md` | Implementation status report and known limitations |
| `Documentation/TESTING.md` | Test plan and stress-test procedures |

## Legal note

Machine and tape names (Studer, Ampex, Otari, Revox, 456/911/900/GP9) are used only to describe the
general sonic character the original emulations aim for. No proprietary firmware, code or data was used.
Clear trademark usage with counsel before commercial release.
