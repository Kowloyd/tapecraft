# TAPECRAFT — Architecture

## 1. Design principles

* **One parameter table.** `Source/Core/Parameters.h` defines every parameter once (X-macro). The DSP
  enum, the APVTS layout, the Advanced View and `PARAMETERS.md` are all generated from it, so a visible
  control cannot exist without a real parameter, and no parameter can be missing from the GUI.
* **Independent modules.** Each engine and each effect is a self-contained class with
  `prepare / reset / process`. `PluginProcessor` only wires subsystems together.
* **Real-time safety.** All memory is allocated in `prepare()`. The audio callback performs no
  allocation, no locks, no file I/O and no GUI calls. GUI ↔ audio communication is lock-free
  (atomics, SPSC FIFOs). Re-configuration (oversampling, low-latency mode) happens on the message
  thread under `suspendProcessing()`.
* **Control rate.** Host blocks are split into 64-sample control blocks. Parameters, morphing and
  modulation are evaluated per control block; gains and mixes are additionally smoothed per sample.
* **Constant, reported latency** for every routing and engine combination (see `LATENCY.md`).

## 2. Threading model

| Thread | Work |
|---|---|
| Audio | `processBlock` → ModMatrix → ParamBridge → Router (engines + mixer + sends) → MasterSection |
| Message | GUI, presets (disk I/O), A/B, Randomize/Mutate, Morph capture, MIDI-learn value application, re-prepare on oversampling change |
| GUI timer (30 Hz) | Reads `SharedState` atomics: meters, displays, reels, modulation activity |

Lock-free channels:
* `ParamBridge` — APVTS raw atomics + two Morph snapshot arrays of `std::atomic<float>`.
* `SharedState` — meters (max-hold peaks + smoothed RMS), Experimental wave ring, Cinema scope FIFO,
  latency, CPU load, transport speed, modulation-source values.
* `MidiLearn` — 128 atomic CC→parameter map entries, `AbstractFifo` of CC values applied on the
  message thread with `setValueNotifyingHost` (so MIDI-learned moves are host-visible automation).

## 3. Signal flow

```
                 ┌──────────────────────────── ROUTER (Parallel | Serial[order] | Hybrid[topology]) ─────────────────────────────┐
 input ──┬──────►│  slot = input gain → ENGINE → strip (width, [pre-sends], level, pan, mute/solo, [post-sends], meter)         │
         │       │  Parallel: 3 slots aligned to max latency, Unity Sum N^-0.75, dry pass-through when nothing audible               │
         │       │  Serial:   slots in chain, mute/solo/off = latency-matched bypass                                               │
         │       │  Hybrid:   A → (B ‖ C)  or  (A ‖ B) → C                                                                       │
         │       │  pad to constant total latency, 8 ms fade on routing change                                                    │
         │       └───────────────┬───────────────────────────────────────────────┬──────────────────────────────────────────────┘
         │                       │ engine mix                                     │ 4 shared send buses (sum of all engine sends)
         │                       ▼                                                ▼
         │              ┌──────────────── MASTER SECTION ─────────────────────────────────────────────┐
         │              │ + Reverb return + Delay return + Modulation return + Spatial return          │
         │              │ → Saturation (insert, oversampled) → Master EQ (insert)                       │
         │              │ → Master Volume → Look-ahead Limiter → Mono monitor → meters/clip/correlation │
         └─────────────►│ Global Bypass: crossfade to input delayed by the total latency                │
                        └──────────────────────────────────────────────────────────────────────────────┘
```

### Engine 1 — CLASSIC
`Input electronics → tape compression (program-dependent, headroom/formulation aware) → record EQ
(NAB/IEC pre-emphasis, bias-dependent HF) → [oversampled] Jiles–Atherton hysteresis (RK2)
[/oversampled] → playback head (exact inverse de-emphasis, head bump + dip, gap/spacing loss,
user HF roll-off, LF loss) → transport (wow, flutter, speed instability, tape stop/start) → dropouts →
print-through → hiss + modulation noise + hum → crosstalk (HF-weighted) → output transformer → dry/wet`
* Machine profile (5), tape formulation (5), speed (3), tape width (4), track format (6), EQ standard,
  alignment level — each affects several coherent stages (not just EQ).
* Drive / record level / alignment change *colour*, not loudness (automatic inverse at playback).

