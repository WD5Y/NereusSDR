# NereusSDR 2027.01.01-wd5y-r6 - keep best IMD3 correction (condition-scoped)

Continues **2027.01.01-wd5y-r5**. Display `2027.01.01-wd5y-r6`; MSI product
version `2.1.1.6`. All earlier tags, releases, settings and artifacts remain
preserved. Receive-only; settings schema remains v11.

## What this changes

- **WD5Y overlay item (host feature; WDSP/Thetis attribution preserved).**
  The feature is part of the WD5Y overlay series, not an upstream Nereus or
  Thetis claim.
- **Optional “Keep best IMD3 correction” memory.** Under the PureSignal
  bench, the operator can retain the applied correction that produced the best
  measured two-tone IMD3 and automatically restore it when a later calibration
  measures worse. The saved state is **session-scoped and condition-keyed**:
  band, TX ATT and external PA (xPA) state. Changing any of those clears the
  stored best instead of applying a stale barefoot/other-band correction.
  Saved correction files are never overwritten.
- **Safe gates and hysteresis.** Tracking only runs for a local two-tone bench
  with MOX keyed, valid IMD3 frames, a clean successful calibration
  (`info[14] == 1`, `info[6] == 0`), feedback > 0 and ≤ 256, active calibration
  processing, and no pending Auto-Attenuate reset/file operation. It skips
  during IMD3 auto-tune. After each new calibration it waits 3 settle frames,
  averages 5 valid frames, updates the best on a >1 dB improvement, and
  restores the best when a later calibration is >2 dB worse.
- **Native in-memory correction snapshot.** WDSP CALCC/IQC gains a one-slot
  in-memory capture/restore ABI: capture clones the active IQC correction
  curves and EMA state; restore clones them back, retires any in-flight
  calculation epoch and installs through the normal IQC transition. No file
  I/O is involved. TxChannel exposes lane-ordered capture/restore/clear
  wrappers.
- **Visible status.** The PureSignal window has a checkbox, tooltip and status
  line showing stored/updated/restored/cleared best-correction state; each
  change is also logged.

## Verification

- `tst_puresignal_coordinator` covers store, better-update, worse-restore,
  solution-failure gate, and condition-change clearing; existing demand,
  Auto-Attenuate, Auto-tune and lifecycle suites are re-run.
- `tst_ps3_settings_persistence` covers the new persisted default-off setting;
  `tst_psform` checks the checkbox/status; overlay verification and the
  15-patch series are re-exported for r6.

## Artifacts

- MSI `bin\Installers\NereusSDR-2027.01.01-wd5y-r6-Windows-x64.msi`,
  `.wixpdb`, portable zip `NereusSDR-2027.01.01-wd5y-r6-portable.zip`.
- Live settings are backed up before install and preserved; install
  verification is reported with the release hand-off.
