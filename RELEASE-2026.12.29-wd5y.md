# NereusSDR 2026.12.29-wd5y - Thetis v2.10.4 dev22 hybrid review and 2026-12-29 upstream update

This is a **WD5Y overlay hybrid release** continuing the WD5Y 2026.12.26-wd5y
base and the verified 2026.12.27-wd5y line. It preserves every WD5Y overlay
feature, including the old WD5Y PA Gain page, PureSignal fine-tuning,
manual/auto Auto-tune IMD3, the adjusted-item yellow highlight, Save tuning,
the Manual / Auto test steps button, containers, HF-Auto, WaveNode, Anvelina
additions, existing radio/PA profiles and settings. All earlier tags,
branches, releases and artifacts (`wd5y-2026.12.27`, `wd5y-2026.12.27-r2`,
`wd5y-2026.12.27-r3`, `wd5y-2026.12.26` and earlier) remain untouched. This
work is on branch `wd5y/2026.12.29`; display version is
`2026.12.29-wd5y` and MSI product version `1.12.29.1`.

## Thetis GitHub `dev` review (2.10.4 dev21 -> dev22)

Started from `https://github.com/ramdor/Thetis/tree/dev` at `ece3269`
(`2.10.4-dev22`, 2026-12-29), comparing dev21 (`d67ed19`) and dev22 against
the previously reviewed dev20 (`ba2bf1b`) and the WD5Y overlay tree. The
Thetis codebase is a WinForms/Direct2D host with a different display, VAC and
meter architecture; compatible portable pieces were merged and the rest
documented below.

Merged from Thetis dev21/dev22:

- **OrionMKII `Gnd BPF2 on Tx` visibility** (dev21,
  `clsHardwareSpecific.cs:781-788`, `setup.cs:6408`): `ORIONMKII` is in
  `SupportsBPF2`, so the Alex-2 tab and its Gnd BPF2 on Tx checkbox are shown
  on OrionMKII as on ANAN-7000D/8000D/G2/G2-1K/Anvelina/RP. Existing hidden-box
  behavior for other models is unchanged. Attribution: **Richard Samphire
  (MW0LGE)** and **Thetis contributors**.
- **Spectrum/waterfall grip reset** (dev22, Thetis `DisplayNavigation.cs`
  grip reset): right-click or double-click the spectrum/waterfall divider to
  reset to an even 50/50 split. Left-drag keeps the existing 10-90% clamp and
  per-pan persistence; the reset is a local display gesture only. Attribution:
  **Richard Samphire (MW0LGE)** and **Thetis contributors**.

Already present or Nereus-native, so no port was needed:

- Live EQ audio spectrum behind RX/TX/CFC curves and independent saved Show
  audio preferences (Nereus RxEq/TxEq/CFC).
- Container groups, nesting, extents and lock (Nereus native group host;
  differs from Thetis Container Group internals).
- Per-pan spectrum/waterfall split persistence; waterfall history retained
  across level rescale; double-precision FFT display.
- Regional display band plans, TX limits, band stack separation and 60m
  handling already data-driven and separate from transmit guard limits.
