# Dependencies

| Dependency | Version | Use | Licence notes |
|---|---|---|---|
| JUCE | 8.0.x | Plugin wrappers (VST3/AU/Standalone/AAX), GUI, `juce_dsp` (FFT, oversampling) | AGPLv3 or commercial JUCE licence. A closed-source commercial release requires a JUCE licence. |
| VST3 SDK | bundled with JUCE | VST3 format | Steinberg VST3 licence (dual GPLv3 / proprietary agreement) |
| Apple AudioUnit SDK | Xcode | AU format | Apple developer terms |
| AAX SDK (optional) | current | AAX format | Avid developer agreement + PACE/iLok signing |
| CMake | ≥ 3.22 | Build system | BSD-3 |

No other third-party code is used. All DSP (Jiles–Atherton solver, FDN reverbs, phase vocoder, granular,
limiter, filters) is original code in this repository. The Jiles–Atherton model itself is a published
physical model (Jiles & Atherton, 1986); its use here is an independent implementation.

Nothing is downloaded automatically: there is no `FetchContent`, no package-manager call and no network
access in the build scripts.
