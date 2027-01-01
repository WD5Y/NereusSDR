# NereusSDR 2027.01.01-wd5y-r2 - calibrated noise floor at S0 and S-meter alignment

Continues **2027.01.01-wd5y-r1**. Display `2027.01.01-wd5y-r2`; MSI product
version `2.1.1.2`. All earlier tags, releases, settings and artifacts remain
preserved. Receive-only; settings schema remains v11.

## What this adds

An opt-in **Zero floor at S0 (calibrated signals)** mode inside RX Noise
Floor. It is off by default and is saved per receiver under the additive key
`RxNoiseFloorZeroAtS0` (absent = Off). Controls and tooltips are in
Setup > DSP > AGC/ALC > **RX Noise Floor (receive only)** and in the NFL
right-click popup, with Reset restoring Off.

- **Noise floor line at S0.** The panadapter trace and waterfall floor are
  mapped to S0 (**-127 dBm**) and the Noise Floor line/text is drawn there, so
  the visual noise-floor line and the S-meter S0 position agree.
- **Line stays in view.** While the mode is active the receive display bottom
  is held at **S0 minus 3 dB (-130 dBm)**; the top of the display is kept and
  the previous range is restored when the mode is released. Noise-floor grid
  follow is suspended while this mode owns the bottom.
- **All S-meter sources align.** Signal Peak/S-Meter, Sig Avg, Max Bin and
  Signal / Max Bin each zero against their own tracked quiet floor to S0, so
  switching S-meter source does not move the quiet-band reading away from S0.
- **Signals stay calibrated.** Above the selected signal threshold the normal
  calibrated dBm/S-unit reading returns (S9 = **-73 dBm**, 6 dB per S-unit);
  signals above the knee are untouched. Only the floor region is remapped.
- **Audio gate unchanged.** Depth continues to set the receive audio expander;
  zero-floor-at-S0 changes display/S-meter shaping only. It also works with
  Depth 0 for a display/S-meter-only calibration, leaving the audio gate off.
- **Raw measurements preserved.** The raw noise-floor followers, persisted
  baselines, Auto AGC, Clarity and waterfall AGC keep their true references.

## Verification

- New unit coverage checks the S0 floor mapping, the calibrated signal return,
  raw sentinel handling, per-receiver setting persistence/copy, the forced
  bottom range and its restoration, trace-pixel S0 mapping, and zeroed
  Max Bin / Signal / Max Bin readings with a true -73 dBm S9 carrier.
- Existing RX Noise Floor, PureSignal, panel/spectrum and overlay guard suites
  are re-run; `overlay/verify.ps1` and the re-exported 15-patch series are
  updated for this revision.

## Artifacts

- MSI `bin\Installers\NereusSDR-2027.01.01-wd5y-r2-Windows-x64.msi`,
  `.wixpdb`, portable zip `NereusSDR-2027.01.01-wd5y-r2-portable.zip`.
- Live settings are backed up before install and preserved; install
  verification is reported with the release hand-off.
