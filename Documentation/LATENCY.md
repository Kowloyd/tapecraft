# Latency

TAPECRAFT reports one constant latency to the host for any engine combination and routing. It only
changes when Oversampling, Low Latency Mode or the sample rate changes (then the DSP is re-prepared
and the host is notified).

| Source | Samples @ 48 kHz | Notes |
|---|---|---|
| Classic transport base delay | 144 (3 ms) | Centre of the wow/flutter/tape-stop delay; always present |
| Classic oversampling filters | depends on factor | FIR equiripple, integer latency (`getLatencyInSamples()`) |
| Experimental instability delay | 384 (8 ms) | Centre of the creative pitch-modulation delay; removed by Low Latency Mode |
| Experimental tape-stop transport | 48 (1 ms) | Removed by Low Latency Mode |
| Cinema | 0 | |
| Master Saturation oversampling | depends on factor | Dry path compensated internally |
| Limiter look-ahead | 71 (≈1.5 ms) | Present even if the limiter is off (constant latency) |

**Router rule:** the reported router latency is the *sum* of the engine latencies. Every topology is
padded to that value; parallel branches are aligned to their longest member. Therefore switching
Parallel/Serial/Hybrid never changes the latency.

**Not compensated (by design, documented):**
* STFT spectral layers (Experimental *Spectral Mix*, Cinema *Spectral* mode): 2048 samples on the wet
  texture stream only. These are diffuse texture effects; compensating would add 2048 samples to the
  whole plugin for every user.
* Grain, glitch, loop, feedback and reverb streams are time-based effects whose wet signal is delayed
  by nature (like any delay or reverb).

**Host bypass** (`processBlockBypassed`) and **Global Bypass** both output the input delayed by the
reported latency, so bypass comparisons stay time-aligned.
