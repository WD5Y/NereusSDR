# NereusSDR 2026.12.29-wd5y-r11 - PS-A demand mode key-down re-arm fix

Continues **2026.12.29-wd5y-r10**. Display `2026.12.29-wd5y-r11`; MSI product
version `1.12.29.11`. All earlier tags, artifacts and settings remain
preserved. Receive-only; schema remains v11.

## Change

- **PS-A demand mode re-arms on every key-down.** With **Recalibrate only
  when needed (PS-A demand)** enabled, the first keyed calibration succeeded
  but the WDSP engine reset on unkey (`state=0`, correction not applied) and
  later keys stayed off: the applied-correction check used the native IQC run
  bit (which can remain set after the engine resets), so demand mode believed
  a correction was still applied and never requested a new Single-Cal. The
  applet then showed `CORRECTION: Off`, `Calibration stage: Reset (0)`,
  feedback `1`, and TX ATT stayed at the forced 31 dB.
- **Fix:** the applied-correction check now uses the calibration engine's
  `info[14]` (the same status shown in the UI), a successful demand
  calibration clears the Single-Cal retry flags cleanly, and demand mode
  issues one Single-Cal request on each MOX key-down so the engine is enabled
  and a correction is applied again. While keyed, the deterministic demand
  triggers (missing correction, TX step attenuation, TX band, calibration
  settings) continue to govern further recalibration. Stock continuous PS-A
  (demand checkbox off) is unchanged.
- **No other behavior changed.** Auto-Attenuate target remains stock 152.293
  (green 129-181); TX ATT readout and safe readback refresh from r10 remain;
  IMD3 measurements still start off every launch; WDSP 2.2.0 calibration
  engine, attribution and schema v11 are unchanged.

## Verification

- `tst_puresignal_coordinator`: **96 passed**, including the new
  `demandMode_rearmsAfterUnkeyReset` regression: after a successful demand
  calibration an engine reset (`state=0`, correction not applied) re-arms
  exactly one Single-Cal request, with no retry loop.
- Overlay re-exported for `2026.12.29-wd5y-r11`; `overlay/verify.ps1`
  passed.
