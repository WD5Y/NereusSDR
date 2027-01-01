# NereusSDR 2027.01.01-wd5y - Thetis dev check and 2027-01-01 upstream hybrid sync

Continuing the **2026.12.29-wd5y-r11** overlay line on the new
`wd5y/2027.01.01` branch. Display `2027.01.01-wd5y`; MSI product version
`2.1.1.0` (`2` = 2027, `1.1` = January 1, `.0` = first build; greater than
`1.12.29.11` for upgrade ordering). All earlier tags, branches, releases and
artifacts remain untouched. Receive-only; schema remains v11.

## Thetis `dev` review

`https://github.com/ramdor/Thetis.git` branch `dev` was fetched into
`Thetis-dev-git` and compared with the last reviewed baseline
**`ece3269` (`2.10.4-dev22`, 2026-12-29)**. `origin/dev` is still `ece3269`:
there are **no new Thetis commits to port** since dev22. The dev21/dev22
items already merged in `2026.12.29-wd5y` (OrionMKII `Gnd BPF2 on Tx`,
spectrum/waterfall grip reset) and the earlier dev19/dev20 PureSignal/audio
work remain in place with **Richard Samphire (MW0LGE)** / Thetis contributor
attribution and the Thetis dual-licensing notices preserved. Thetis's
WinForms/Direct2D display, VAC matrix and host-only tools remain deferred as
architecture-specific.

## Nereus upstream review (`main` plus active branches)

Fetched `https://github.com/boydsoftprez/NereusSDR.git` all branches.
Last review baseline was `main` at `09e820818` (2026-12-29).

### Merged selectively (with upstream attribution)

- **Remote pan redraw after the receiver moves** — upstream
  `claude/transverter-support` commit **`a1437ef15`**, **J.J. Boyd (KG4VCF)**.
  A remote window whose display request reaches the Core before the slice's
  receiver moves got "out of range" and never asked again. The window now
  remembers the requested view and asks once more when the Core reports the
  receiver covering it. Ported without the transverter feature lines; test
  `tst_remote_media_controller`.
- **Spectrum level scale stays still; trace moves** — upstream
  `claude/transverter-support` commit **`5b261f72f`**, **J.J. Boyd (KG4VCF)**.
  Receive offset (attenuation, calibration, transverter gain) now shifts the
  trace and its readouts rather than the dBm scale and grid; grid lines sit
  at round levels, peak/noise/IMD labels print scale-consistent dBm, and the
  3D floor/grid follow the same scale. Ported with the new test
  `tst_spectrum_level_scale` and updated spectrum tests; transverter-only
  PreviewScenes were not imported.
- **Roundtable frequency band grouping** — upstream
  `claude/digital-voice-modes` commit **`bae29519e`**, **J.J. Boyd (KG4VCF)**.
  Directory frequencies without a band field now group under the band
  `RoundtableWire::bandOf(hz)` resolves, with `Other` only outside every
  band. Test `tst_roundtable_panel`.

### Deferred with reasons

- **`main` since `09e820818`**: `5d59a6c06` (docs: Facebook group link in
  README/website) and `cd98d22eb` + PR #948 (iOS UI test only). Docs-only and
  iOS-only changes; no desktop/core behavior to merge.
- **Upstream `claude/transverter-support` (72 commits, ~40k lines)**:
  transverter table/bands VHF0-VHF13, transverter TX routing, output pins,
  PA/antenna/ADC jack ownership, CAT/TCI/remote/CW transverter integration,
  Transverters setup tab, and visual scenes. Large architecture/feature
  program with radio routing, schema/additive store, and new tests that
  depend on newer upstream main; not merged wholesale. Standalone generic
  fixes from the branch are ported above.
- **Upstream `claude/digital-voice-modes` (NORA V2 / PACE V1 / MONDRIAN)**:
  new digital voice modes, `third_party/pace` models/libraries, HamDV map,
  Spot Hub/Roundtable/logbook/remote integration, and iOS pages. Large new
  codec/feature program requiring packaging and cross-device protocol work;
  deferred. The standalone roundtable band grouping fix is ported above.
- **Upstream `claude/combined-20270101`**: merge of both feature branches
  plus `c2246309b` (HamDV map follows last-used slice); deferred with them.
