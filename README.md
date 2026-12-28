# FreeBass

A structured model of Waves Renaissance Bass, built from captures of the real plug-in. Part of **The Ecosystem**.

Version 0.3: PROFILE RENAISSANCE (model v0.2, the locked R Bass sound) and WARM (Phatt-Y's IRON transformer as the harmonic generator); HOT comes next. On **396 Core 0.8.3** (`modules/core396`): presets and A/B, ECO, the 396 logo as POWER, credits and block diagram (click the name), the Core footer (MIX, meters, FILTER, oversampling, DELTA), resizable window. JUCE 8.0.4, VST3 + AU, universal macOS 10.15+ build (Apple Silicon + Intel) through GitHub Actions. Latency: the Ecosystem's fixed 64 samples (128 at 96 kHz). Mono or stereo. What changed: `CHANGELOG.md`.

## Controls
| Control | Range | What it does |
|---|---|---|
| Frequency | 32–256 Hz (1 Hz steps), default 80 | Crossover point. Bass below it feeds the harmonic generator. |
| Intensity | −24…+24 dB, default 0 | Level of the processed bass (harmonics + reshaped fundamental). |
| Gain | −30…0 dB, default 0 | Output level, before the final clip. |
| Profile | REN / WARM / HOT, default REN | The harmonic generator. REN = R Bass. WARM = an iron transformer (thick, round, most on the lowest notes; Intensity also drives it). HOT: not built yet (plays REN). |
| Original Bass | Out / In, default Out | Out removes the original bass below Frequency; In keeps it. |

Meters: HARMONICS shows the processed bass (with the path limiter's gain reduction as an orange strip at the top), OUTPUT shows the plug-in output. The CLIP light latches; click it to reset.

## Signal flow (model v0.2; v0 values in docs/freebass_model_v0.json)
1. Crossover per channel: Butterworth 3rd-order high-pass at Frequency; the matching low-pass is added back with Original Bass In.
2. Generator input: (L+R)/2 through a Butterworth 3rd-order low-pass at 1.181 × Frequency.
3. Upward compressor: peak follower (7.7 ms attack, 13.6 ms release), log-cubic gain law with a knee.
4. Two branches, all filters scaled by Frequency: a band-shaped fundamental, and a small polynomial shaper for the harmonics.
5. Intensity, then a path limiter (ceiling −3.09 dBFS, instant attack, 47 ms release).
6. Sum, Gain, hard clip at ±1.0.

All coefficients: `docs/freebass_model_v0.json` and `Source/FreeBassEngine.h`.

## Accuracy (model v0.2, generated bass against R Bass)
- Real music at 96 kHz (four songs, five settings): −17 to −27 dB cancellation; the song left out of the fit: −22 to −27 dB.
- R Bass's own test signals: about the same as v0 overall (−18 to −26 dB at Intensity 0 to +12).
- Still the weakest: Intensity near +24 dB (the limiter) and Frequency 180–256 with deep notes.

## Build
Push to GitHub: the **Build FreeBass** workflow builds the universal VST3 and AU and uploads `FreeBass-macOS.zip` as an artifact.

Local: `cmake -B build && cmake --build build --config Release`. Local tests: `cmake -B build -DFREEBASS_BUILD_TESTS=ON`, then
`FreeBassTests checks`, `FreeBassTests sound <dry.wav> <run_engine renders> <prefix>` (the plug-in = the engine) and
`FreeBassTests render` (panel pictures).

`run_engine` (built with the project) renders a 32-bit float WAV through the engine without JUCE:
`run_engine in.wav out.wav <freq Hz> <intensity dB> <gain dB> <orig 0/1>`.

## Ecosystem
FreeBass joins the Ecosystem through 396 Core (ECO button: bus, send; The Core's bypass, key-only and ECO OS). Next: two more harmonic profiles (WARM, HOT), then the kick key (Push/Duck of the processed bass from an Ecosystem channel), then Freq follows the note.
