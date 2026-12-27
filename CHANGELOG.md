# FreeBass changelog

## 0.2.0 (2026-12-27)
- **Sound locked: model v0.2 (RENAISSANCE).** Refit on the R Bass captures plus 96 kHz renders of real music
  (a held-out song is 2 to 4 dB closer to R Bass at every null-test setting). New cubic term in the upward
  compressor law, knee lowered (quiet bass is lifted further, as in R Bass), new filter and limiter values.
  Constants: `Source/FreeBassEngine.h`, `docs/freebass_model_v0.2.json`.
- **On 396 Core 0.8.2** (`modules/core396`, unchanged): presets and A/B, ECO (Ecosystem bus, send, The Core),
  the 396 logo as POWER, credits / info / block diagram (click the name), the Core footer (MIX, PEAK / RMS / LUFS /
  GR / GON / OSC meters, FILTER, PHASE, REAL-TIME / ECO / RENDER oversampling, DELTA), resizable window.
- FreeBass's own panel and controls as in 0.1 (Frequency, Intensity, Gain, Original Bass, HARMONICS and OUTPUT
  meters, CLIP light), in the Ecosystem colours; the Core's parts use the same colours.
- Window 600 x 624 (resizable): name, ECO and the 396 logo on top, presets and A/B under them; a row with
  PROFILE (REN; WARM and HOT shown, coming next), the FREQUENCY slider and ORIGINAL BASS; then INTENSITY (fader +
  HARMONICS meter) and GAIN (fader + the Core's LEVEL meter standing up: PEAK / RMS / LUFS / GON in one row, thin
  IN / OUT columns with IN / OUT / OUT-IN readouts; GON large, CORRELATION / BALANCE and the OUTPUT readouts under it;
  no GR or OSC — the limiter's GR shows on the HARMONICS meter); the Core footer in one row (MIX, FILTER, PHASE, REAL-TIME / ECO / RENDER, DELTA).
- 396 Core 0.8.3 (upstream, unchanged): footer toggles (FILTER CLEAN | AIR, PHASE one button ANALOG / LINEAR,
  REAL-TIME and RENDER 2X 4X 8X; click the lit one to turn it off) and FreeBass's additions taken upstream
  (`Config::meterInFooter`, `Config::footerStacked`, `VerticalLevelMeters`, `LevelMeters::setStackedLayout`).
- Defaults keep the locked sound: oversampling OFF (live and render), FILTER OFF, MIX 100 %. The Core's INPUT /
  OUTPUT / P-P are off (`ioInFooter = false`): FreeBass's Gain sets the level.
- Latency: the Ecosystem's fixed 64 samples (128 at 88.2/96 kHz), like every 396 plug-in (was 0).
- v0.1 sessions open with their settings (same parameter IDs and state tag).
- Factory presets: Default, Small Speakers, Deep 808, Parallel Body.

## 0.1.1 (2026-12-26)
- Built for macOS 10.15 Catalina and later.

## 0.1.0 (2026-11-10)
- First version: the R Bass model v0.
