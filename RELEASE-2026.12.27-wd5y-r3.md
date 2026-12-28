# NereusSDR 2026.12.27-wd5y-r3 - Thetis 2.10.4 dev20 profile review and 2026-12-28 upstream review update

This is a **WD5Y overlay maintenance release** built on the immutable
**2026.12.26-wd5y** base, continuing the `2026.12.27-wd5y` line. It preserves
every WD5Y overlay feature, including the old WD5Y PA Gain page, PureSignal
fine-tuning, manual/auto Auto-tune IMD3, the adjusted-item yellow highlight,
Save tuning, the Manual / Auto test steps button, containers, HF-Auto,
WaveNode, Anvelina additions, existing radio/PA profiles and settings. The
published `wd5y-2026.12.27` and `wd5y-2026.12.27-r2` tags, branches,
releases and artifacts remain untouched. This work is on branch
`wd5y/2026.12.27`; the updated display version is `2026.12.27-wd5y-r3` and
MSI product version `1.12.27.3`.

## Thetis v2.10.4 dev20 review

The updated Thetis source was **MW0LGE-dev20** (`v2.10.4`, Thetis-dev in
Richard Samphire's tree), compared against NereusSDR. The compatible,
portable profile fixes were merged:

- **Legacy profiles inherit current radio wiring.** A profile saved before
  TX profiles kept radio wiring has no wiring keys. Selecting it now leaves
  the live `Mic_XLR`, `Line_Input_On`, `Mic_TipRing`, `Mic_Bias`,
  `Mic_PTT_Disabled`, `Mic_UserDigOut` and `Mic_Source` values untouched
  instead of resetting them to factory defaults. Wiring keys that the
  profile does carry still apply, and importing a profile file still leaves
  this radio's wiring alone. Adapted from Thetis MW0LGE-dev20
  `database.cs:4301-4345` (`EnsureTXAudioOptions` -> `ensureMicOptions`).
- **VAX mic source round-trips in a profile.** `Mic_Source` now saves and
  restores `Vax` as well as `Radio` and `Pc`; on a system without a VAX
  transmit device the model's existing guard still falls back to `Pc`.
- Attribution: **Richard Samphire (MW0LGE)** and **Thetis contributors** for
  the dev20 host behavior; **WD5Y overlay** integration and tests.

Other dev20 items were reviewed and not merged or kept deferred:

- Already present in NereusSDR: cmASIO Left/Right level fix (Both still
  sums), keyboard tuning snap, Tune/TwoTone/ZeroBeat hotkeys, TX-profile
  wiring in local profiles, TCI/CAT `0.0.0.0` listener support.
- Not applicable to NereusSDR's architecture: VAC1/VAC2 TX container
  sliders (separate VAX TX applet, no analogous bug), NR3 MultiRX SubRX
  default (no MultiRX), RTS/DTR dedicated TX-output COM port, per-program
  startup/exit delays, TCI web client/auth UI, wideband Classic/Shaders/DPX
  and ADC stack, VAC16, Quick Split per-mode offsets (no Split), Snap A/B
  (no VFO A/B), ANAN needle-symbol settings row, AGC per mode within band
  (large persistence feature; WD5Y's slice Auto AGC/floor cal stays).
- Optional and deferred: display-only natural TX-profile sorting (would
  need a separate CAT order), CAT `ZZXB` read query/automatic reports and
  `ZZIU`/`ZZIT` IF-shift state (Nereus has no persistent IF-shift state).

## GitHub upstream review update (2026-12-28)

`https://github.com/boydsoftprez/NereusSDR.git` was fetched again. `main`
is unchanged at `c369046cb` (2026-12-23), already reviewed for r2. New
commits appeared on the joined logbook/desktop branch
`claude/rel-20261203-logbook` (and phone-only `claude/rel-20261203-phone-6ba5c9`);
compatible desktop/core fixes were ported individually, preserving WD5Y
overlay and attribution:

- **Thetis v2.10.4 dev20 profile fixes** above (merged in the same update).
- **Windows firewall rule for the background Core** (`dbce1184d` by J.J.
  Boyd/KG4VCF): `nereusd.exe` receives Protocol 2 radio packets itself, so
  the MSI now adds inbound UDP and TCP rules for the Core alongside the
  existing `NereusSDR.exe` rules, and the NSIS installer adds the Core UDP
  rule and removes it on uninstall.
- **Panadapter with no slice** (`fc4800d71`): the no-slice hint covers the
  whole spectrum, preventing a strip of the old trace/waterfall showing at
  the edges on Windows.
- **Closing while listening to WSJT-X** (`e633404bc`): `~MainWindow` cuts
  connections from owned children and model parts to the window before
  child teardown, so teardown signals cannot call into a partly destroyed
  window.
- **Selected Core readability** (`16ce0055c`): the selected row in
  Setup > Cores > Your Cores uses the workspace look's selection text color.
- **WSJT-X spot mode** (`31049a1a6`, `f10b581b1`): a WSJT-X decode spot
  carries its mode, the Spot List/DX colors/click tuning use it, and PSK
  Reporter uploads that mode instead of guessing `FT8` for every decode.
- **Audio buffers owned by their objects** (`fb2c91c5b`): microphone and
  VAX TX pull buffers belong to `AudioEngine`, the CWX high-resolution
  timer to `CwxSender`, and the RADE output scratch to `RadeRxWorker`,
  avoiding MinGW thread-exit heap damage from thread-local containers.
- **Per-profile logs and support bundles** (`e99dc4c78`): spot-source and
  FreeDV logs and support-bundle folders follow the running profile, so one
  profile's connection cannot empty another profile's log.
- **Recordings accessibility** (`86e19842d`): the rows' Play buttons have
  screen-reader names (Play / Stop / Open on the pan).
- **Build compatibility**: AndromedaPanel MSVC lambda captures (`0e54c75f6`),
  SettingsScope regex matching on Qt 6.4 (`25d0d825b`), StationCapabilities
  else-if chain split (`13d4b80a9`), and additional MSVC export
  annotations (`PanClarityRegistry`, `ThisCorePage`).

Deliberately deferred from this upstream update: the large logbook /
Wavelog / QRZ / contest feature set and logbook panels, receive plugins
(FX), iOS/phone-only changes (`claude/rel-20261203-phone-6ba5c9`,
`phone-short` diagnostic branch and the iOS Stop fixes), the antenna
routing/close chain (`aef1bf983`, `9f9075dee`, `7091ba954`), remote-display
follow-ups (`6833c2e74`, `f2a83073b`, `63ca2664a`, `36e8d88c1` plus link
fixtures), the large pan-band-while-keyed rework (`e96a7101f`), P1 start
retries (`5a7819c55`), and wording-only American-spelling edits
(`b69c650cd`). These need larger schema/session changes, branch-only
features, or conflict with the preserved WD5Y overlay and can be revisited
separately.

## Verification

Targeted tests built and passed on this tree (Windows offscreen/font
environment):

- `tests/tst_mic_profile_manager.cpp`: 29 passed, including the new legacy
  wiring-inheritance and `Mic_Source` Radio/Vax/Pc round-trip tests.
- `tests/tst_tx_profile_file.cpp`: passed; profile files still omit wiring
  keys and import still keeps the destination radio's wiring.
- `tests/tst_pan_actions_per_pan.cpp`, `tests/tst_cores_setup_page.cpp`,
  `tests/tst_mainwindow_meter_teardown.cpp`,
  `tests/tst_radio_model_spot_wiring.cpp`, `tests/tst_wsjtx_decoder.cpp`,
  `tests/tst_spot_log_profile.cpp`, `tests/tst_audio_engine_pull_tx_mic.cpp`
  and `tests/tst_vax_tx_mic_source.cpp`: passed (10/10 ctest targets in the
  focused sweep; 29 tests in `tst_mic_profile_manager`). The upstream test
  edit in `tests/tst_recordings_panel_window.cpp` is also carried; that
  target is not registered by the WD5Y overlay's test list.
- Broader related sweep: 28/29 ctest targets passed (the 29 include the
  focused set plus profile, settings-scope, spot, audio, CWX, RADE and VAX
  tests). The single failure is pre-existing WD5Y overlay test hygiene in
  `tst_settings_scope`: nine WD5Y keys (Anvelina tune bypass/TX protect,
  TX-audio guard, power-hold) are classified `OperatorLocal` outside its
  exemption list; no classification was changed by this update.
- Overlay verification: `overlay/verify.ps1` passed **570 checks**; the
  re-exported 15-patch series was checked against the upstream anchor.
- Installed Windows package verified: MSI `1.12.27.3` installed with
  `DisplayVersion` `1.12.27.3`, matching installed `NereusSDR.exe`,
  `NereusSDRLib.dll`, `nereusd.exe` and `NereusCore.dll` hashes, staged
  r3/r2/original docs, Start Menu shortcut
  `NereusSDR 2026.12.27-wd5y-r3`, and the new inbound UDP/TCP firewall rules
  for `nereusd.exe`. Live settings hash stayed unchanged from the pre-install
  backup (`C:\Users\joeto\Documents\NereusSDR-backups\2026-12-28-before-12.27-wd5y-r3-install`).
- Live radio/proof-of-transmission testing still requires the operator's
  low-power dummy-load PureSignal routine: keep PS-A on, avoid
  `ForceATTwhenPSAoff` single-cal behavior, and confirm feedback/corrections
  before RF.

## Attribution

- **Thetis v2.10.4 dev20 profile behavior**: **Richard Samphire (MW0LGE)** and
  **Thetis contributors**, GPL-3.0-or-later with the Thetis dual-licensing
  statement preserved in source headers.
- **NereusSDR upstream fixes and tests**: **J.J. Boyd (KG4VCF)** and
  **Nereus contributors**, as recorded in each upstream commit and inline
  source history.
- **WD5Y overlay** integration, release packaging and preservation:
  **WD5Y** with AI-assisted integration; all earlier Thetis/WDSP/Nereus
  credits remain as recorded in `RELEASE-2026.12.27-wd5y.md`,
  `RELEASE-2026.12.27-wd5y-r2.md`, `CHANGELOG.md` and `overlay/`.

## Version and packaging

- Project version `2026.12.27`; display/title `2026.12.27-wd5y-r3`; MSI
  product version `1.12.27.3`; installer docs stage
  `RELEASE-2026.12.27-wd5y-r3.md`; the original 2026.12.27 and r2 notes
  remain `RELEASE-2026.12.27-wd5y.md` and `RELEASE-2026.12.27-wd5y-r2.md`.
- Release artifacts: `NereusSDR-2026.12.27-wd5y-r3-Windows-x64.msi`,
  `.wixpdb` and `NereusSDR-2026.12.27-wd5y-r3-portable.zip`; earlier
  `2026.12.27-wd5y` and `r2` artifacts are preserved.
- Overlay patch series, documentation and verification checks move to
  `2026.12.27-wd5y-r3`, while preserving all earlier published releases.
