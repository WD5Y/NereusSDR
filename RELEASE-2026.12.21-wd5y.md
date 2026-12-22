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
| `codex/wdsp-2.2.0-integration` (PR #916) | Adopted the WD5Y-adapted WDSP 2.2.0 safety fixes: exit publication order in `main.c` (exit event, live bit, then counted worker exit), the `if (b)` guard for partial PureSignal teardown in `calcc.c`, and the interrupted-save impulse-cache validation/recovery refactor in `impulse_cache.c` (with the impulse cache restored to the WDSP build and `fir_bandpass`/minimum-phase caching wired in `fir.c`). The branch's separate TAPR integration features (four bundled NNR models, broadband/floor nulling controls, PureSignal feedback, station/iOS contract changes) are not merged into WD5Y 12.21; they would replace or conflict with the WD5Y/Nereus WDSP extension set and remain upstream work. A separate follow-up task is recorded at `docs/architecture/2026-12-21-wdsp-2.2.0-upstream-integration-task.md`. |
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
