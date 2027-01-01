# NereusSDR 2027.01.01-wd5y-r5 - low-power note for PS-A demand mode

Continues **2027.01.01-wd5y-r4**. Display `2027.01.01-wd5y-r5`; MSI product
version `2.1.1.5`. All earlier tags, releases, settings and artifacts remain
preserved. Receive-only; settings schema remains v11.

## What this changes

- **Documents low-power demand-mode behavior in the PureSignal window.**
  A visible note under **Recalibrate only when needed (PS-A demand)** explains
  that at low power (for example 5 W), feedback can remain below the 129–181
  target even with TX ATT at 0 dB. Demand mode holds a single calibration per
  key/trigger and can produce lower IMD3; leaving it off gives continuous PS-A
  refinement at low power. The checkbox tooltip and the PureSignal manual
  carry the same guidance.
- **No calibration or Auto-Attenuate logic changes.** The r4 StayOn
  Auto-Attenuate reset-pipeline fix, feedback thresholds (129–181, target
  152.293), Auto-Attenuate target math, clamps, and all earlier WD5Y features
  remain unchanged.

## Verification

- `tst_psform` checks the new visible note and its low-power wording.
- The related PureSignal suites and `overlay/verify.ps1` are re-run; the
  15-patch overlay series is re-exported for this revision.

## Artifacts

- MSI `bin\Installers\NereusSDR-2027.01.01-wd5y-r5-Windows-x64.msi`,
  `.wixpdb`, portable zip `NereusSDR-2027.01.01-wd5y-r5-portable.zip`.
- Live settings are backed up before install and preserved; install
  verification is reported with the release hand-off.
