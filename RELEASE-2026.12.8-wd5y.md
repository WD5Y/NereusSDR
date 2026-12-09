# NereusSDR 2026.12.8-wd5y

Released 2026-12-08. Built from `wd5y/2026.12.8` (source `08b2a4aa1`), with
upstream `boydsoftprez/NereusSDR` main merged at `0ce18110d`.

Every 2026.12.7-wd5y feature is carried over unchanged; see
`RELEASE-2026.12.7-wd5y.md` and `RELEASE-2026.12.6-wd5y.md` for the pallets,
Minimum Set/Reset, AmpView, PureSignal, Output Spectrum, locks, VFO lock,
legacy-drag stability, group widths, and the 12.7 upstream merge. This release
adds the upstream work merged on 2026-12-08.

## Upstream merge

- **QRZ lookup remembers its folded state (upstream #837).** An open QRZ lookup
  in the saved layout reopens folded when that is how it was left; unfolding
  and refolding are saved with the workspace. The fold is carried through
  Place Free, floating windows, strips and profile switches. A strip clears the
  flag, so a card cannot remain folded the next time it is placed.
- **IMD inspector test.** The selection cases seed at the settled width, so the
  test no longer depends on an earlier layout pass.

## WD5Y behaviour kept in the merge

- Main-panel pallets and child scaling, Minimum Set/Reset, AmpView persistence,
  compact PureSignal, the Output Spectrum toggle and compact panel, locked edge
  dividers, session VFO lock with memory release.
- Legacy item dragging stays stable: a dropped text label or meter block stays
  where it is dropped, Main Panel 2 does not blank, and strip-docked panels
  keep the strip's geometry.
- Group child widths persist: a handle drag between group children is captured
  when the workspace is written and restored once on the next start, scaled to
  the pallet and validated against zero/partial splits.

## Builds

- **Release:** `build\Release\NereusSDR.exe` (packaged into the MSI).
- **Debug:** not provided. MSVC's automatic DLL-export scan exceeds the
  65,535-member link limit in Debug (LNK1189); turning auto-export off leaves
  unannotated symbols unresolved. The solution keeps the Debug configuration,
  but the supported build is Release.
- **Visual Studio solution:** `build\NereusSDR-2026.12.8-wd5y.sln` (classic) and
  `build\NereusSDR-2026.12.8-wd5y.slnx` (VS 18). The MSI project is in the
  solution but not part of the default Build; build `NereusSDR-MSI` explicitly.
- Source tree: `C:\NereusSDR-wd5y-2026.12.8`.
- Desktop shortcuts:
  - `NereusSDR 2026.12.8-wd5y` -> `C:\Program Files\NereusSDR\NereusSDR.exe`
  - `NereusSDR 2026.12.8-wd5y bin` -> the tree's `bin` folder

## Package

- `NereusSDR-2026.12.8-wd5y-Windows-x64.msi`
- Size: 227,725,312 bytes
- SHA-256: `5D8274957BEE3E58D29032DF74BAD4E3630DD44F641C3C994EF28C7E237CF0F7`
- MSI product version: 1.12.8.0. `NereusSDR --version` reports
  `NereusSDR 2026.12.8-wd5y`; the title bar reads
  `NereusSDR 2026.12.8-wd5y (12.08.26) | wd5y/2026.12.8@08b2a4aa1`.

Installed hashes:

- `NereusSDR.exe`: `9759546C3E2EE3E20F4E296A2AC9166C5F0D58D44750F7FAC57D63289769787E`
- `NereusSDRLib.dll`: `F4997A20421B51007AFA027BFEBD8E01B80C31D6AF929B2E437A91E5F7910706`
- `NereusCore.dll`: `9FDCBD28C65BA607A9909CA4CADD3B67AA2B8D9F98DA45E4D92D4DA661CBE7AF`

## Notes

- Only upstream `main` was merged. The branches still ahead of main
  (`claude/tci-tx-refused-popup`, `claude/ios-roundtable-tune-bar`,
  `claude/ios-time-strip-smooth`, `claude/qt64-font-tags`,
  `claude/project-thread-2jygj3`) are iOS/CI/version work and were left
  unmerged.
- The 2026.12.7 DSP test suite is unchanged.