- Wideband ADC follow/receiver routing in Nereus's integrated panadapter
  wings (not Thetis's standalone Direct2D window).
- Thetis dev20 profile wiring inheritance and `Mic_Source` Vax round-trip
  from r3.

Deferred as large or architecture-specific (not portable as small merges):
full WFM receive-only mode and filters/memories/hotkeys, custom regional
band-plan editor/import/export and DataSet migration, Signal Monitor & Logger
(RA), AmpView Classic/Shaders/High Res, VAC optimiser search/delay trials,
standalone wideband window/DPX/ADC stack/difference, audio meter containers
with TX MON/input overlay, marker-navigation engine, and the full TX factor
overlay (Nereus keeps one processed TX trace; `Show audio` is already
persisted per editor).

## GitHub upstream review update (2026-12-29)

Fetched all branches of `https://github.com/boydsoftprez/NereusSDR.git`.
`claude/rel-20261203-logbook` was at `1ed598ad9` (2026-12-28) and `main`
moved to `09e820818` (PR #945, iOS fixes / Driving Mode joining the release
line). Compatible desktop/core fixes were merged individually with upstream
attribution, excluding logbook, receive-plugin/VST3, PA-calibration and
phone/iOS feature sets.

Merged from upstream Nereus branches:

- **CAT RIT/XIT limit readback** (`c49ea801c`): commands beyond the slice's
  ±10 kHz limit stop at the limit and answer without `?;`. Also fixed a
  pre-existing `HeldEditPause` use-after-free when a CAT mode callback deletes
  the RadioModel (QPointer guard).
- **Remote typed-CW identity** (`d514fdee4`, core desktop part): decode the
  Core's hexadecimal `remoteCwDeviceId` to the window's wire id, keep the next
  CW request's answer due after a finished/late report, and retire Stop's
  activity. Phone Swift/iOS parts omitted.
- **Input PTT serial switch power** (`12f2b3f95`, reported by Joe Torrey/WD5Y):
  assert RTS+DTR while a port is the CAT Input PTT source, wait 250 ms before
  accepting release, log line refusals and keep CAT running, and keep the
  existing unbound-slice transmit-slice fallback.
- **TX audio meters after reconnect** (`e8eabd87c`): `RadioModel::txChannelChanged`
  follows every connect/disconnect to `MeterPoller`; `~MainWindow` releases it.
- **P1 speaker demand** (`17b5d08db`): preserve pending EP2 speaker demand
  across capped sender passes and genuine drift trims.
- **First-run vs upgrade speaker level** (`1ac06d5d1`): only a first run starts
  speaker volume at 50%; an upgrade with no saved volume keeps full level.
  Adapted so WD5Y's shipped `defaults/NereusSDR.settings` seed still counts as
  a first run.
- **Hide FreeDV Reporter spots on a panadapter** (`0d8253cb6`): Spot Hub's
  FreeDV tab gains the window-local `Show FreeDV Reporter spots on the
  panadapter` option (on by default, `OperatorLocal`), implemented in
  MainWindow/SpectrumWidget.
- **Audio Chain no-reading dash** (`7927f0e7c`, dialog part): WDSP's
  `-400 dBFS` sentinel shows `--` rather than a fake level. The absent
  TxStageLights piece was not added.
- **WD5Y settings exemption documentation**: the nine pre-existing WD5Y
  `OperatorLocal` keys read by core/models (Anvelina tune/tx bypass/protect,
  TX Audio Check, power hold) are now listed in the settings-scope test's
  exemption table so the check is green.

Deferred from the newer upstream branches (not merged wholesale): the logbook
/ Wavelog / QRZ / contest feature set and logbook panels, receive plugins
(FX/VST3), iOS Driving Mode and all phone-only branches
(`claude/rel-20261203-ios-fixes`, `lte-stall-fix`, `driving-mode`,
`ios-sheet-ptt`, `phone-*`), the antenna close/routing chain
(`aef1bf983`, `9f9075dee`, `7091ba954`), remote-display pan follow-ups
(`6833c2e74`, `f2a83073b`, `63ca2664a`, `36e8d88c1`), pan-band-while-keyed
(`e96a7101f`), P1 start retries (`5a7819c55`), TX Audio Check processed-audio
playback (`1d5fc0537`), AM Mod Monitor performance rework, APF/ANF shape
expansions, per-band PA calibration / pulsed TUNE / AMP button (WD5Y keeps
its own P-TU/PA Gain), and duplicate container/WaveNode/HF-Auto/text/NNR
work. No settings schema bump: schema remains v11; only additive
operator/window keys `audio/Master/StartVolume` and
`FreeDvSpotsOnPanadapter` are introduced.

## Verification

Built and passed on this tree:

- Focused target sweep **12/12 passed**:
  `tst_bpf2_gnd_on_tx`, `tst_display_applet`, `tst_cat_rx_commands`,
  `tst_cat_serial_ptt`, `tst_remote_cw`, `tst_remote_transmit_client`,
  `tst_tx_meters_reconnect`, `tst_radio_codec_speaker_out`,
  `tst_master_output_widget`, `tst_spothub_display_knobs`,
  `tst_remote_spots`, `tst_settings_scope`.
  Includes new tests for OrionMKII BPF2 visibility, spectrum/waterfall
  divider reset, RIT/XIT clamping, serial PTT switch lines, remote CW
  identity, TX meter reconnect, P1 speaker demand, master output start
  volume, Spot Hub FreeDV panadapter toggle, and settings scope exemptions.
- Existing r3 focused targets (`tst_mic_profile_manager` 29 tests,
  `tst_tx_profile_file`, panadapter/cores/spot/audio tests) remain in the
  verification set for the package build.
- Schema stays at v11; no live settings are migrated or overwritten by this
  update.

## Attribution

- **Thetis v2.10.4 dev21/dev22 host behavior**: **Richard Samphire (MW0LGE)**
  and **Thetis contributors**, GPL-3.0-or-later with the Thetis dual-licensing
  statement preserved in source headers.
- **NereusSDR upstream desktop/core fixes**: **J.J. Boyd (KG4VCF)** and
  **Nereus contributors**, with **Joe Torrey (WD5Y)** credited for the serial
  Input PTT switch report, as recorded in upstream commits and inline source
  history.
- **WD5Y overlay preservation and hybrid release integration**: **WD5Y** with
  AI-assisted integration; all prior Thetis/WDSP/Nereus credits remain in
  `RELEASE-2026.12.27-wd5y.md`, `RELEASE-2026.12.27-wd5y-r2.md`,
  `RELEASE-2026.12.27-wd5y-r3.md`, `CHANGELOG.md` and `overlay/`.

## Version and packaging

- Project version `2026.12.29`; display/title `2026.12.29-wd5y`; MSI product
  version `1.12.29.1`; installer docs stage
  `RELEASE-2026.12.29-wd5y.md` alongside all earlier notes.
- Release artifacts: `NereusSDR-2026.12.29-wd5y-Windows-x64.msi`,
  `.wixpdb` and `NereusSDR-2026.12.29-wd5y-portable.zip`; earlier
  2026.12.27/r2/r3 artifacts are preserved.
- Overlay patch series, documentation and verification checks move to
  `2026.12.29-wd5y`, preserving all earlier published releases.
