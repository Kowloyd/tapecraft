# TAPECRAFT — Parameter Reference

Generated from `Source/Core/Parameters.h` (the single source of truth). **358 automatable parameters.**
Parameter IDs are stable and versioned (`ParameterID {id, 1}`); never rename an ID after release.

| # | ID | Name | Section | Type | Range / Choices | Default | Unit |
|---|---|---|---|---|---|---|---|
| 0 | `oversampling` | Oversampling | Global | Choice | Off, 2x, 4x, 8x | 1 |  |
| 1 | `low_latency` | Low Latency Mode | Global | Bool | on / off | off |  |
| 2 | `routing_mode` | Routing Mode | Routing | Choice | Parallel, Serial, Hybrid | 0 |  |
| 3 | `serial_order` | Serial Order | Routing | Choice | CLA>EXP>CIN, CLA>CIN>EXP, EXP>CLA>CIN, EXP>CIN>CLA, CIN>CLA>EXP, CIN>EXP>CLA | 0 |  |
| 4 | `hybrid_topology` | Hybrid Topology | Routing | Choice | CLA > EXP+CIN, EXP > CLA+CIN, CIN > CLA+EXP, CLA+EXP > CIN, CLA+CIN > EXP, EXP+CIN > CLA | 0 |  |
| 5 | `mix_unity` | Unity Sum | Mixer | Bool | on / off | on |  |
| 6 | `morph_on` | Morph Active | Morph | Bool | on / off | off |  |
| 7 | `morph_amount` | Morph A-B | Morph | Float | 0. … 1. | 0. |  |
| 8 | `master_volume` | Master Volume | Output | Float | -24. … 12. | 0. | dB |
| 9 | `limiter_on` | Limiter | Output | Bool | on / off | on |  |
| 10 | `limiter_ceiling` | Limiter Ceiling | Output | Float | -12. … 0. | -0.3 | dB |
| 11 | `limiter_release` | Limiter Release | Output | Float | 10. … 1000. | 120. | ms |
| 12 | `mono_monitor` | Mono Monitor | Output | Bool | on / off | off |  |
| 13 | `global_bypass` | Global Bypass | Output | Bool | on / off | off |  |
| 14 | `cl_on` | Classic On | Classic | Bool | on / off | on |  |
| 15 | `cl_machine` | Machine | Classic | Choice | Studer A800, Studer A80, Ampex ATR-102, Otari MTR-90, Revox B77 | 0 |  |
| 16 | `cl_tape` | Tape Formulation | Classic | Choice | 456 Type, 911 Type, 900 Type, GP9 Type, Vintage Ferric | 0 |  |
| 17 | `cl_speed` | Tape Speed | Classic | Choice | 7.5 IPS, 15 IPS, 30 IPS | 1 |  |
| 18 | `cl_tape_width` | Tape Width | Classic | Choice | 1/4 in, 1/2 in, 1 in, 2 in | 1 |  |
| 19 | `cl_track` | Track Format | Classic | Choice | Full Track, 2-Track, 4-Track, 8-Track, 16-Track, 24-Track | 1 |  |
| 20 | `cl_eq` | Equalization | Classic | Choice | NAB, IEC (CCIR) | 0 |  |
| 21 | `cl_alignment` | Alignment | Classic | Choice | 185 nWb/m, 250 nWb/m, 320 nWb/m, 355 nWb/m | 1 |  |
| 22 | `cl_input` | Classic Input | Classic | Float | -12. … 12. | 0. | dB |
| 23 | `cl_drive` | Drive | Classic | Float | 0. … 10. | 3. |  |
| 24 | `cl_record` | Record Level | Classic | Float | -12. … 12. | 0. | dB |
| 25 | `cl_playback` | Playback Level | Classic | Float | -12. … 12. | 0. | dB |
| 26 | `cl_bias` | Bias | Classic | Float | -5. … 5. | 0. |  |
| 27 | `cl_saturation` | Saturation | Classic | Float | 0. … 10. | 4. |  |
| 28 | `cl_hysteresis` | Hysteresis | Classic | Float | 0. … 10. | 5. |  |
| 29 | `cl_compression` | Tape Compression | Classic | Float | 0. … 10. | 3. |  |
| 30 | `cl_headroom` | Headroom | Classic | Float | -6. … 6. | 0. | dB |
| 31 | `cl_age` | Tape Age | Classic | Float | 0. … 10. | 1. |  |
| 32 | `cl_noise` | Tape Noise | Classic | Float | 0. … 10. | 1. |  |
| 33 | `cl_hum` | Hum | Classic | Float | 0. … 10. | 0. |  |
| 34 | `cl_hum_freq` | Hum Frequency | Classic | Choice | 50 Hz, 60 Hz | 0 |  |
| 35 | `cl_wow` | Wow | Classic | Float | 0. … 10. | 1. |  |
| 36 | `cl_flutter` | Flutter | Classic | Float | 0. … 10. | 1. |  |
| 37 | `cl_instability` | Speed Instability | Classic | Float | 0. … 10. | 0.5 |  |
| 38 | `cl_crosstalk` | Crosstalk | Classic | Float | 0. … 10. | 2. |  |
| 39 | `cl_hf_roll` | HF Roll-off | Classic | Float | 0. … 10. | 2. |  |
| 40 | `cl_lf_bump` | LF Head Bump | Classic | Float | 0. … 10. | 5. |  |
| 41 | `cl_print_through` | Print-Through | Classic | Float | 0. … 10. | 0. |  |
| 42 | `cl_dropouts` | Dropouts | Classic | Float | 0. … 10. | 0. |  |
| 43 | `cl_transport` | Transport Run | Classic | Bool | on / off | on |  |
| 44 | `cl_stop_time` | Stop/Start Time | Classic | Float | 0.1 … 4. | 1. | s |
| 45 | `cl_output` | Classic Output | Classic | Float | -12. … 12. | 0. | dB |
| 46 | `cl_mix` | Classic Dry/Wet | Classic | Float | 0. … 100. | 100. | % |
| 47 | `ex_on` | Experimental On | Experimental | Bool | on / off | on |  |
| 48 | `ex_mode` | Exp Mode | Experimental | Choice | Granular, Glitch, Degrade, Feedback | 0 |  |
| 49 | `ex_input` | Exp Input | Experimental | Float | -12. … 12. | 0. | dB |
| 50 | `ex_output` | Exp Output | Experimental | Float | -12. … 12. | 0. | dB |
| 51 | `ex_mix` | Exp Dry/Wet | Experimental | Float | 0. … 100. | 50. | % |
| 52 | `ex_grain_size` | Grain Size | Experimental | Float | 10. … 1000. | 120. | ms |
| 53 | `ex_grain_density` | Grain Density | Experimental | Float | 0. … 1. | 0.72 |  |
| 54 | `ex_grain_position` | Grain Position | Experimental | Float | 0. … 1. | 0.2 |  |
| 55 | `ex_grain_scatter` | Grain Scatter | Experimental | Float | 0. … 1. | 0.58 |  |
| 56 | `ex_pitch` | Grain Pitch | Experimental | Float | -12. … 12. | 0. | st |
| 57 | `ex_pitch_random` | Pitch Random | Experimental | Float | 0. … 1. | 0. |  |
| 58 | `ex_reverse` | Reverse | Experimental | Bool | on / off | off |  |
| 59 | `ex_texture` | Texture | Experimental | Float | 0. … 1. | 0.4 |  |
| 60 | `ex_random` | Random | Experimental | Float | 0. … 1. | 0.3 |  |
| 61 | `ex_grain_spread` | Stereo Grain Spread | Experimental | Float | 0. … 1. | 0.5 |  |
| 62 | `ex_freeze` | Freeze | Experimental | Float | 0. … 1. | 0. |  |
| 63 | `ex_grain_env` | Grain Envelope | Experimental | Choice | Hann, Tukey, Triangle, Expo Decay | 0 |  |
| 64 | `ex_grain_xfade` | Grain Crossfade | Experimental | Float | 0. … 1. | 0.5 |  |
| 65 | `ex_grain_feedback` | Grain Feedback | Experimental | Float | 0. … 0.95 | 0. |  |
| 66 | `ex_grain_sync` | Grain Tempo Sync | Experimental | Bool | on / off | off |  |
| 67 | `ex_grain_div` | Grain Division | Experimental | Choice | note divisions 1/1 ... 1/32 (dotted, triplet) | 10 |  |
| 68 | `ex_glitch_repeats` | Glitch Repeats | Experimental | Int | 1 … 16 | 4 |  |
| 69 | `ex_glitch_div` | Glitch Division | Experimental | Choice | note divisions 1/1 ... 1/32 (dotted, triplet) | 10 |  |
| 70 | `ex_feedback` | Magnetic Feedback | Experimental | Float | 0. … 1. | 0.3 |  |
| 71 | `ex_fb_time` | Feedback Delay | Experimental | Float | 1. … 2000. | 250. | ms |
| 72 | `ex_fb_tone` | Feedback Tone | Experimental | Float | -1. … 1. | 0. |  |
| 73 | `ex_fb_saturation` | Feedback Saturation | Experimental | Float | 0. … 1. | 0.3 |  |
| 74 | `ex_fb_filter` | Feedback Filter | Experimental | Float | 100. … 8000. | 1200. | Hz |
| 75 | `ex_fb_mod` | Feedback Modulation | Experimental | Float | 0. … 1. | 0.2 |  |
| 76 | `ex_fb_diffusion` | Feedback Diffusion | Experimental | Float | 0. … 1. | 0.3 |  |
| 77 | `ex_age` | Exp Tape Age | Experimental | Float | 0. … 1. | 0.2 |  |
| 78 | `ex_oxidation` | Oxidation | Experimental | Float | 0. … 1. | 0.1 |  |
| 79 | `ex_dropouts` | Exp Dropouts | Experimental | Float | 0. … 1. | 0.1 |  |
| 80 | `ex_dropout_sync` | Tempo-Sync Dropouts | Experimental | Bool | on / off | off |  |
| 81 | `ex_damage` | Tape Damage | Experimental | Float | 0. … 1. | 0. |  |
| 82 | `ex_freq_decay` | Frequency Decay | Experimental | Float | 0. … 1. | 0.2 |  |
| 83 | `ex_dyn_instability` | Dynamic Instability | Experimental | Float | 0. … 1. | 0.1 |  |
| 84 | `ex_noise` | Noise Artifacts | Experimental | Float | 0. … 1. | 0.1 |  |
| 85 | `ex_wow` | Wow Depth | Experimental | Float | 0. … 1. | 0.2 |  |
| 86 | `ex_flutter` | Flutter Depth | Experimental | Float | 0. … 1. | 0.1 |  |
| 87 | `ex_drift` | Speed Drift | Experimental | Float | 0. … 1. | 0.1 |  |
| 88 | `ex_random_speed` | Random Speed | Experimental | Float | 0. … 1. | 0. |  |
| 89 | `ex_oscillation` | Tape Oscillation | Experimental | Float | 0. … 1. | 0. |  |
| 90 | `ex_mech_resonance` | Mechanical Resonance | Experimental | Float | 0. … 1. | 0. |  |
| 91 | `ex_pitch_instability` | Pitch Instability | Experimental | Float | 0. … 2. | 1. | x |
| 92 | `ex_irregularity` | Irregularity | Experimental | Float | 0. … 1. | 0.2 |  |
| 93 | `ex_lfo_shape` | Exp LFO Shape | Experimental | Choice | Sine, Triangle, Square, Random, Sample & Hold, Chaos | 0 |  |
| 94 | `ex_lfo_rate` | Exp LFO Rate | Experimental | Float | 0.01 … 20. | 0.5 | Hz |
| 95 | `ex_lfo_depth` | Exp LFO Depth | Experimental | Float | 0. … 1. | 0. |  |
| 96 | `ex_lfo_sync` | Exp LFO Sync | Experimental | Bool | on / off | off |  |
| 97 | `ex_lfo_div` | Exp LFO Division | Experimental | Choice | note divisions 1/1 ... 1/32 (dotted, triplet) | 4 |  |
| 98 | `ex_loop_on` | Tape Loop | Experimental | Bool | on / off | off |  |
| 99 | `ex_loop_length` | Loop Length | Experimental | Float | 20. … 4000. | 500. | ms |
| 100 | `ex_loop_sync` | Loop Sync | Experimental | Bool | on / off | off |  |
| 101 | `ex_loop_div` | Loop Division | Experimental | Choice | note divisions 1/1 ... 1/32 (dotted, triplet) | 4 |  |
| 102 | `ex_loop_position` | Loop Position | Experimental | Float | 0. … 1. | 0. |  |
| 103 | `ex_loop_speed` | Loop Speed | Experimental | Choice | Half Speed, Normal, Double Speed | 1 |  |
| 104 | `ex_loop_reverse` | Reverse Loop | Experimental | Bool | on / off | off |  |
| 105 | `ex_loop_xfade` | Loop Crossfade | Experimental | Float | 1. … 100. | 10. | ms |
| 106 | `ex_infinite` | Infinite Tape | Experimental | Bool | on / off | off |  |
| 107 | `ex_tape_stop` | Exp Tape Stop | Experimental | Bool | on / off | off |  |
| 108 | `ex_stop_time` | Exp Stop/Start Time | Experimental | Float | 0.05 … 4. | 0.8 | s |
| 109 | `ex_spec_mix` | Spectral Mix | Experimental | Float | 0. … 1. | 0. |  |
| 110 | `ex_spec_freeze` | Spectral Freeze | Experimental | Bool | on / off | off |  |
| 111 | `ex_spec_smear` | Spectral Smear | Experimental | Float | 0. … 1. | 0. |  |
| 112 | `ex_spec_shift` | Frequency Shift | Experimental | Float | -1000. … 1000. | 0. | Hz |
| 113 | `ex_spec_blur` | Spectral Blur | Experimental | Float | 0. … 1. | 0. |  |
| 114 | `ex_spec_stretch` | Exp Harmonic Stretch | Experimental | Float | 0.5 … 2. | 1. | x |
| 115 | `ex_spec_decay` | Spectral Decay | Experimental | Float | 0. … 1. | 0. |  |
| 116 | `ex_spec_resonance` | Spectral Resonance | Experimental | Float | 0. … 1. | 0. |  |
| 117 | `ex_spec_random` | Spectral Randomization | Experimental | Float | 0. … 1. | 0. |  |
| 118 | `ci_on` | Cinema On | Cinema | Bool | on / off | on |  |
| 119 | `ci_mode` | Cinema Mode | Cinema | Choice | Atmosphere, Infinite, Evolve, Spectral | 0 |  |
| 120 | `ci_input` | Cinema Input | Cinema | Float | -12. … 12. | 0. | dB |
| 121 | `ci_output` | Cinema Output | Cinema | Float | -12. … 12. | 0. | dB |
| 122 | `ci_mix` | Cinema Dry/Wet | Cinema | Float | 0. … 100. | 40. | % |
| 123 | `ci_size` | Size | Cinema | Float | 0. … 100. | 78. | % |
| 124 | `ci_space` | Space | Cinema | Float | 0. … 1. | 0.6 |  |
| 125 | `ci_decay` | Cinema Decay | Cinema | Float | 0.3 … 60. | 6. | s |
| 126 | `ci_predelay` | Cinema Pre-delay | Cinema | Float | 0. … 500. | 30. | ms |
| 127 | `ci_damping` | Cinema Damping | Cinema | Float | 0. … 1. | 0.4 |  |
| 128 | `ci_density` | Cinema Density | Cinema | Float | 0. … 1. | 0.7 |  |
| 129 | `ci_diffuse` | Diffuse | Cinema | Float | 0. … 1. | 0.7 |  |
| 130 | `ci_early` | Early Reflections | Cinema | Float | 0. … 1. | 0.3 |  |
| 131 | `ci_late` | Late Reflections | Cinema | Float | 0. … 1. | 1. |  |
| 132 | `ci_mod` | Cinema Modulation | Cinema | Float | 0. … 1. | 0.3 |  |
| 133 | `ci_field` | Stereo Field | Cinema | Float | 0. … 1. | 0.8 |  |
| 134 | `ci_depth` | Depth | Cinema | Float | 0. … 1. | 0.5 |  |
| 135 | `ci_texture` | Cinema Texture | Cinema | Float | 0. … 1. | 0.5 |  |
| 136 | `ci_freeze` | Cinema Freeze | Cinema | Bool | on / off | off |  |
| 137 | `ci_sustain` | Infinite Sustain | Cinema | Float | 0. … 1. | 0.7 |  |
| 138 | `ci_sustain_fb` | Sustain Feedback | Cinema | Float | 0. … 1. | 0.85 |  |
| 139 | `ci_sustain_decay` | Sustain Spectral Decay | Cinema | Float | 0. … 1. | 0.3 |  |
| 140 | `ci_harmonic_move` | Harmonic Movement | Cinema | Float | 0. … 1. | 0.2 |  |
| 141 | `ci_spec_mix` | Spectral Atmosphere | Cinema | Float | 0. … 1. | 0.8 |  |
| 142 | `ci_spec_freeze` | Cinema Spectral Freeze | Cinema | Bool | on / off | off |  |
| 143 | `ci_spec_evolution` | Spectral Evolution | Cinema | Float | 0. … 1. | 0.3 |  |
| 144 | `ci_spec_diffusion` | Spectral Diffusion | Cinema | Float | 0. … 1. | 0.3 |  |
| 145 | `ci_spec_stretch` | Cinema Harmonic Stretch | Cinema | Float | 0.5 … 2. | 1. | x |
| 146 | `ci_spec_movement` | Frequency Movement | Cinema | Float | 0. … 1. | 0.1 |  |
| 147 | `ci_spec_density` | Spectral Density | Cinema | Float | 0. … 1. | 1. |  |
| 148 | `ci_spec_morph` | Texture Morph | Cinema | Float | 0. … 1. | 1. |  |
| 149 | `ci_evolution` | Evolution | Cinema | Float | 0. … 1. | 0.4 |  |
| 150 | `ci_evolve_rate` | Evolution Rate | Cinema | Float | 0.005 … 2. | 0.1 | Hz |
| 151 | `ci_motion` | Movement | Cinema | Float | 0. … 1. | 0.42 |  |
| 152 | `ci_evolve_random` | Evolution Randomness | Cinema | Float | 0. … 1. | 0.3 |  |
| 153 | `ci_evolve_shape` | Evolution Shape | Cinema | Choice | Sine, Triangle, Random Smooth, Chaos | 2 |  |
| 154 | `ci_evolve_env` | Evolution Envelope | Cinema | Float | 0. … 1. | 0.2 |  |
| 155 | `ci_evolve_sync` | Evolution Tempo Sync | Cinema | Bool | on / off | off |  |
| 156 | `ci_evolve_div` | Evolution Sync Length | Cinema | Choice | 1 Bar, 2 Bars, 4 Bars, 8 Bars, 16 Bars, 32 Bars | 2 |  |
| 157 | `ci_evolve_duration` | Evolution Duration | Cinema | Float | 0. … 120. | 8. | s |
| 158 | `ci_evolve_morph` | Evolution Morphing | Cinema | Float | 0. … 1. | 0.3 |  |
| 159 | `ci_l1_on` | Layer 1 On | CinemaLayers | Bool | on / off | on |  |
| 160 | `ci_l1_level` | Layer 1 Level | CinemaLayers | Float | 0 … 1 | 0.7 |  |
| 161 | `ci_l1_pan` | Layer 1 Pan | CinemaLayers | Float | -1 … 1 | 0 |  |
| 162 | `ci_l1_width` | Layer 1 Width | CinemaLayers | Float | 0 … 1 | 0.8 |  |
| 163 | `ci_l1_time` | Layer 1 Time | CinemaLayers | Float | 0 … 2000 | 0. | ms |
| 164 | `ci_l1_pitch` | Layer 1 Pitch | CinemaLayers | Float | -24 … 24 | 0. | st |
| 165 | `ci_l1_density` | Layer 1 Density | CinemaLayers | Float | 0 … 1 | 0.5 |  |
| 166 | `ci_l1_feedback` | Layer 1 Feedback | CinemaLayers | Float | 0 … 0.9 | 0.3 |  |
| 167 | `ci_l1_filter` | Layer 1 Filter | CinemaLayers | Float | -1 … 1 | 0 |  |
| 168 | `ci_l2_on` | Layer 2 On | CinemaLayers | Bool | on / off | on |  |
| 169 | `ci_l2_level` | Layer 2 Level | CinemaLayers | Float | 0 … 1 | 0.7 |  |
| 170 | `ci_l2_pan` | Layer 2 Pan | CinemaLayers | Float | -1 … 1 | 0 |  |
| 171 | `ci_l2_width` | Layer 2 Width | CinemaLayers | Float | 0 … 1 | 0.8 |  |
| 172 | `ci_l2_time` | Layer 2 Time | CinemaLayers | Float | 0 … 2000 | 180. | ms |
| 173 | `ci_l2_pitch` | Layer 2 Pitch | CinemaLayers | Float | -24 … 24 | 12. | st |
| 174 | `ci_l2_density` | Layer 2 Density | CinemaLayers | Float | 0 … 1 | 0.5 |  |
| 175 | `ci_l2_feedback` | Layer 2 Feedback | CinemaLayers | Float | 0 … 0.9 | 0.3 |  |
| 176 | `ci_l2_filter` | Layer 2 Filter | CinemaLayers | Float | -1 … 1 | 0 |  |
| 177 | `ci_l3_on` | Layer 3 On | CinemaLayers | Bool | on / off | off |  |
| 178 | `ci_l3_level` | Layer 3 Level | CinemaLayers | Float | 0 … 1 | 0.7 |  |
| 179 | `ci_l3_pan` | Layer 3 Pan | CinemaLayers | Float | -1 … 1 | 0 |  |
| 180 | `ci_l3_width` | Layer 3 Width | CinemaLayers | Float | 0 … 1 | 0.8 |  |
| 181 | `ci_l3_time` | Layer 3 Time | CinemaLayers | Float | 0 … 2000 | 420. | ms |
| 182 | `ci_l3_pitch` | Layer 3 Pitch | CinemaLayers | Float | -24 … 24 | -12. | st |
| 183 | `ci_l3_density` | Layer 3 Density | CinemaLayers | Float | 0 … 1 | 0.5 |  |
| 184 | `ci_l3_feedback` | Layer 3 Feedback | CinemaLayers | Float | 0 … 0.9 | 0.3 |  |
| 185 | `ci_l3_filter` | Layer 3 Filter | CinemaLayers | Float | -1 … 1 | 0 |  |
| 186 | `ci_l4_on` | Layer 4 On | CinemaLayers | Bool | on / off | off |  |
| 187 | `ci_l4_level` | Layer 4 Level | CinemaLayers | Float | 0 … 1 | 0.7 |  |
| 188 | `ci_l4_pan` | Layer 4 Pan | CinemaLayers | Float | -1 … 1 | 0 |  |
| 189 | `ci_l4_width` | Layer 4 Width | CinemaLayers | Float | 0 … 1 | 0.8 |  |
| 190 | `ci_l4_time` | Layer 4 Time | CinemaLayers | Float | 0 … 2000 | 800. | ms |
| 191 | `ci_l4_pitch` | Layer 4 Pitch | CinemaLayers | Float | -24 … 24 | 7. | st |
| 192 | `ci_l4_density` | Layer 4 Density | CinemaLayers | Float | 0 … 1 | 0.5 |  |
| 193 | `ci_l4_feedback` | Layer 4 Feedback | CinemaLayers | Float | 0 … 0.9 | 0.3 |  |
| 194 | `ci_l4_filter` | Layer 4 Filter | CinemaLayers | Float | -1 … 1 | 0 |  |
| 195 | `cl_level` | Classic Level | Mixer | Float | -60 … 6 | 0 | dB |
| 196 | `cl_pan` | Classic Pan | Mixer | Float | -1 … 1 | 0 |  |
| 197 | `cl_width` | Classic Width | Mixer | Float | 0 … 200 | 100 | % |
| 198 | `cl_mute` | Classic Mute | Mixer | Bool | on / off | off |  |
| 199 | `cl_solo` | Classic Solo | Mixer | Bool | on / off | off |  |
| 200 | `cl_send_rev` | Classic Send Reverb | Sends | Float | 0 … 1 | 0 |  |
| 201 | `cl_send_dly` | Classic Send Delay | Sends | Float | 0 … 1 | 0 |  |
| 202 | `cl_send_mod` | Classic Send Modulation | Sends | Float | 0 … 1 | 0 |  |
| 203 | `cl_send_spc` | Classic Send Spatial | Sends | Float | 0 … 1 | 0 |  |
| 204 | `cl_send_master` | Classic Send Master | Sends | Float | 0 … 1 | 1 |  |
| 205 | `cl_send_pre` | Classic Sends Pre-Fader | Sends | Bool | on / off | off |  |
| 206 | `cl_send_on` | Classic Sends On | Sends | Bool | on / off | on |  |
| 207 | `ex_level` | Experimental Level | Mixer | Float | -60 … 6 | 0 | dB |
| 208 | `ex_pan` | Experimental Pan | Mixer | Float | -1 … 1 | 0 |  |
| 209 | `ex_width` | Experimental Width | Mixer | Float | 0 … 200 | 100 | % |
| 210 | `ex_mute` | Experimental Mute | Mixer | Bool | on / off | off |  |
| 211 | `ex_solo` | Experimental Solo | Mixer | Bool | on / off | off |  |
| 212 | `ex_send_rev` | Experimental Send Reverb | Sends | Float | 0 … 1 | 0 |  |
| 213 | `ex_send_dly` | Experimental Send Delay | Sends | Float | 0 … 1 | 0 |  |
| 214 | `ex_send_mod` | Experimental Send Modulation | Sends | Float | 0 … 1 | 0 |  |
| 215 | `ex_send_spc` | Experimental Send Spatial | Sends | Float | 0 … 1 | 0 |  |
| 216 | `ex_send_master` | Experimental Send Master | Sends | Float | 0 … 1 | 1 |  |
| 217 | `ex_send_pre` | Experimental Sends Pre-Fader | Sends | Bool | on / off | off |  |
| 218 | `ex_send_on` | Experimental Sends On | Sends | Bool | on / off | on |  |
| 219 | `ci_level` | Cinema Level | Mixer | Float | -60 … 6 | 0 | dB |
| 220 | `ci_pan` | Cinema Pan | Mixer | Float | -1 … 1 | 0 |  |
| 221 | `ci_width` | Cinema Width | Mixer | Float | 0 … 200 | 100 | % |
| 222 | `ci_mute` | Cinema Mute | Mixer | Bool | on / off | off |  |
| 223 | `ci_solo` | Cinema Solo | Mixer | Bool | on / off | off |  |
| 224 | `ci_send_rev` | Cinema Send Reverb | Sends | Float | 0 … 1 | 0 |  |
| 225 | `ci_send_dly` | Cinema Send Delay | Sends | Float | 0 … 1 | 0 |  |
| 226 | `ci_send_mod` | Cinema Send Modulation | Sends | Float | 0 … 1 | 0 |  |
| 227 | `ci_send_spc` | Cinema Send Spatial | Sends | Float | 0 … 1 | 0 |  |
| 228 | `ci_send_master` | Cinema Send Master | Sends | Float | 0 … 1 | 1 |  |
| 229 | `ci_send_pre` | Cinema Sends Pre-Fader | Sends | Bool | on / off | off |  |
| 230 | `ci_send_on` | Cinema Sends On | Sends | Bool | on / off | on |  |
| 231 | `rev_on` | Reverb On | Reverb | Bool | on / off | on |  |
| 232 | `rev_mode` | Reverb Mode | Reverb | Choice | Vintage Plate, Studio Room, Large Hall, Dark Hall, Shimmer, Infinite Reverb, Cinematic Space | 0 |  |
| 233 | `rev_time` | Reverb Time | Reverb | Float | 0. … 10. | 5. |  |
| 234 | `rev_predelay` | Reverb Pre-delay | Reverb | Float | 0. … 250. | 15. | ms |
| 235 | `rev_decay` | Reverb Decay | Reverb | Float | 0.2 … 20. | 2.5 | s |
| 236 | `rev_damping` | Reverb Damping | Reverb | Float | 0. … 1. | 0.4 |  |
| 237 | `rev_density` | Reverb Density | Reverb | Float | 0. … 1. | 0.7 |  |
| 238 | `rev_diffusion` | Reverb Diffusion | Reverb | Float | 0. … 1. | 0.7 |  |
| 239 | `rev_mod` | Reverb Modulation | Reverb | Float | 0. … 1. | 0.3 |  |
| 240 | `rev_width` | Reverb Width | Reverb | Float | 0. … 1.5 | 1. |  |
| 241 | `rev_mix` | Reverb Return | Reverb | Float | 0. … 10. | 7. |  |
| 242 | `dly_on` | Delay On | Delay | Bool | on / off | on |  |
| 243 | `dly_mode` | Delay Mode | Delay | Choice | Tape Echo, Analog Delay, Digital Delay, Ping Pong, Stereo Delay, Multi-Tap, Diffusion Delay | 0 |  |
| 244 | `dly_time` | Delay Time | Delay | Float | 1. … 2000. | 375. | ms |
| 245 | `dly_sync` | Delay Tempo Sync | Delay | Bool | on / off | off |  |
| 246 | `dly_div` | Delay Division | Delay | Choice | note divisions 1/1 ... 1/32 (dotted, triplet) | 8 |  |
| 247 | `dly_feedback` | Delay Feedback | Delay | Float | 0. … 1. | 0.35 |  |
| 248 | `dly_tone` | Delay Tone | Delay | Float | -1. … 1. | 0. |  |
| 249 | `dly_lowcut` | Delay Low Cut | Delay | Float | 20. … 2000. | 120. | Hz |
| 250 | `dly_hicut` | Delay High Cut | Delay | Float | 1000. … 20000. | 9000. | Hz |
| 251 | `dly_saturation` | Delay Saturation | Delay | Float | 0. … 1. | 0.25 |  |
| 252 | `dly_mod` | Delay Modulation | Delay | Float | 0. … 1. | 0.2 |  |
| 253 | `dly_spread` | Delay Stereo Spread | Delay | Float | 0. … 1. | 0.4 |  |
| 254 | `dly_pingpong` | Delay Ping Pong | Delay | Bool | on / off | off |  |
| 255 | `dly_mix` | Delay Return | Delay | Float | 0. … 10. | 6. |  |
| 256 | `mod_on` | Modulation On | Modulation | Bool | on / off | on |  |
| 257 | `mod_mode` | Modulation Type | Modulation | Choice | Chorus, Ensemble, Flanger, Phaser, Dimension, Stereo Modulation | 1 |  |
| 258 | `mod_rate` | Mod Rate | Modulation | Float | 0.01 … 10. | 0.6 | Hz |
| 259 | `mod_depth` | Mod Depth | Modulation | Float | 0. … 1. | 0.5 |  |
| 260 | `mod_feedback` | Mod Feedback | Modulation | Float | -0.95 … 0.95 | 0. |  |
| 261 | `mod_phase` | Mod Phase | Modulation | Float | 0. … 180. | 90. | deg |
| 262 | `mod_width` | Mod Width | Modulation | Float | 0. … 1. | 1. |  |
| 263 | `mod_sync` | Mod Tempo Sync | Modulation | Bool | on / off | off |  |
| 264 | `mod_div` | Mod Division | Modulation | Choice | note divisions 1/1 ... 1/32 (dotted, triplet) | 0 |  |
| 265 | `mod_mix` | Mod Return | Modulation | Float | 0. … 10. | 7. |  |
| 266 | `spc_on` | Spatial On | Spatial | Bool | on / off | on |  |
| 267 | `spc_mode` | Spatial Type | Spatial | Choice | Stereo Width, Micro Shift, Haas, Stereo Diffusion, Stereo Movement, Spatial Depth | 0 |  |
| 268 | `spc_width` | Spatial Width | Spatial | Float | 0. … 10. | 6. |  |
| 269 | `spc_depth` | Spatial Depth | Spatial | Float | 0. … 10. | 4. |  |
| 270 | `spc_shift` | Micro Shift | Spatial | Float | 0. … 30. | 8. | cent |
| 271 | `spc_haas` | Haas Delay | Spatial | Float | 0. … 30. | 12. | ms |
| 272 | `spc_rate` | Movement Rate | Spatial | Float | 0.01 … 5. | 0.2 | Hz |
| 273 | `spc_mono_low` | Mono Below | Spatial | Float | 20. … 500. | 120. | Hz |
| 274 | `spc_mix` | Spatial Return | Spatial | Float | 0. … 10. | 6. |  |
| 275 | `sat_on` | Saturation On | Saturation | Bool | on / off | on |  |
| 276 | `sat_mode` | Saturation Type | Saturation | Choice | Tube, Transformer, Tape, Harmonic Exciter | 0 |  |
| 277 | `sat_drive` | Sat Drive | Saturation | Float | -12. … 24. | 0. | dB |
| 278 | `sat_bias` | Sat Bias | Saturation | Float | -1. … 1. | 0. |  |
| 279 | `sat_tone` | Sat Tone | Saturation | Float | -1. … 1. | 0. |  |
| 280 | `sat_harmonics` | Sat Harmonics | Saturation | Float | 0. … 1. | 0.3 |  |
| 281 | `sat_asymmetry` | Sat Asymmetry | Saturation | Float | 0. … 1. | 0.2 |  |
| 282 | `sat_output` | Sat Output | Saturation | Float | -24. … 12. | 0. | dB |
| 283 | `sat_mix` | Sat Mix | Saturation | Float | 0. … 100. | 100. | % |
| 284 | `eq_on` | Master EQ On | EQ | Bool | on / off | on |  |
| 285 | `eq_low_freq` | Low Freq | EQ | Float | 20. … 500. | 100. | Hz |
| 286 | `eq_low_gain` | Low Gain | EQ | Float | -12. … 12. | 0. | dB |
| 287 | `eq_lm_freq` | Low-Mid Freq | EQ | Float | 100. … 2000. | 400. | Hz |
| 288 | `eq_lm_gain` | Low-Mid Gain | EQ | Float | -12. … 12. | 0. | dB |
| 289 | `eq_lm_q` | Low-Mid Q | EQ | Float | 0.3 … 8. | 1. |  |
| 290 | `eq_hm_freq` | High-Mid Freq | EQ | Float | 800. … 10000. | 3000. | Hz |
| 291 | `eq_hm_gain` | High-Mid Gain | EQ | Float | -12. … 12. | 0. | dB |
| 292 | `eq_hm_q` | High-Mid Q | EQ | Float | 0.3 … 8. | 1. |  |
| 293 | `eq_high_freq` | High Freq | EQ | Float | 2000. … 20000. | 10000. | Hz |
| 294 | `eq_high_gain` | High Gain | EQ | Float | -12. … 12. | 0. | dB |
| 295 | `eq_low_cut` | Low Cut | EQ | Float | 10. … 1000. | 10. | Hz |
| 296 | `eq_high_cut` | High Cut | EQ | Float | 2000. … 22000. | 22000. | Hz |
| 297 | `eq_tilt` | Tilt | EQ | Float | -6. … 6. | 0. | dB |
| 298 | `lfo1_rate` | LFO 1 Rate | ModSources | Float | 0.01 … 20. | 0.5 | Hz |
| 299 | `lfo1_shape` | LFO 1 Shape | ModSources | Choice | Sine, Triangle, Saw, Square, Random, S&H, Chaos | 0 |  |
| 300 | `lfo1_sync` | LFO 1 Sync | ModSources | Bool | on / off | off |  |
| 301 | `lfo1_div` | LFO 1 Division | ModSources | Choice | note divisions 1/1 ... 1/32 (dotted, triplet) | 4 |  |
| 302 | `lfo2_rate` | LFO 2 Rate | ModSources | Float | 0.01 … 20. | 0.13 | Hz |
| 303 | `lfo2_shape` | LFO 2 Shape | ModSources | Choice | Sine, Triangle, Saw, Square, Random, S&H, Chaos | 1 |  |
| 304 | `lfo2_sync` | LFO 2 Sync | ModSources | Bool | on / off | off |  |
| 305 | `lfo2_div` | LFO 2 Division | ModSources | Choice | note divisions 1/1 ... 1/32 (dotted, triplet) | 0 |  |
| 306 | `rnd_rate` | Random Rate | ModSources | Float | 0.01 … 20. | 0.5 | Hz |
| 307 | `sh_rate` | S&H Rate | ModSources | Float | 0.1 … 30. | 4. | Hz |
| 308 | `env_attack` | Follower Attack | ModSources | Float | 0.1 … 500. | 10. | ms |
| 309 | `env_release` | Follower Release | ModSources | Float | 5. … 5000. | 250. | ms |
| 310 | `mm1_on` | Mod 1 On | ModMatrix | Bool | on / off | off |  |
| 311 | `mm1_source` | Mod 1 Source | ModMatrix | Choice | LFO 1, LFO 2, Random, S&H, Envelope, Input Follower, Tempo Ramp, MIDI CC | 0 |  |
| 312 | `mm1_dest` | Mod 1 Dest | ModMatrix | Choice | None + 62 destinations | 0 |  |
| 313 | `mm1_amount` | Mod 1 Amount | ModMatrix | Float | -1 … 1 | 0 |  |
| 314 | `mm1_polarity` | Mod 1 Polarity | ModMatrix | Choice | Bipolar, Unipolar | 0 |  |
| 315 | `mm1_cc` | Mod 1 MIDI CC | ModMatrix | Int | 0 … 127 | 1 |  |
| 316 | `mm2_on` | Mod 2 On | ModMatrix | Bool | on / off | off |  |
| 317 | `mm2_source` | Mod 2 Source | ModMatrix | Choice | LFO 1, LFO 2, Random, S&H, Envelope, Input Follower, Tempo Ramp, MIDI CC | 0 |  |
| 318 | `mm2_dest` | Mod 2 Dest | ModMatrix | Choice | None + 62 destinations | 0 |  |
| 319 | `mm2_amount` | Mod 2 Amount | ModMatrix | Float | -1 … 1 | 0 |  |
| 320 | `mm2_polarity` | Mod 2 Polarity | ModMatrix | Choice | Bipolar, Unipolar | 0 |  |
| 321 | `mm2_cc` | Mod 2 MIDI CC | ModMatrix | Int | 0 … 127 | 1 |  |
| 322 | `mm3_on` | Mod 3 On | ModMatrix | Bool | on / off | off |  |
| 323 | `mm3_source` | Mod 3 Source | ModMatrix | Choice | LFO 1, LFO 2, Random, S&H, Envelope, Input Follower, Tempo Ramp, MIDI CC | 0 |  |
| 324 | `mm3_dest` | Mod 3 Dest | ModMatrix | Choice | None + 62 destinations | 0 |  |
| 325 | `mm3_amount` | Mod 3 Amount | ModMatrix | Float | -1 … 1 | 0 |  |
| 326 | `mm3_polarity` | Mod 3 Polarity | ModMatrix | Choice | Bipolar, Unipolar | 0 |  |
| 327 | `mm3_cc` | Mod 3 MIDI CC | ModMatrix | Int | 0 … 127 | 1 |  |
| 328 | `mm4_on` | Mod 4 On | ModMatrix | Bool | on / off | off |  |
| 329 | `mm4_source` | Mod 4 Source | ModMatrix | Choice | LFO 1, LFO 2, Random, S&H, Envelope, Input Follower, Tempo Ramp, MIDI CC | 0 |  |
| 330 | `mm4_dest` | Mod 4 Dest | ModMatrix | Choice | None + 62 destinations | 0 |  |
| 331 | `mm4_amount` | Mod 4 Amount | ModMatrix | Float | -1 … 1 | 0 |  |
| 332 | `mm4_polarity` | Mod 4 Polarity | ModMatrix | Choice | Bipolar, Unipolar | 0 |  |
| 333 | `mm4_cc` | Mod 4 MIDI CC | ModMatrix | Int | 0 … 127 | 1 |  |
| 334 | `mm5_on` | Mod 5 On | ModMatrix | Bool | on / off | off |  |
| 335 | `mm5_source` | Mod 5 Source | ModMatrix | Choice | LFO 1, LFO 2, Random, S&H, Envelope, Input Follower, Tempo Ramp, MIDI CC | 0 |  |
| 336 | `mm5_dest` | Mod 5 Dest | ModMatrix | Choice | None + 62 destinations | 0 |  |
| 337 | `mm5_amount` | Mod 5 Amount | ModMatrix | Float | -1 … 1 | 0 |  |
| 338 | `mm5_polarity` | Mod 5 Polarity | ModMatrix | Choice | Bipolar, Unipolar | 0 |  |
| 339 | `mm5_cc` | Mod 5 MIDI CC | ModMatrix | Int | 0 … 127 | 1 |  |
| 340 | `mm6_on` | Mod 6 On | ModMatrix | Bool | on / off | off |  |
| 341 | `mm6_source` | Mod 6 Source | ModMatrix | Choice | LFO 1, LFO 2, Random, S&H, Envelope, Input Follower, Tempo Ramp, MIDI CC | 0 |  |
| 342 | `mm6_dest` | Mod 6 Dest | ModMatrix | Choice | None + 62 destinations | 0 |  |
| 343 | `mm6_amount` | Mod 6 Amount | ModMatrix | Float | -1 … 1 | 0 |  |
| 344 | `mm6_polarity` | Mod 6 Polarity | ModMatrix | Choice | Bipolar, Unipolar | 0 |  |
| 345 | `mm6_cc` | Mod 6 MIDI CC | ModMatrix | Int | 0 … 127 | 1 |  |
| 346 | `mm7_on` | Mod 7 On | ModMatrix | Bool | on / off | off |  |
| 347 | `mm7_source` | Mod 7 Source | ModMatrix | Choice | LFO 1, LFO 2, Random, S&H, Envelope, Input Follower, Tempo Ramp, MIDI CC | 0 |  |
| 348 | `mm7_dest` | Mod 7 Dest | ModMatrix | Choice | None + 62 destinations | 0 |  |
| 349 | `mm7_amount` | Mod 7 Amount | ModMatrix | Float | -1 … 1 | 0 |  |
| 350 | `mm7_polarity` | Mod 7 Polarity | ModMatrix | Choice | Bipolar, Unipolar | 0 |  |
| 351 | `mm7_cc` | Mod 7 MIDI CC | ModMatrix | Int | 0 … 127 | 1 |  |
| 352 | `mm8_on` | Mod 8 On | ModMatrix | Bool | on / off | off |  |
| 353 | `mm8_source` | Mod 8 Source | ModMatrix | Choice | LFO 1, LFO 2, Random, S&H, Envelope, Input Follower, Tempo Ramp, MIDI CC | 0 |  |
| 354 | `mm8_dest` | Mod 8 Dest | ModMatrix | Choice | None + 62 destinations | 0 |  |
| 355 | `mm8_amount` | Mod 8 Amount | ModMatrix | Float | -1 … 1 | 0 |  |
| 356 | `mm8_polarity` | Mod 8 Polarity | ModMatrix | Choice | Bipolar, Unipolar | 0 |  |
| 357 | `mm8_cc` | Mod 8 MIDI CC | ModMatrix | Int | 0 … 127 | 1 |  |
