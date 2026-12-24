# NereusSDR 2026.12.21-wd5y - reviewed upstream branch update

This new WD5Y version builds on **2026.12.20-wd5y** (official **WDSP 2.2.0**,
version 220, with the complete WD5Y/Nereus WDSP extension set and the complete
WD5Y Nereus overlay). The published `wd5y-2026.12.20` tag, branch history and
release assets remain intact; the 2026.12.21 work is on branch
`wd5y/2026.12.21`.

## Reviewed J.J. Boyd upstream branches

All four new `boydsoftprez/NereusSDR` branches for 2026-12-20/21 were
reviewed. Parts of the WD5Y overlay had already been adapted upstream, so
only the compatible improvements were taken; WD5Y overlay behaviour is kept.

| Upstream branch / PR | Finding in 2026.12.21 |
|---|---|
| `codex/wd5y-display-build` (PR #917) | Adopted the recalled/DSR waterfall-row palette resolution once per row, and the `roundingAtS9` regression test for both S-meter readouts. The FFTW both-precision import-library fix, the S9 `S9+0` rounding fix and the edge-splitter docked-geometry guard were already present in the WD5Y tree and are not duplicated. |
| `codex/wd5y-pa-tile` (PR #918) | Adopted the per-window status-tile display smoothing and 10 Hz pacing: `src/gui/widgets/PaReadingSmoother.h` and `PaRowDisplay.h`, wired in `MainWindow`. The status-bar PA tile keeps WD5Y's 250 ms filter and pacing, now resets on source/connection/calibration changes and paints the latest sample after a burst; `RadioModel` telemetry, logs, Core telemetry, calibration and protection stay raw. The old core-wide smoother in `src/core/PaReadingSmoother.h` is removed. |
| `codex/wdsp-2.2.0-integration` (PR #916) | Integrated in separate WD5Y feature-block commits: (1) TAPR WDSP 2.2.0 integration and all four bundled NNR models (Voice Standard/Premium, CW Standard/Premium), training-band boundary handling, linked version/model publication and Windows `NereusCore` WDSP export; (2) remembered CW/voice NNR choices, WDSP broadband/floor nulling controls, PureSignal feedback, true-peak ALC and all four CFC sizes; (3) paired-desktop broadband nulling (diversity control v2, live pair ownership, estimator state, v1 compatibility) with station-link fixtures/surface aligned to WD5Y's extra properties and defaults. The WD5Y-adapted safety fixes from `c4f1fbd6b` (exit publication order, partial PureSignal teardown guard, interrupted-save impulse-cache validation/recovery) and the `source-manifest.csv`/license census are included, with verification/follow-up commits for remote nulling/PureSignal-pause, iOS station-contract tests, Pi 5 NNR timings, playback backlog tracking and live-bit-at-exit test coverage. All WD5Y WDSP extensions and overlay behaviour are retained; see `docs/architecture/2026-12-21-wdsp-2.2.0-upstream-integration-task.md` for the commit list. |
| `codex/wdsp-2.2.0` | Redundant for WD5Y: it is an opt-in experimental TAPR 2.2.0 backend over a 2.10 default, while WD5Y already vendors full WDSP 2.2.0 with its extensions. Not adopted. |

## Signal / Max Bin RX meter selection retained

The fifth S-meter RX mode **Signal / Max Bin** (`SMeter_RxSelect` value 4) is
not part of J.J. Boyd's upstream PRs; it remains in place in WD5Y 12.21:

- Quiet band keeps the exact Max Bin noise-floor reading.
- A signal in the active filter width reads true in-filter channel power with
  noise PSD estimated from bins outside the passband (4-sigma significance
  gate), peak-detected with fast attack and 10 dB/s release.
- S9 = -73 dBm, S0 = -127 dBm, 6 dB per S-unit, slice RX offset applied once.
- `tests/tst_smeter_signal_maxbin.cpp` verifies a true calibrated -73 dBm
  reference carrier, linearity from minimal signal to peak (including a
  wideband signal filling the filter), exact quiet-band Max Bin floor and the
  peak hold.

## Version and packaging

- Project version `2026.12.21`; display/title `2026.12.21-wd5y`; MSI product
  version `1.12.21.0`; installer docs stage `RELEASE-2026.12.21-wd5y.md`.
- Full WDSP 2.2.0 (version 220) and the full WD5Y overlay remain; overlay
  patch series, documentation, verify checks, local deploy tree, MSI, portable
  ZIP and local install move to 2026.12.21-wd5y.

## Follow-up updates (2026-12-24)

- **Highest CPU and GPU priority (Setup > General > Options):** an optional
  persisted checkbox (`GeneralHighPriority`) raises NereusSDR to the Windows
  High CPU priority class and High WDDM GPU scheduling class at startup and
  live when toggled, restoring the prior classes when unchecked. Realtime is
  deliberately not used because it can starve audio/display drivers.
- **GPU badge NA on CPU-only systems:** the console GPU badge stays visible
  and reads `NA` when no hardware GPU is detected or the process has no GPU
  engine activity (CPU rendering), instead of disappearing or showing 0%.
- **Four-model NNR selections everywhere:** DSP > NR now lists NNR Voice
  Standard, NNR Voice Premium, NNR CW Standard and NNR CW Premium, matching
  the Setup > DSP > NNR Model selector and the VFO flag's NNR popup. The NNR
  Model Files dialog labels its replaceable slots Voice Standard model and
  Voice Premium model.

## WD5Y overlay addition — PureSignal 3.0 fine-tuning (2026-12-24)

This is a **WD5Y overlay addition**, combining optional WDSP 2.2.0 control
hooks into one fine-tuning surface for the stock PureSignal 3.0 engine. It is
an integration, not a replacement of WDSP 2.2.0, and it does not claim
authorship of the upstream algorithms or controls:

- **WDSP 2.2.0 PureSignal 3.0** remains the calibration engine, by **Warren
  Pratt (NR0V)** and WDSP contributors (GPLv2-or-later). Optional per-channel
  setters live only in the overlay's vendored `third_party/wdsp/src/calcc.c`;
  every default is the stock 2.2.0 constant, so callers that do not use the
  setters get the unmodified engine.
- Controls and names follow **Thetis** by **Richard Samphire (MW0LGE)** and
  Thetis contributors (STBL/EMA alpha, Pin/Pin alpha, TINT, Outlier, EQ/PSEQ,
  DCB), plus custom WDSP/PSForm work; the Anvelina Pro 3 feedback-target
  offset and advanced experiments follow **Yurij (EU2AV)** and contributors'
  custom Thetis/WDSP work. Model defaults (10 dB feedback target offset on
  Anvelina Pro 3, 0 dB elsewhere; hardware peak 0.2899; 192 kHz feedback) are
  from Thetis `PSForm.cs` / `clsHardwareSpecific.cs`.
- The host is **NereusSDR** by **J.J. Boyd (KG4VCF)** and contributors; the
  overlay only exposes and persists these existing WDSP controls in the
  PureSignal window.

PureSignal window additions: STBL, EMA alpha, Pin, Pin alpha, TINT mapped to
NURBS fit resolution (16x256 → 20 control points stock, 8x512 → 12, 4x1024 →
8), Outlier enable/sigma, EQ density, DCB enable/cap, and the feedback-target
offset (`target = 152.293 x 10^(-dB/20)`; indicator zones, Auto-Attenuate
thresholds and single-cal range follow it). Anvelina Pro 3 defaults to 10 dB
extra attenuation; a per-radio override allows 0–20 dB. All other WDSP 2.2.0
features (NNR, adaptive/automatic nulling, 384 kHz Broadcast FM, half-band
resampler, CFC/ALC, parameter checking, PureSignal glitch/operating-condition
handling and the WD5Y extensions) are untouched.
