# NereusSDR 2027.01.02-wd5y - Thetis dev check and 2027-01-02 upstream hybrid sync

Continues the `wd5y/2027.01.01` line (last revision `2027.01.01-wd5y-r10`)
on the new `wd5y/2027.01.02` branch. Display `2027.01.02-wd5y`; MSI product
version `2.1.2.0`. All earlier tags, branches, releases and artifacts remain
untouched. Receive-only; settings schema remains v11.

## Thetis `dev` review

`https://github.com/ramdor/Thetis.git` branch `dev` was fetched into
`Thetis-dev-git` and compared with the last reviewed baseline **`ece3269`
(`2.10.4-dev22`, 2026-12-29)**. `origin/dev` is still `ece3269`: there are
**no new Thetis commits to port**. The previously merged dev19-dev22 host
updates, PureSignal/audio work and **Richard Samphire (MW0LGE)** / Thetis
contributor attribution plus the Thetis dual-licensing notices remain in
place. Thetis WinForms/Direct2D display, VAC matrix and host-only tools remain
deferred as architecture-specific.

## Nereus upstream review (`main` plus active branches)

Fetched `https://github.com/boydsoftprez/NereusSDR.git` with all branches
(680 heads). Last reviewed upstream `main` baseline was `09e820818`
(2026-12-29); current `main` is `565334a9f` (2026-12-31). New commits on
`main` are docs-only (`5d59a6c06`, PR #955) and an iOS-only test
(`cd98d22eb`, PR #948), so no new main desktop/core change was available.

### Merged selectively (with upstream attribution)

- **Windows spectrum direct presentation and due-time waterfall rows** -
  upstream `codex/windows-waterfall-present` commit **`1c16883f9`**
  (carrying `b0179d617` and `4ff033a2d`) plus
  `claude/windows-waterfall-present` commit **`3749945b7`**, **J.J. Boyd
  (KG4VCF)**, AI-assisted via Anthropic Claude Code. On Windows the display
  tick draws and flushes the spectrum's own native window instead of
  refreshing the whole window; separate window refreshes are spaced around
  it. Local waterfall rows now glide from their tick's due time, hold 40 ms
  behind the trace, and a slow window's frame up to 100 ms counts all of its
  time toward catch-up. Adapted to this WD5Y tree's existing waterfall
  ticker/backlog layout; new `tst_spectrum_direct_present` and upstream
  `tst_waterfall_catchup` cases were added.
- **P2 primary receiver rate seed before first CmdRx** - upstream
  `claude/combined-20270101` / `claude/windows-waterfall-present` commit
  **`eede013ff`**, **J.J. Boyd (KG4VCF)**, AI-assisted via OpenAI Codex.
  `P2RadioConnection::setSampleRate` now holds a pre-connect rate until the
  primary DDC is enabled so the first `CmdRx` carries it (G2/G2E and the
  untouched 48 kHz default). Ported with upstream `firstReceiverPacket` test.
- **Composite Windows meter stacks across dock changes** - upstream
  `claude/combined-20270101` / `claude/windows-waterfall-present` commit
  **`1dda102f3`**, **J.J. Boyd (KG4VCF)**, AI-assisted via OpenAI Codex.
  Windows GPU meter runs are kept non-native so Qt composites the stack into
  its host when containers dock, float, scroll and resize. Ported with the
  upstream native-host test.

### Deferred with reasons

- **Thetis `dev`**: unchanged at `ece3269`; no new commits.
- **Upstream `main` docs-only / iOS-only commits** (`5d59a6c06`, `cd98d22eb`,
  PRs #955/#948): no desktop/core behavior to port.
- **`claude/spectrum-own-thread-testbuild`** (spectrum on its own drawing
  thread, commits through `188c55505`): explicitly a temporary test build,
  not merged upstream; large GUI-thread architecture refactor that would
  rework the WD5Y panadapter rendering path. Deferred intact.
- **`claude/digital-voice-modes` / `claude/combined-20270102` / RADE V2
  callsigns and digital voice detection**: large codec/mode program
  (NORA V2 / PACE V1 / MONDRIAN) with third-party PACE models, HamDV and
  remote/iOS integration; deferred as before. The Windows waterfall and P2
  fixes present in the combined branch were ported independently above.
- **`claude/transverter-support`** (including new `9f18e669f` MHz digit fix):
  depends on the transverter table/routing/setup feature not present in this
  WD5Y base; deferred with the rest of that program.
- **`claude/readme-voice-structure-af54a1`**: README/website/screenshots docs
  only; deferred as non-functional marketing/docs refresh.
- **Additional `claude/windows-waterfall-present` test-only commits**
  (`a4e3867bc`, `3b4794355`, `cbefca06a`, `7acd1df9e`): float/dock test
  instrumentation beyond the portable functional fix; not imported.

## Preserved WD5Y overlay

All WD5Y features remain intact: old WD5Y PA Gain page, PureSignal 3.0
fine-tuning, manual/auto Auto-tune IMD3 with one-shot arm-token hardening,
yellow adjusted-item highlight, Save tuning, Manual / Auto test steps,
PureSignal failed-fit visibility and `Fit:` flag, opt-in PS-A demand mode,
applet Auto-ATT / TX ATT readout, safe TX ATT refresh/persistence, keep-best
IMD3 correction across Single Cal's forced 31 dB state, consistent IMD3
startup state and late-bound IMD3 control sync, stock Thetis Auto-Attenuate
target with Anvelina override, Signal / Max Bin, receive-only RX Noise Floor,
Smooth trackbar, Denkovi exit-script reliability, containers, HF-Auto,
WaveNode, Anvelina additions, profiles/settings and schema v11.

## Attribution

- **Thetis v2.10.4 dev19-dev22 host behavior**: **Richard Samphire
  (MW0LGE)** and **Thetis contributors**, GPL-3.0-or-later with the Thetis
  dual-licensing notices preserved.
- **Upstream NereusSDR fixes**: **J.J. Boyd (KG4VCF)** and **Nereus
  contributors**, as recorded in commits `1c16883f9`, `3749945b7`,
  `eede013ff`, `1dda102f3` and inline modification histories.
- **WD5Y overlay integration**: **WD5Y** with AI-assisted integration; all
  earlier **Warren Pratt (NR0V)/WDSP**, **Yurij (EU2AV)/Anvelina** and prior
  Thetis/Nereus credits remain in the earlier release notes and source
  headers.

## Verification

- New upstream tests passed on Windows Release:
  - `tst_waterfall_catchup` - 19 passed.
  - `tst_spectrum_direct_present` - 6 passed, 2 skipped (offscreen/QRhi).
  - `tst_p2_ddc_mask_ownership` - 13 passed.
  - `tst_container_content_host_native` remains a pre-existing MSVC
    private-symbol test-link expectation (`AppletPanelWidget::staticMetaObject`)
    unrelated to this change; the ContainerContentHost code builds.
- Preserved WD5Y/PureSignal regressions: `tst_puresignal_coordinator`,
  `tst_psform`, `tst_ps3_settings_persistence`, `tst_ps3_lifecycle`,
  `tst_ps3_session`, `tst_step_att_tx_path`, `tst_script_runner`,
  `tst_display_pill_wiring`, `tst_applet_ps_wiring`, `tst_mirror_schema`,
  `tst_link_surface_manifest`, `tst_link_conformance_session`.
- Overlay re-exported for `2027.01.02-wd5y`; `overlay/verify.ps1` and clean
  apply/content check run for the release.

## Artifacts and install

- MSI `bin\Installers\NereusSDR-2027.01.02-wd5y-Windows-x64.msi`,
  `.wixpdb`, portable zip `NereusSDR-2027.01.02-wd5y-portable.zip`.
- Live settings backed up before install; install verification and live
  settings hash are recorded after packaging. No schema bump.
