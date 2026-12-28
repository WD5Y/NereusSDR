# NereusSDR 2026.12.27-wd5y-r2 - verified Thetis 2.10.4 dev19 and upstream branch review update

This is a **WD5Y overlay maintenance release** built on the immutable
**2026.12.26-wd5y** base (the stable 2026.12.24 codebase plus the 2026-12-26
PureSignal updates), continuing the `2026.12.27-wd5y` line with a verified
review of J.J. Boyd's `boydsoftprez/NereusSDR` `main`, its active phone
release branch and all remaining published branches. It preserves every WD5Y
overlay feature, including the old WD5Y PA Gain page, PureSignal
fine-tuning, manual/auto Auto-tune IMD3, the adjusted-item yellow highlight,
Save tuning, the Manual / Auto test steps button, containers, HF-Auto,
WaveNode, Anvelina additions, existing radio/PA profiles and settings. The
published `wd5y-2026.12.27`, `wd5y-2026.12.26`, `wd5y-2026.12.25`,
`wd5y-2026.12.24` and earlier tags, branches, releases and artifacts remain
untouched. This work is on branch `wd5y/2026.12.27`; the updated display
version is `2026.12.27-wd5y-r2` and MSI product version `1.12.27.2`.

## Upstream branch review update (`2026.12.27-wd5y-r2`)

On 2026-12-27 all **691** branches and tags of
`https://github.com/boydsoftprez/NereusSDR.git` were fetched and triaged
against the WD5Y 2026.12.27 tree. `upstream/main` was at `c369046cb`
(2026-12-23), the active release branch
`claude/rel-20261203-phone-6ba5c9` carried the newest recording, RADE,
audio-reliability and desktop fixes, and the older branches were checked
individually. WD5Y-adapted ports already recorded on `wd5y/2026.12.25` were
re-applied individually; neither that branch nor any upstream overlay or
phone re-export was merged wholesale. Attribution for each merged item is
kept with its source commits: **J.J. Boyd (KG4VCF)** and **Nereus
contributors** (including Simo IU3QEZ, Sigi DH1KLM and other upstream
authors named in the commits), with **Richard Samphire (MW0LGE)/Thetis
contributors** and **Warren Pratt (NR0V)/WDSP contributors** retained for
their code and descriptions, and **WD5Y overlay** integration preserved.

Merged compatible updates include:

- **Main-branch desktop fixes:** CW passband drawn around the dial in the
  filter pane; filter display and panadapter centred on filter offset 0;
  Alex bypass guard during zoom rate changes; updated Wi-Fi stall
  regression rows.
- **Safe active-branch desktop fixes:** closest-filter-preset matching and
  slice-following preset rows; slice flag starts from present values;
  AM Mod Monitor unavailable reason; Display applet whole value layout; RX
  equalizer title follows the slice letter; CW settings refresh in Setup;
  About dialog reports the WDSP version from WDSP; Instrument Footer and
  power bar limit text fit; disabled slider handle colour; ANF naming;
  container editor resize grip, MMIO Remove disabled state, title bar
  stacked volume boxes, PEQ dBFS labels, S-meter forward-power label
  spacing; FFT engine pointer cleared on close; remote Core banner name,
  new-container active slice, remote TX badge; container event-filter
  use-after-free guard; VFO filter button fit; reconnect timeout stop;
  log writer as a Qt thread; TGXL stale-sweep carrier guard.
- **Core/audio/recording safety and reliability:** pre-PureSignal voice
  recording path with recording levels and limiter plus restored
  `RecordingService::consumeMonitor` wiring; RADE V2 1000 Hz filter with
  settings schema v11 migration; background recording disk watch; remote
  audio catch-up/concealment/telemetry series for P1/P2 and native
  playback; refusal of transmission above 61.44 MHz with P1 drive gate;
  refused tunes no longer move antenna band tracking; RIT/XIT 10 kHz
  clamp; CW keyer re-evaluation ahead of TX frequency changes.
- **Build/test reliability:** persistent MSVC complete DLL export
  generation (`cmake/NereusDllExports.ps1`, `CMakeLists.txt`) so Qt
  meta-objects and constants are not dropped by CMake's auto-export scan;
  export annotations on the affected GUI/meter/instrument classes; new
  recording link/setup/access and WDSP recovery test registrations.

Deliberately deferred from the active phone release branch: the large new
logbook/Wavelog/QRZ/contest feature set, receive plugins (FX), PA
gain-calibration architecture, pulsed TUNE/EventBacklog rework, upstream
HF-Auto/WaveNode duplicates, RX1 preamp catalog migration, APF/CAT feature
work and phone-only platform/test-re-export changes. These need larger
schema/session migrations or would duplicate/conflict with the preserved
WD5Y overlay.

## Verification source and attribution

