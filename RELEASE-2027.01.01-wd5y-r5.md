# NereusSDR 2027.01.01-wd5y-r5 - demand-mode low-power refinement and xPA trigger

Continues **2027.01.01-wd5y-r4**. Display `2027.01.01-wd5y-r5`; MSI product
version `2.1.1.5`. All earlier tags, releases, settings and artifacts remain
preserved. Receive-only; settings schema remains v11.

## What this changes

- **Demand mode refines low feedback automatically.** When PS-A demand mode
  holds a calibration with feedback at or below 128 **and** TX step
  attenuation is already at the board minimum (0 dB on standard boards, so
  Auto-Attenuate cannot raise feedback), PureSignal now queues bounded extra
  Single-Cal refinement passes (up to 8 per key) instead of holding the first
  fit. Refinement stops when feedback enters 129–181, when TX ATT can move
  again, on key-up, or at the cap. This addresses the 5 W / feedback 44 case
  where one Single-Cal produced lower IMD3 than continuous PS-A.
- **External PA (xPA) changes arm demand recalibration.** The OC-output xPA
  enable is not the amplifier's PTT edge (MOX/two-tone already re-arms demand
  mode on every key), but switching between barefoot and the external amp
  changes the RF path. `OcMatrix::extPaEnabledChanged` now marks the demand
  snapshot stale so the next trigger recalibrates against the current xPA
  state.
- **Visible low-power note.** The PureSignal window, checkbox tooltip and
  manual explain the 5 W / 0 dB TX ATT behavior, the automatic refinement,
  and the xPA re-arm. The r4 StayOn reset-pipeline fix, feedback thresholds
  (129–181, target 152.293), target math, clamps and all earlier features are
  unchanged.

## Verification

- New tests cover bounded low-feedback refinement, in-range/ATT-movable hold
  behavior, and the xPA change trigger; `tst_psform` checks the revised note.
- The related PureSignal suites and `overlay/verify.ps1` are re-run; the
  15-patch overlay series is re-exported for this revision.

## Artifacts

- MSI `bin\Installers\NereusSDR-2027.01.01-wd5y-r5-Windows-x64.msi`,
  `.wixpdb`, portable zip `NereusSDR-2027.01.01-wd5y-r5-portable.zip`.
- Live settings are backed up before install and preserved; install
  verification is reported with the release hand-off.
