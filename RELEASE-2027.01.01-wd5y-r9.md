# NereusSDR 2027.01.01-wd5y-r9 - one-shot Auto-tune hardening and Keep-best across Single Cal

Continues **2027.01.01-wd5y-r8**. Display `2027.01.01-wd5y-r9`; MSI product
version `2.1.1.9`. All earlier tags, releases, settings and artifacts remain
preserved. Receive-only; settings schema remains v11.

## What this changes

- **WD5Y overlay item (host features; WDSP/Thetis attribution preserved).**

### One-shot Auto-tune arm token cannot be recreated by a later two-tone test

- Completion, failure or cancellation clears both the persisted Auto-tune
  preference and an explicit one-shot arm token. Only a fresh operator check
  sets that token again; ending or restarting a two-tone test no longer
  recreates it from a stale preference value.
- The coordinator now logs explicit arm, sweep start and one-shot completion
  clearing events, and reports when the preference could not be cleared
  instead of claiming it was unchecked.
- `tst_puresignal_coordinator` adds a two-tone signal-path regression test
  (`imd3AutoTune_completedSweepStaysDisarmedAcrossTwoToneReactivation`) that
  completes a sweep, changes conditions back to idle/active, verifies no
  re-arm even with a stale enabled notification, then verifies a fresh check
  still runs exactly one sweep.

### Keep-best IMD3 correction survives Single Cal's forced 31 dB safety state

- **Single Cal turns PS-A off** (Thetis behavior), which arms the key-down
  **force 31 dB safety TX ATT**. Thetis stores 31 into the band's TX ATT slot.
  Because Keep-best keys on `band / TX ATT / xPA`, that transient safety value
  looked like a real TX ATT change, cleared the saved best, and could leave
  the band stuck at 31 dB after Single Cal (the reported ~-30 dB IMD3).
- The step attenuator now remembers the operator's TX ATT before the PS-A-off
  safety gate stores 31. Re-engaging PS-A restores that operator value for
  the keyed path, readback and persistence, and persistence ignores the
  transient forced value. Explicit operator/Auto-Attenuate changes still
  supersede the remembered value.
- Keep-best uses the operator TX ATT for its condition key and skips
  evaluation/restore while the forced 31 dB safety state is active. It does
  not clear the saved best for that transient value. Once PS-A is re-engaged
  (operator TX ATT restored), a later clean two-tone calibration in the same
  condition that measures >2 dB worse restores the kept best correction as
  before.
- The keeper still requires a clean applied calibration plus valid two-tone
  IMD3 frames (3 settle + 5 averaged) in the same band/TX ATT/xPA condition.
  A plain Single Cal by itself has no two-tone IMD3 measurement, so it cannot
  judge or restore a better correction until the bench measurement runs.
- `tst_puresignal_coordinator` adds
  `keepBestCorrection_singleCalForced31PreservesAndRestoresBest`, and
  `tst_step_att_tx_path` checks the operator-value restore on PS-A re-engage.

## Verification

- `tst_puresignal_coordinator`, `tst_step_att_tx_path`, `tst_psform` pass with
  the new one-shot and Keep-best/Single-Cal regression tests.
- Existing PureSignal/PS3, form, Display-pill wiring and link/conformance
  suites are re-run; overlay verification and the patch series are re-exported
  for r9.

## Artifacts

- MSI `bin\Installers\NereusSDR-2027.01.01-wd5y-r9-Windows-x64.msi`,
  `.wixpdb`, portable zip `NereusSDR-2027.01.01-wd5y-r9-portable.zip`.
- Live settings are backed up before install and preserved; install
  verification is reported with the release hand-off.
