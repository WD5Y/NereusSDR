# NereusSDR 2027.01.01-wd5y-r3 - NFL RX ATT tracking and S-meter floor alignment

Continues **2027.01.01-wd5y-r2**. Display `2027.01.01-wd5y-r3`; MSI product
version `2.1.1.3`. All earlier tags, releases, settings and artifacts remain
preserved. Receive-only; settings schema remains v11.

## What this changes

- **NFL now follows RX step ATT.** While RX Noise Floor is engaged, the
  step-attenuator term is left out of the panadapter and S-meter calibration,
  so decreasing RX ATT raises the noise floor and all S-meter modes, and
  increasing ATT lowers them. Turning NFL off restores normal step-ATT
  compensation.
- **Every S-meter source aligns with the displayed panadapter floor.** Signal,
  Sig Avg, Signal Peak, Max Bin and Signal / Max Bin each map their quiet
  floor to the same displayed panadapter noise floor while NFL is on. Strong
  signals above the threshold still return their true calibrated dBm (S9 =
  -73 dBm, 6 dB per S-unit).
- **No forced S0 floor and no forced display range.** The r2 Zero-floor-at-S0
  checkbox/mode and its S0-minus-3 dB range override are removed. The
  panadapter bottom stays where the operator set it, and the standard S0
  reference remains **-127 dBm** on the panadapter scale (VHF S9 shift rule
  unchanged). The Noise Floor overlay label now shows the displayed
  calibrated dBm matching its line position.
- **Noise-floor overlay stays consistent.** The line and text move with the
  trace and ATT; raw followers, Auto AGC and Clarity still use the unshaped
  reference.

## Verification

- New coverage checks the floor-alignment shaper, panadapter/S-meter floor
  equality, ATT movement in both directions and step-ATT removal/restoration,
  plus calibrated signals above threshold.
- Existing RX Noise Floor, Signal/Max Bin, display range, grid follow and
  overlay guard suites are re-run; `overlay/verify.ps1` and the re-exported
  15-patch series are updated for this revision.

## Artifacts

- MSI `bin\Installers\NereusSDR-2027.01.01-wd5y-r3-Windows-x64.msi`,
  `.wixpdb`, portable zip `NereusSDR-2027.01.01-wd5y-r3-portable.zip`.
- Live settings are backed up before install and preserved; install
  verification is reported with the release hand-off.
