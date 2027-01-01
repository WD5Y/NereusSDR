# NereusSDR 2027.01.01-wd5y-r1 - restore WD5Y panadapter and fix release title

Continues **2027.01.01-wd5y**. Display `2027.01.01-wd5y-r1`; MSI product
version `2.1.1.1`. All earlier tags, releases and artifacts remain
preserved. Receive-only; schema remains v11.

## Why this revision exists

Two issues were found after installing `2027.01.01-wd5y`:

- **Panadapter changed and looked choppy.** The initial sync ported upstream
  `5b261f72f` ("the level scale stands still and the trace moves"), which
  changes the WD5Y panadapter's dBm scale, grid and trace/overlay rendering
  behavior. That change is **reverted** here so the panadapter matches the
  previous WD5Y/Thetis behavior. The unrelated upstream ports from the sync
  remain: remote pan redraw after the receiver moves (`a1437ef15`) and
  Roundtable frequency band grouping (`bae29519e`).
- **Stale `2026.12.29-wd5y-r11` title.** The first package's CMake build cache
  was not regenerated after the display version changed, so the installed
  executable still embedded the r11 title while the DLLs contained the new
  code. This revision explicitly reconfigures CMake and verifies the display
  string in the built installer before release.

## Change

- Reverted the `SpectrumWidget` level-scale port (`5b261f72f`) and its
  `tst_spectrum_level_scale` test.
- Kept the 2027-01-01 sync fixes: remote pan refused-before-receiver-move
  redraw and Roundtable frequency band grouping; Thetis `dev` remains
  unchanged at `ece3269` (2.10.4 dev22).
- Display `2027.01.01-wd5y-r1`; MSI product version `2.1.1.1`; project
  version `2027.01.01`; schema remains v11.
- Attribution preserved for **J.J. Boyd (KG4VCF)** / Nereus contributors,
  **Richard Samphire (MW0LGE)** / Thetis contributors, **Warren Pratt
  (NR0V)** / WDSP and **Yurij (EU2AV)** / Anvelina, with all earlier credits
  intact.

## Verification

- The built `NereusSDR.exe` and installed shortcuts/title carry
  `2027.01.01-wd5y-r1`; the stale r11 display string is absent from the
  packaged binaries.
- Preserved WD5Y/PureSignal tests and unaffected upstream-port tests are
  re-run; `tst_spectrum_level_scale` is intentionally absent with the
  reverted change. `overlay/verify.ps1` and the re-exported 15-patch series
  are updated for this revision.

## Artifacts

- MSI `bin\Installers\NereusSDR-2027.01.01-wd5y-r1-Windows-x64.msi`,
  `.wixpdb`, portable zip `NereusSDR-2027.01.01-wd5y-r1-portable.zip`.
- Live settings are backed up before install and preserved; install
  verification is reported with the release hand-off.
