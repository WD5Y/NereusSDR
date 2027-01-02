# NereusSDR 2027.01.01-wd5y-r10 - late-bound IMD3 control sync

Continues **2027.01.01-wd5y-r9**. Display `2027.01.01-wd5y-r10`; MSI product
version `2.1.1.10`. All earlier tags, releases, settings and artifacts remain
preserved. Receive-only; settings schema remains v11.

## What this changes

- **WD5Y overlay item (host features; WDSP/Thetis attribution preserved).**

### Auto-enabled IMD3 measurements now update every late/early UI control

- When one-shot Auto-tune turns IMD3 measurements on, the coordinator's
  `show2ToneMeasurementsChanged` state already drove the panadapter display,
  but controls built before the radio's PureSignal coordinator existed could
  miss the change:
  - a PureSignal Bench/embedded form created before connect had no
    coordinator signal connection, so its **Show 2Tone measurements** checkbox
    could remain off while the IMD3 display was up;
  - TxApplet processing rows created before coordinator ready only connected
    when a coordinator was already present, so the **IMD3** button could stay
    off;
  - a PureSignal applet constructed after coordinator ready did not pick up
    the existing coordinator.
- `PsForm::bindPureSignal` now late-binds to `pureSignalCoordinatorReady`,
  disconnects/reconnects cleanly when the coordinator changes, wires the
  measurement/auto-tune/best-correction/error signals, and immediately copies
  the current `show2ToneMeasurements` state into its checkbox.
- `TxApplet::setPureSignal` owns one coordinator measurement connection for
  all current and future processing-row copies and immediately syncs every
  IMD3 button; `PureSignalApplet` binds an already-available coordinator at
  construction.
- Regression coverage:
  - `tst_psform::lateBoundCoordinatorSyncsImd3CheckboxAfterConstruction`
  - `tst_applet_ps_wiring::imd3ButtonsFollowCoordinatorWhenLateBoundOrConstructedAfterReady`

## Verification

- `tst_psform` and `tst_applet_ps_wiring` pass with the new late-binding tests.
- Existing PureSignal/PS3, step-ATT, script, Display-pill wiring and
  link/conformance suites are re-run; overlay verification and the 15-patch
  series are re-exported for r10.

## Artifacts

- MSI `bin\Installers\NereusSDR-2027.01.01-wd5y-r10-Windows-x64.msi`,
  `.wixpdb`, portable zip `NereusSDR-2027.01.01-wd5y-r10-portable.zip`.
- Live settings are backed up before install and preserved; install
  verification is reported with the release hand-off.
