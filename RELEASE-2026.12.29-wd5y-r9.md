# NereusSDR 2026.12.29-wd5y-r9 - PureSignal failure visibility and PS-A demand mode

Continues **2026.12.29-wd5y-r8**. Display/title `2026.12.29-wd5y-r9`; MSI
product version `1.12.29.9`. All earlier tags, artifacts and settings remain
preserved. Receive-only; schema remains v11.

## Change

- **AmpView shows failed PureSignal calculations.** WDSP 2.2.0 publishes its
  display snapshot only after every NURBS fit and acceptance gate; an early
  `goto cleanup` failure left AmpView frozen on the previous snapshot. The
  WD5Y overlay's vendored `calcc.c` now publishes the current raw measured
  samples with a flat identity correction (magnitude 1.0, phase 0.0) from
  `publish_display_failure()` on that failed clean-up path, matching WDSP
  1.29's diagnostic display intent
  without changing the 2.2.0 calibration engine. The calculation is still
  rejected; no correction is applied or changed.
- **Explicit PASS / FAIL flag in AmpView and the main PureSignal Bench.** Both
  show the latest native calculation result from `info[0..3]` and `info[6]`:
  **Fit: WAITING** before the first attempt, **Fit: PASS** when the fit and
  solution status are clean, and **Fit: FAIL** with `(top bucket)` or
  `(overdrive)` when those status bits are set. Tooltips list the raw fit and
  solution status words and attempt/success counts.
- **Opt-in PS-A demand mode (`Recalibrate only when needed`).** Off by
  default, preserving stock continuous PS-A. When enabled, PS-A keeps the
  applied correction and runs the existing Single-Cal measurement only when a
  deterministic trigger changes: missing applied correction, TX step
  attenuation change, TX band change, or a calibration-affecting setting
  change. A failed attempt waits for the next trigger change instead of
  retrying continuously. The setting persists per radio under additive
  `pureSignal/RecalibrateOnlyWhenNeeded`; schema is unchanged.
- **Calibration engine unchanged.** NURBS fitting, correction acceptance,
  Auto-Attenuate targets, IMD3 tuning and settings schema remain unchanged.
  Attribution remains **Warren Pratt (NR0V)** and WDSP contributors for the
  engine, **Richard Samphire (MW0LGE)** and Thetis contributors for the host
  logic, **Yurij (EU2AV)** for the optional Anvelina feedback-target
  experiment, and **J.J. Boyd (KG4VCF)** / Nereus contributors for host
  integration.

## Verification

- `tst_ps3_lifecycle`: real-WDSP regression forces the `calc()` failure path
  and verifies `GetPSDisp` publishes raw samples with flat identity
  correction instead of leaving the display empty.
- `tst_ampview_window`: `Fit: WAITING`, `Fit: PASS`, `Fit: FAIL` and
  `Fit: FAIL (top bucket)` status display from raw native status fields.
- `tst_puresignal_coordinator`: demand mode holds correction without
  continuous recalculation and re-arms only on ATT, band, settings or
  missing-correction triggers.
- `tst_ps3_settings_persistence` / `tst_psform`: demand-mode setting persists
  per radio and the checkbox is present, default off.
- Focused PureSignal/AmpView suite and overlay verification re-exported for
  `2026.12.29-wd5y-r9`.
