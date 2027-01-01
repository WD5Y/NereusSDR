# NereusSDR 2027.01.01-wd5y-r4 - PureSignal Auto-Attenuate TX ATT reset handshake

Continues **2027.01.01-wd5y-r3**. Display `2027.01.01-wd5y-r4`; MSI product
version `2.1.1.4`. All earlier tags, releases, settings and artifacts remain
preserved. Receive-only; settings schema remains v11.

## What this changes

- **Fixes PureSignal Auto-Attenuate stuck at 31 dB during two-tone /
  Single-Cal / demand-mode transmissions.** When a calibration completes,
  the command state machine enters `StayOn` at the same time Auto-Attenuate
  sees the fresh calibration attempt. `StayOn` used to disable `PSRunCal`
  and the radio-side PureSignal DDC/PsccPump fan-out immediately, before
  WDSP's `pscc()` consumed Auto-Attenuate's reset request. The engine stayed
  in `LSTAYON`, never acknowledged `LRESET` on the matching control serial,
  and Auto-Attenuate waited forever with TX ATT stuck at 31 dB and retained
  raw feedback at 1.
- **Keeps the feedback pipeline alive only while Auto-Attenuate needs it.**
  While an Auto-Attenuate reset/ATT transaction is active (including an
  unkey cancellation drain), or a fresh calibration attempt is waiting for
  the next Auto-Attenuate timer tick, `StayOn` leaves `PSRunCal`/PSEnabled
  running so the reset can be processed. Once Auto-Attenuate finishes or is
  cancelled, `StayOn` parks the engine normally.
- **No change to Auto-Attenuate target math, clamps or safety behavior.**
  The stock feedback target/threshold scaling, per-board clamps, 100 ms
  settle, demand-mode re-arm and continuous PS-A calibration paths are
  preserved.

## Verification

- New regression test `autoAttentionTick_stayOnKeepsPipelineUntilResetAcknowledged`
  drives Single-Cal/demand completion into `StayOn`, verifies PSEnabled stays
  on through the Auto-Attenuate reset wait, applies the TX ATT step, completes
  the 100 ms settle and only then allows `StayOn` to park the engine.
- `tst_puresignal_coordinator` passes 97/97. Related PureSignal, TX
  attenuation and overlay guard suites are re-run; `overlay/verify.ps1` and
  the re-exported 15-patch series are updated for this revision.

## Artifacts

- MSI `bin\Installers\NereusSDR-2027.01.01-wd5y-r4-Windows-x64.msi`,
  `.wixpdb`, portable zip `NereusSDR-2027.01.01-wd5y-r4-portable.zip`.
- Live settings are backed up before install and preserved; install
  verification is reported with the release hand-off.
