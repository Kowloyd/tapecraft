# Test plan & stress-test procedures

Nothing here has been executed yet. Do not report any result as passed until it has actually run.

## Automated (Tests/ProcessorTests.cpp, JUCE UnitTest)
| Test | Covers |
|---|---|
| Parameter validation | unique IDs, ranges, defaults, choice indices, mod destinations, APVTS completeness |
| Engine combinations & routing | all 8 engine on/off masks × Parallel, 6 Serial orders, 6 Hybrid topologies; finite & bounded output |
| Latency reporting | impulse arrives at the reported latency for Off/2x/4x/8x |
| Feedback & buffer safety | Magnetic feedback at 1.05x for 20 s, granular extremes at 96 kHz, limiter ceiling, all modes with extreme feedback/freeze/drive |
| State, presets, SR/block size | state round-trip, every factory preset, 5 sample rates × 6 block sizes (incl. 1 and 17), mono layout |

Run: `TapecraftTests` (exit code 0 = no failures). Optional argument: test category.

## Manual DAW checklist
* Load in Reaper, Cubase, Logic Pro (AU), Ableton Live, Bitwig, Studio One; mono and stereo tracks.
* Automate every main-view control, render offline vs. real-time, compare.
* Change sample rate / buffer size while playing; start/stop transport; loop playback (tempo-synced modules).
* Toggle oversampling and Low Latency Mode while playing (expect a short silence, correct new latency).
* Save project, reopen; preset save/load/rename/delete/import/export; A/B; Morph; Randomize + Undo.
* MIDI Learn a knob, move a controller, verify host automation lane, Unlearn.
* GUI at 50 %, 100 %, 150 %; Retina / HiDPI on Windows.

## Stress procedures
1. All three engines ON, Hybrid routing, all four sends at maximum, every master effect ON,
   oversampling 8x, 192 kHz, 32-sample buffer: run 30 minutes, record CPU (header readout) and xruns.
2. Cinema Infinite + Freeze + Sustain Feedback 1.0 for 2 hours: output must stay bounded and click-free.
3. Experimental Feedback mode at maximum with saturation 1 and diffusion 1 for 1 hour.
4. Rapid automation (LFO at 20 Hz on routing mode via host automation) for 10 minutes: no clicks beyond the 8 ms fades.
5. Randomize Everything 500 times in a row (scripted): output finite, no denormal CPU spikes.
6. pluginval strictness 10 on every format and platform.