### Engine 2 — EXPERIMENTAL
`Degradation (age, oxidation, dropouts random/tempo, damage crusher, frequency decay, dynamic
instability, crackle/hiss) → Magnetic Instability (wow, flutter, drift, random speed, LFO with 6
shapes + sync, mechanical resonance, irregularity, oscillation) → CORE by mode (Granular | Glitch |
Degrade | Feedback, crossfaded) → Tape Loop (length/sync, position, half/double speed, reverse,
crossfade, infinite tape) → Spectral processor (phase vocoder) → Magnetic Feedback loop →
Tape Stop/Start → output → dry/wet`

### Engine 3 — TAPE CINEMA
`GENERATOR by mode (Atmosphere = 4-layer texture, Infinite = sustain network, Evolve = layers driven by
Time Evolution ×3, Spectral = spectral atmosphere) → Cinematic Space (8-line FDN: pre-delay, ER,
late, density, diffusion, damping, modulation, depth, field) → movement (stereo rotation) → output → dry/wet`
Time Evolution (4 decorrelated slow signals: shape, rate/sync, randomness, envelope, duration ramp,
morphing) modulates the space and the generator in every mode.

### Master effects
Shared buses — a single instance per effect processes the **sum** of all engine sends:
Reverb (7 voicings on one FDN incl. shimmer/infinite), Delay (7 modes), Modulation (6), Spatial (6,
with mono-safe low end). Inserts: Saturation (4 types, oversampled, latency-compensated mix) and a
7-band Master EQ with tilt. Output: master volume, look-ahead sample-peak limiter, mono monitor,
bypass, peak/RMS/correlation metering, clip indicator.

## 4. Module map

| Folder | Classes | Responsibility |
|---|---|---|
| Core | `TapecraftProcessor` | AudioProcessor, wiring, transport/tempo, sub-blocking, state |
| Core | `Parameters` | Parameter table, layout, helpers, mod destinations |
| Core | `ParamBridge` | Raw → morph → modulation → effective values (RT-safe) |
| Core | `PresetManager`, `FactoryPresets` | Factory/user presets, categories, search, favorites, import/export |
| Core | `SessionTools` | A/B, Randomize/Mutate (scopes, locks, safe caps, undo), Morph slots |
| Core | `MidiLearn` | CC map, learn/unlearn, CC values for the mod matrix |
| DSP | `DspCore`, `FDNReverb`, `SpectralEngine`, `TapeTransport` | Shared DSP blocks |
| Engines | `ClassicEngine`, `ExperimentalEngine`, `CinemaEngine` + submodules | The three engines |
| Mixer / Routing | `ChannelStrip`, `SendBuses`, `Router` | Engine mixer, sends, topologies |
| MasterEffects | `MasterSection` + FX classes, `Limiter` | Shared buses, inserts, output |
| Modulation | `ModMatrix` | Sources and 8 assignment slots |
| GUI | `TapecraftLookAndFeel`, widgets, meters, panels, `AdvancedView`, `PresetBrowser`, `MainPanel`, `TapecraftEditor` | Custom interface |

## 5. Important decisions

1. **Morph** interpolates normalized values between two captured snapshots (continuous params) and
   switches discrete params at 50 %. While Morph is active, knobs show the live set; the interpolated
   state is what is heard. Snapshots are stored by parameter ID in the session.
2. **Mute/Solo semantics**: in parallel they silence a channel; in serial chains they bypass the engine
   (a muted engine in a chain would otherwise silence everything downstream).
3. **Unity Sum** (default on) normalizes the parallel sum by N^-0.75 (N = audible engines, a compromise between coherent 1/N and uncorrelated 1/sqrt N summing) to prevent level
   build-up; can be disabled per session/preset.
4. **Engine OFF**: 20 ms fade, then DSP is suspended; the engine is reset when re-enabled (no stale tails).
5. **Spectral layers** (Experimental spectral, Cinema Spectral mode) carry an inherent 2048-sample STFT
   delay that is *not* compensated on the dry path (they are texture layers; compensating would add
   43 ms to the whole plugin). Documented in `LATENCY.md`.
6. **Oversampling** (Off/2x/4x/8x, FIR equiripple, integer latency) applies to the Classic magnetic
   model and to Master Saturation. Changing it re-prepares the DSP on the message thread and updates
   the reported latency.