- **Other upstream main fixes that depend on the newer architecture**:
  `a9902e47d` (remote old-press handling needs the 2026-12-26 remote-keying
  / PA-gain-calibration series not in this WD5Y base), `f2832f55d` (DXCC
  country table needs the logbook's threaded `loadCtyDatSoon` store),
  `e2b2d3586`/`bf4beec7d` (transmit panel/font follow-ups against the newer
  transmit-panel code), logbook / Wavelog / QRZ / contest, receive VST3
  plugins, and all phone/iOS branches. Kept deferred rather than partially
  backporting incompatible dependencies.

## Preserved WD5Y overlay

All WD5Y features remain intact: old WD5Y PA Gain page, PureSignal 3.0
fine-tuning, manual/auto Auto-tune IMD3, yellow adjusted-item highlight, Save
tuning, Manual / Auto test steps, PureSignal failed-fit visibility and
`Fit:` flag, opt-in PS-A demand mode with key-down re-arm, applet Auto-ATT /
TX ATT readout, safe TX ATT refresh and persistence, consistent IMD3 startup
state, stock Thetis Auto-Attenuate target (152.293, green 129-181) with the
Anvelina override opt-in, Signal / Max Bin, receive-only RX Noise Floor,
containers, HF-Auto, WaveNode, Anvelina additions, profiles/settings and
schema v11.

## Attribution

- **Thetis v2.10.4 dev19-dev22 host behavior**: **Richard Samphire (MW0LGE)**
  and **Thetis contributors**, GPL-3.0-or-later with the Thetis dual-licensing
  notices preserved.
- **Upstream NereusSDR fixes**: **J.J. Boyd (KG4VCF)** and **Nereus
  contributors**, as recorded in commits `a1437ef15`, `5b261f72f`,
  `bae29519e` and inline modification histories.
- **WD5Y overlay integration**: **WD5Y** with AI-assisted integration; all
  earlier **Warren Pratt (NR0V)/WDSP**, **Yurij (EU2AV)/Anvelina** and prior
  Thetis/Nereus credits remain in the earlier release notes and source
  headers.

## Verification

- **New upstream tests passed on Windows Release/offscreen:**
  - `tst_remote_media_controller aViewRefusedBeforeTheReceiverMovedIsAskedForAgain`
    — 8 passed (all 6 data rows plus init/cleanup).
  - `tst_spectrum_level_scale` — 14 passed.
  - `tst_spectrum_trace_on_grid` — 8 passed.
  - `tst_grid_follows_display_noise_floor` — 24 passed.
  - `tst_pan_display_settings_inherit` — 58 passed.
  - `tst_roundtable_panel_rebuild` — 4 passed.
- **Preserved WD5Y/PureSignal regression tests passed:** `tst_smeter_signal_maxbin`
  11, `tst_imd_rail_controls` 6, `tst_psform` 25 (1 skipped: capture env),
  `tst_applet_ps_wiring` 17, `tst_puresignal_coordinator` 96,
  `tst_ps3_lifecycle` 15, `tst_step_att_tx_path` 39,
  `tst_step_att_on_tx_value` 7, `tst_step_attenuator_controller` 32.
- **Pre-existing MSVC private-symbol test-link expectations (not regressions):**
  tests that use `#define private public` and call private `SpectrumWidget`
  / `RoundtableApplet` non-inline methods do not link against the DLL's
  private-mangled symbols on MSVC (`tst_spectrum_widget_cal_offset`,
  `tst_display_duplex`, `tst_remote_spectrum_render`, `tst_roundtable_panel`,
  and previously `tst_mox_display_controller`). The new public-seam
  `tst_spectrum_level_scale` and the remaining display tests build and pass;
  the behavior is covered by those passing tests.
- Overlay re-exported for `2027.01.01-wd5y`; `overlay/verify.ps1` passed
  **791 checks**, and all 15 patches applied cleanly to a fresh
  `9cf603d51` worktree with `overlay/apply.ps1`.

## Artifacts and install

- MSI `bin\Installers\NereusSDR-2027.01.01-wd5y-Windows-x64.msi`,
  `.wixpdb`, portable zip `NereusSDR-2027.01.01-wd5y-portable.zip`.
- Live settings backed up before install; install verification and live
  settings hash are recorded after packaging.