The upstream comparison was made against **Thetis v2.10.4 dev19**
(`AssemblyVersion 2.10.4.0`, `ReleaseNotes.txt` covering v2.10.4 dev19) in
Richard Samphire's Thetis source tree, not the older 2.10.3.13 archive.
NereusSDR's vendored WDSP 2.2.0 (`third_party/wdsp`, build
`release 2.2.0, 2026-12-10 13:51 UTC`) is already byte-identical to the
Thetis-dev WDSP tree, so WDSP was not replaced or modified.

Attribution for each merged item:

- **Thetis host PureSignal/audio behavior and UI**: **Richard Samphire
  (MW0LGE)** and **Thetis contributors**, GPL-3.0-or-later with the Thetis
  dual-licensing statement preserved in the source headers. Specific
  references are recorded at each change (`PSForm.cs`, `PSForm.designer.cs`,
  `radio.cs`, `eqform.cs`, `setup.cs` for v2.10.4 dev19).
- **WDSP 2.2.0 PureSignal 3.0, EQ/CFC and TX audio DSP**: **Warren Pratt
  (NR0V)** and **WDSP contributors**, GPLv2-or-later. Nereus uses the
  already-vendored WDSP unchanged.
- **PureSignal 3.0 fine-tuning, Anvelina Pro 3 defaults and WD5Y Auto-tune**:
  as credited in 2026.12.24/12.26 - **Warren Pratt (NR0V)/WDSP**,
  **Richard Samphire (MW0LGE)/Thetis**, **Yurij (EU2AV)** and contributors,
  integrated into the WD5Y overlay.
- **NereusSDR host integration and tests**: **J.J. Boyd (KG4VCF)** and
  **Nereus contributors**; **WD5Y overlay** integration and preservation.
  This release is a WD5Y overlay integration, not a replacement of WDSP or
  a claim over upstream work.

## PureSignal improvements ported from Thetis v2.10.4 dev19

- **100 ms Auto-Attenuate settling delay:** after an Auto-Attenuate step
  changes `ATTOnTX`, calibration restart waits 100 ms for the attenuation
  command to reach the radio, instead of relying on independent timers.
- **Auto-Attenuate Monitor gates:** no auto step while the WDSP solution
  status is nonzero, while feedback is zero/missing, or after the
  single-calibration retry cap is reached. Restore operations now increment
  the retry counter.
- **Strict Single Cal attempt and result handling:** Single Cal now requires
  a fresh calibration attempt before accepting `LSTAYON` with corrections
  applied. A stale `info[14]` from the previous calibration can no longer
  complete the action. A failed attempt returning to `LRESET` reports
  `PureSignal: calibration failed.` and stops instead of hanging.
  WD5Y Auto-tune's borrowed calibration path is explicitly excluded from the
  new failure/stop branch so its fresh-calibration and recovery logic stays
  intact.
- **Severe-overdrive and top-bucket warnings:** `info[6]` bit 1 (severe
  overdrive) now raises a visible warning and safely stops Single/Auto
  calibration and disables Auto-Cal; it also cancels a running WD5Y
  Auto-tune sweep and restores the baseline tuning. Bit 2 (top bucket out of
  reach) raises a rising-edge warning without stopping calibration. The
  PureSignal window colours the solution-status label and updates its
  tooltip, the applet/status instruments show severe overdrive, and the
  MainWindow surfaces warnings as 10-second toasts.
- **Signed, rate-aware TX/feedback delay:** the AMP Delay spin box accepts
  both positive TX delay and negative feedback delay, clamped to the WDSP
  phase/sample limit for the active calcc rate, and shows the actually
  applied delay (`Applied ... ns`). Per-radio settings accept the signed
  range `-25000000..25000000 ns`.
- **Correction file operation safety:** save/restore are blocked while an
  IMD3 Auto-tune sweep is active or while restore is requested during active
  calibration, with a clear feedback message. A correction file operation
  that does not finish within 10 seconds is cancelled and published as a
  failure rather than leaving the action pending forever.
- **Single Cal toggle ordering:** a second click cancels the pending toggle
  before any other side effect.

## Audio pathway improvements ported from Thetis v2.10.4 dev19

- **0 Hz EQ safety guard:** TX and RX parametric EQ now select the safe
  curve degree before installing a profile, matching Thetis `eqform.cs` /
  `radio.cs`. This prevents degree-0 interpolation from dividing 0/0 on a
  0 Hz first band and poisoning the impulse response/audio. A linked WDSP
  regression test verifies finite, nonzero TX audio with a 0 Hz first band.
- **Correct EQ cutoff labels:** the `ctfmode` choices now say
  `0: Roll off ends` and `1: Hold end gains` (with explanatory tooltips)
  instead of mislabelling mode 1 as "Notch", matching Thetis v2.10.4
  semantics and remote validation text.
- **PC mic channel-pick explanation:** the TX input Left/Right/Both controls
  now explain the level relationship between single-channel picks and the
  both-channel sum. NereusSDR intentionally preserves its own-level
  Left/Right implementation (documented in `DeviceSampleFormat.cpp`).
