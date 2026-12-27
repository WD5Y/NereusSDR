# NereusSDR 2026.12.26-wd5y - 2026.12.24 base + 2026-12-26 PureSignal updates

This is a **WD5Y overlay maintenance release** built on the stable
**2026.12.24-wd5y** baseline. It keeps every WD5Y overlay feature and the
**old WD5Y PA Gain page** exactly as installed in 2026.12.24-wd5y, adding only
the 2026-12-26 PureSignal Auto-tune reliability fix, adjusted-item highlight,
Save tuning action and test-steps button. It does
not adopt the 2026.12.25 upstream/phone-branch integration work, so PA Gain
settings, profiles and the operator's PureSignal tuning values stay intact.
The published `wd5y-2026.12.25`, `wd5y-2026.12.24`, `wd5y-2026.12.21` and
earlier tags, branches, releases and artifacts remain untouched. The
2026.12.26 work is on branch `wd5y/2026.12.26`.

## Upstream features retained

All official WDSP 2.2.0 behavior and WD5Y overlay features carried by
2026.12.24-wd5y remain in place:

- PureSignal 3.0 with the stock NURBS fit as the default calibration engine
- PureSignal 3.0 fine-tuning controls (STBL, EMA alpha, Pin/Pin alpha,
  TINT-to-NURBS fit resolution, Outlier, EQ density, DCB, reset to WDSP
  2.2.0 defaults and per-radio feedback-target offset; Anvelina Pro 3
  defaults to 10 dB)
- manual/auto **Auto-tune IMD3 (two-tone bench)** with Manual as the safe
  persisted default
- all four bundled NNR models (Voice Standard/Premium, CW Standard/Premium)
- adaptive/automatic broadband and floor nulling, including paired-desktop
  diversity control
- Broadcast FM at 384 kHz and the half-band resampler
- CFC / ALC, true-peak ALC and the existing TX safety state machine
- the fifth **Signal / Max Bin** S-meter RX selection
- the original WD5Y PA Gain page with editable Max W / Use Max, wattage
  targets, Auto-Calibrate Sequence and PA Band Linearization
- reviewed upstream branch updates and all WD5Y overlay extensions

## WD5Y overlay fix - PureSignal Auto-tune IMD3 reliability (2026-12-26)

The 2026.12.24 Auto-tune sweep could leave PureSignal uncorrected after a
run: repeated `setPuresignalRun(false/true)` resets ended at engine
`state=0 corrApplied=0` with `calCount` stopped, producing about -27 dBc
until PS-A was toggled or restarted and Single Cal was run manually. This
release fixes the post-sweep calibration state machine:

- **Fresh-calibration discipline:** a candidate no longer completes on a
  stale `info[14]` corrections-applied value left over from the previous
  candidate; collection begins only when the successful-calibration count
  advances for that candidate.
- **Winner recalibration:** the winner is not reported complete until its
  own fresh successful calibration lands with corrections applied. The
  status says `Recalibrating winner, keep MOX keyed...` during this step.
- **Safe recovery:** timeout, cancel, gate loss or a failed winner
  recalibration restores the baseline tuning and returns to the operator's
  Auto-Cal mode (PS-A on) or arms a fresh baseline Single Cal (PS-A off)
  instead of stranding the engine at `state=0 corrApplied=0`.
- **Bounded timeouts:** candidate calibration, collection, winner
  recalibration and total candidate limits remain enforced.
- **Test steps button:** the PureSignal Bench Calibration tab next to
  **Auto-tune IMD3** adds **Manual / Auto test steps...**, opening the
  low-power dummy-load setup, operator sequence, pass criteria and recovery
  notes in a dialog.
- **Adjusted-item notes:** after completion the status lists the item(s)
  changed by Auto-tune and the matching tuning control(s) are highlighted in
  yellow in the PureSignal window. Restoring WDSP 2.2.0 defaults or a new
  sweep clears the highlight.
- **Saving settings:** the winning tuning values are saved automatically per
  radio, and the PureSignal window now has a **Save tuning** button that
  writes and flushes the current per-radio tuning settings immediately.

Attribution and provenance are unchanged from 2026.12.24-wd5y: **WDSP 2.2.0
PureSignal 3.0** is by **Warren Pratt, NR0V**, and WDSP contributors
(GPLv2-or-later); controls and model defaults follow **Thetis** by **Richard
Samphire, MW0LGE**, Thetis contributors and **Yurij (EU2AV)**'s Anvelina
Pro 3 work; **NereusSDR** is by **J.J. Boyd, KG4VCF**, and contributors.
This remains a WD5Y overlay integration, not a replacement of WDSP or a
claim over upstream work.

## Verification

- `tests/tst_puresignal_coordinator.cpp` adds regression coverage for stale
  corrections-applied state, fresh candidate progression, winner
  recalibration timeout/cancel recovery, baseline restoration and resuming
  Auto-Cal.
- `tests/tst_psform.cpp` verifies the yellow highlight on adjusted tuning
  controls, the Save tuning action, and clearing the highlight when defaults
  are restored.
- Both tests and the related PureSignal/PS3 lifecycle/persistence/wiring
  suites pass on this tree.
- The low-power dummy-load manual-vs-auto verification routine remains in
  `PureSignal-WD5Y-auto-manual-test-routine.md` (backups folder); record the
  manual baseline first, then one Auto sweep, and confirm the CO badge stays
  yellow/green, Successful calibrations advances, and no `state=0
  corrApplied=0` persists.

## Version and packaging

- Project version `2026.12.26`; display/title `2026.12.26-wd5y`; MSI product
  version `1.12.26.1`; installer docs stage `RELEASE-2026.12.26-wd5y.md`.
- Release artifacts: `NereusSDR-2026.12.26-wd5y-Windows-x64.msi` and
  `NereusSDR-2026.12.26-wd5y-portable.zip`.
- Overlay patch series, documentation and verification checks move to
  `2026.12.26-wd5y` while preserving the 2026.12.24 release note and all
  earlier published releases.
