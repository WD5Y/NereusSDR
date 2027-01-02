# NereusSDR 2027.01.01-wd5y-r8 - IMD3 auto-enable, Smooth trackbar, exit-script reliability

Continues **2027.01.01-wd5y-r7**. Display `2027.01.01-wd5y-r8`; MSI product
version `2.1.1.8`. All earlier tags, releases, settings and artifacts remain
preserved. Receive-only; settings schema remains v11.

## What this changes

- **WD5Y overlay item (host features; WDSP/Thetis attribution preserved).**

### One-shot Auto-tune turns IMD3 measurements on for the bench

- If the **IMD3** measurement/overlay button is off when a local two-tone
  Auto-tune bench begins (or one-shot Auto-tune is checked during an active
  two-tone test), PureSignal now turns IMD3 measurements on automatically
  before the sweep needs valid frames. The button/overlay/rack checks stay
  in sync through the existing `show2ToneMeasurementsChanged` path, and IMD3
  remains on after the sweep so the final result can be inspected.
- This also removes the "sweep never clears" confusion when IMD3 was off:
  valid frames start the one-shot sweep, and the existing r7 completion/
  failure/cancel path unchecks Auto-tune. The checkbox label, tooltip,
  status lines, Manual / Auto test steps dialog and manual document the
  behavior.

### Panadapter Smoothing trackbar in the Display pill

- Added a **Smooth:** trackbar (PTB) to the Display pill's **FFT** page.
  One movement applies a coordinated smoothing profile covering the
  **Spectrum** and **FFT & Engine** controls the operator previously had to
  set separately:
  - **Off**: Peak, Log Recursive, 30 ms, 4096 FFT, Blackman-Harris 4T, 30 FPS
  - **Light**: Average, Log Recursive, 120 ms, 8192 FFT, Hann, 30 FPS
  - **Medium**: Average, Log Recursive, 250 ms, 16384 FFT, Hann, 30 FPS
  - **Smooth**: Average, Log Recursive, 350 ms, 32768 FFT, Hann, 30 FPS
  - **Extra**: Average, Log Recursive, 650 ms, 32768 FFT, Hann, 30 FPS
- It sets this pan's Spectrum Detector, Averaging and Avg Time together with
  the station's Fixed sizing, FFT Size, Window and FPS. The trackbar seeds
  from the current Spectrum smoothing values, follows changes made in Setup
  or individual pill rows, and shows the profile name. Existing individual
  controls remain available for finer adjustment.

### Exit script runs before shutdown teardown (Denkovi relays)

- The **MainWindow close path now starts the configured exit script at the
  beginning of normal window close**, before audio/WDSP/radio teardown.
  Previously the script ran only on `QCoreApplication::aboutToQuit`; a
  shutdown abort/crash after audio teardown (observed as a Windows
  `0xc0000374` exit fault) skipped `aboutToQuit`, leaving the Denkovi relays
  on until the next launch/exit.
- `ScriptRunner::runStopScript()` is now once-per-app-exit and idempotent,
  waits up to 15 s for both Denkovi relay commands, and logs start/finish or
  timeout to the app log. The `aboutToQuit` fallback remains for non-window
  exits and skips when closeEvent already started the script.
- `tst_script_runner` verifies a stop script runs exactly once across the
  closeEvent + aboutToQuit sequence.

## Verification

- `tst_puresignal_coordinator` covers automatic IMD3 enable when arming
  during an active two-tone bench and at sweep start, plus one-shot uncheck
  after completion/failure/cancel.
- `tst_psform` covers the updated control/status notation; `tst_script_runner`
  covers once-per-exit stop-script execution; Display pill/spectrum overlay
  tests and the existing PureSignal/PS3/step-ATT/link/conformance suites are
  re-run. Overlay verification and the 15-patch series are re-exported for r8.

## Artifacts

- MSI `bin\Installers\NereusSDR-2027.01.01-wd5y-r8-Windows-x64.msi`,
  `.wixpdb`, portable zip `NereusSDR-2027.01.01-wd5y-r8-portable.zip`.
- Live settings are backed up before install and preserved; install
  verification is reported with the release hand-off.
