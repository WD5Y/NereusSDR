# NereusSDR 2027.01.01-wd5y-r7 - one-shot IMD3 Auto-tune (auto-unchecks)

Continues **2027.01.01-wd5y-r6**. Display `2027.01.01-wd5y-r7`; MSI product
version `2.1.1.7`. All earlier tags, releases, settings and artifacts remain
preserved. Receive-only; settings schema remains v11.

## What this changes

- **WD5Y overlay item (host feature; WDSP/Thetis attribution preserved).**
  Auto-tune IMD3 is now explicitly **one-shot**: checking the box arms one
  sweep for the next local two-tone bench test, and the box unchecks itself
  when that sweep finishes (successful completion, failure/timeout, or
  automatic cancellation such as two-tone end/gate loss).
- **No automatic repeats.** After a sweep the persisted Auto-tune preference
  is cleared, so ending two-tone and starting another two-tone test stays in
  Manual and does not start a repeat sweep. The operator must check the box
  again for another single sweep.
- **Clear return to Manual.** Completion status reports that tuning was
  applied/saved and Auto-tune was unchecked; failure and automatic cancel
  status lines retain the reason and report that Auto-tune was unchecked.
  Manual unchecking during an active sweep still cancels and restores the
  baseline tuning.
- **Visible notation.** The checkbox reads **Auto-tune IMD3 (one sweep;
  auto-unchecks)**; its tooltip, status lines, Manual / Auto test steps
  dialog, manual and WD5Y overlay inventory all describe the one-shot
  behavior and the need to re-check for another sweep.
- **Preserved behavior.** Only the tuning variables of the sweep change.
  Auto-Cal preference, PS-A demand mode, keep-best-IMD3 correction, saved
  correction files, settings schema v11 and all WD5Y features remain intact.

## Verification

- `tst_puresignal_coordinator` covers the one-shot auto-uncheck after a
  completed sweep, refusal to repeat on the next two-tone conditions until a
  fresh check, fresh-check re-arm, and uncheck after gate loss, overdrive and
  timeout failures.
- `tst_psform` covers the visible notation and checkbox/status update when
  the sweep completes.
- Existing PureSignal coordinator, PSForm, PS3 lifecycle/session/settings,
  step-ATT, mirror-schema and link-manifest/conformance checks are re-run;
  overlay verification and the 15-patch series are re-exported for r7.

## Artifacts

- MSI `bin\Installers\NereusSDR-2027.01.01-wd5y-r7-Windows-x64.msi`,
  `.wixpdb`, portable zip `NereusSDR-2027.01.01-wd5y-r7-portable.zip`.
- Live settings are backed up before install and preserved; install
  verification is reported with the release hand-off.