- **Verified already covered:** Nereus's weighted-NURBS DSP core, True Peak
  ALC, auto phase rotator, DEXP look-ahead, automatic nulling extensions and
  VAX TX downmix averaging are already present in the WDSP/audio core or
  host paths; the Thetis-specific VAC tools were reviewed but not merged in
  this maintenance release.

## Deliberately not merged in this release

The Thetis 2.10.4 review also examined the 16-cable VAC matrix/optimiser, the
full weighted-NURBS profile/legacy-migration UI, True Peak ALC and automatic
phase-rotator application properties, WFM stereo/band-stack migration, and
large TCI display/audio protocol additions. These require profile/session
schema migrations or substantial architecture changes and were not merged to
avoid destabilising the 2026.12.26 base. The existing WDSP DSP implementations
remain intact for a future scoped update.

## Verification

Targeted regression suites built and passed on this tree:

- `tests/tst_puresignal_coordinator.cpp`: 93 passed; includes new coverage for
  100 ms Auto-Attenuate settle, zero-feedback/no-step, solution-status
  overdrive/top-bucket warnings and abort, strict Single Cal attempt/LRESET
  failure, signed delay validation and Auto-tune save/restore/overdrive
  guards.
- `tests/tst_psform.cpp`: 25 passed, 1 skipped; checks applied-delay readout
  and signed-delay tooltip alongside existing WD5Y highlight/Save tuning/
  test-steps coverage.
- `tests/tst_ps3_settings_persistence.cpp`: 9 passed; includes signed delay
  round-trip and bounds.
- `tests/tst_ps3_lifecycle.cpp` (14), `tests/tst_ps3_session.cpp` (26),
  `tests/tst_ps3_correction_files.cpp` (7) and
  `tests/tst_ps3_tx_lane_deadlock.cpp` (8): passed.
- `tests/tst_wdsp210_cfc_compat.cpp`: 10 passed; includes the new 0 Hz TX EQ
  finite-audio regression.
- `tests/tst_tx_channel_eq_setters.cpp` (17),
  `tests/tst_remote_tx_eq_cfc.cpp` (32),
  `tests/tst_tx_eq_dialog.cpp` (73),
  `tests/tst_device_card_pairs_asio.cpp` (25 passed, 1 skipped),
  `tests/tst_psa_indicator.cpp` (32) and
  `tests/tst_applet_ps_wiring.cpp` (16): passed.
- WD5Y overlay verification re-exported and rechecked beyond 534 checks; the
  2026.12.26/2026.12.27 branches/tags and earlier artifacts remain untouched.

For the `2026.12.27-wd5y-r2` upstream-merge update, a targeted 68-test sweep
covering the merged areas passed **63/68** with the offscreen/font test
environment: PureSignal coordinator/PSForm/PS3 lifecycle-session-corrections,
recording contact/store/link/access/setup/DSR/disk-watch/TX monitor tap,
RADE V2 gate/mode/settings schema v11 migration, audio jitter/remote audio
receiver (including Wi-Fi stall rows)/telemetry/codec speaker output, filter
preset/CW filter pane/display composition/pan wings, container settings and
editor wiring, title bar/accessory readouts/sliders/PEQ/S-meter face,
band-plan guard and >61.44 MHz P1 drive refusal, RIT/XIT clamp, TGXL carrier
guard, log retention, and WDSP recovery. The 5 remaining failures are
pre-existing WD5Y/platform expectations rather than regressions from this
merge: Windows font-metric layout (`tst_longpath_instruments`, one
attenuator-layout row in `tst_rx_section_content`), deliberate WD5Y lock and
AGC-threshold migration policy (`tst_radio_slice_settings_restore`), WD5Y
workspace-preview self-heal snapshot (`tst_container_settings_workflow` and
one codec round-trip row), and WD5Y workspace-look color assertion in
`tst_vfo_widget_workspace_look`. The persistent complete-DLL-export build
fix was validated by rebuilding the libraries and merged test targets from
scratch after CMake regeneration.

Live radio/proof-of-transmission testing still requires the operator's
low-power dummy-load PureSignal routine: keep PS-A on, avoid `ForceATTwhenPSAoff`
single-cal behavior, and confirm feedback/corrections before RF.

## Version and packaging

- Project version `2026.12.27`; display/title `2026.12.27-wd5y-r2`; MSI
  product version `1.12.27.2`; installer docs stage
  `RELEASE-2026.12.27-wd5y-r2.md`; the original 2026.12.27 note remains
  `RELEASE-2026.12.27-wd5y.md`.
- Release artifacts: `NereusSDR-2026.12.27-wd5y-r2-Windows-x64.msi` and
  `NereusSDR-2026.12.27-wd5y-r2-portable.zip`; earlier
  `2026.12.27-wd5y` artifacts are preserved.
- Overlay patch series, documentation and verification checks move to
  `2026.12.27-wd5y-r2`, while preserving the original 2026.12.27 release
  note context, its `wd5y-2026.12.27` tag/artifact record and all earlier
  published releases.
