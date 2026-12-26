# WD5Y overlay â€” upstream PR notes (2026.12.25)

This branch is the **WD5Y Nereus overlay**: the complete WD5Y tree
(`2026.12.25-wd5y`) organised as 15 ordered feature groups so J.J. Boyd can
review the overlay, or take only the groups that are useful, without sorting
through one large change.

- Current release: `2026.12.25-wd5y`
- Previous releases kept intact: `2026.12.24-wd5y`, `2026.12.21-wd5y` and `2026.12.20-wd5y`
  (`wd5y-2026.12.24`, `wd5y-2026.12.21` and `wd5y-2026.12.20` tags)
- Windows release assets: `NereusSDR-2026.12.25-wd5y-Windows-x64.msi` and
  `NereusSDR-2026.12.25-wd5y-portable.zip`
- Complete feature inventory: `overlay/INVENTORY.md`
- Group map: `overlay/GROUPS.md`
- Patch series: `overlay/patches/0001-version-and-packaging.patch` â€¦
  `0015-misc-gui-and-root.patch`

## Upstream provenance

| Item | Value |
|---|---|
| Overlay base (patch anchor) | upstream `9cf603d51` |
| Upstream merged in 2026.12.17 | `main` `933f7c3ae`, `codex/bench-20261213-spots-roundtable` `be22dc056` |
| Upstream merged in 2026.12.19 (upstream 2026.12.2) | `main` `49005f8ae` |
| WD5Y source | 2026.12.14 WD5Y tree (`2d3556d01`) + 2026.12.17 merges + 2026.12.19 upstream merge + 2026-12-18 PA reading smoothing + 2026-12-19 text/text-box items |
| WDSP upgraded in 2026.12.20 | Official WDSP 2.2.0 (release 2026-12-15, version 220), full WD5Y/Nereus extension set retained |
| Release commit | `wd5y/2026.12.25` (`2026.12.25-wd5y`); previous `wd5y/2026.12.24`, `wd5y/2026.12.21` and `wd5y/2026.12.20` tags/releases intact |
| Reviewed upstream branches (2026-12-21) | PR #917 `codex/wd5y-display-build`, PR #918 `codex/wd5y-pa-tile`, PR #916 `codex/wdsp-2.2.0-integration`, `codex/wdsp-2.2.0` |
| Phone/iPad branch merged (2026-12-25) | `upstream/claude/rel-20261203-phone-6ba5c9` (`11c2675b8`; 65 non-merge commits; `b42635f36` intentionally omitted as superseded by PA Gain Calibration) |

The patch series applies cleanly to `9cf603d51` and reconstructs the
2026.12.20 WD5Y tree. The 2026.12.17 and 2026.12.19 upstream merges are
already folded into the WD5Y tree and therefore into the patches. The previous
`wd5y-2026.12.17` release is left intact.

**Merge policy:** where upstream and WD5Y both implement the same thing, WD5Y
wins and the duplicate is dropped; upstream changes are taken only where they
are a strict improvement and keep WD5Y behaviour; complementary features are
kept from both sides. Every WD5Y marker, member, function, settings key and
helper payload stays.

## Reviewed upstream updates (2026.12.25-wd5y)

- **WDSP NNR ARM64 (PRs #921/#924/#926):** five-tap NNR convolution
  specializations for Linux ARM64 Pi 4/Pi 5 preserving exact output and TAPR
  accumulation order, GCC scheduling flags, verification script, benchmark
  tool and live timing records.
- **Filter display/passband (#920/#931):** CW passband, handles and response
  follow the CW receive shift; receive windows centre on filter offset 0;
  local band-zoom rate changes no longer transiently bypass Alex.
- **Recording before PureSignal:** contact/MON/spectrum recording monitors
  after ALC before PureSignal correction (or ahead of AM/FM modulators), with
  separate recording levels and a -1 dB look-ahead limiter; transmitted I/Q
  unchanged.
- **RADE V2 1000 Hz filter:** RADE2-U/L use 1000-2000 Hz; schema-11 migration,
  transmit-slice tracking, operator-filter preservation and VFO tab fit.
- **Audio reliability:** remote receiver concealment, arrival-gap/rewind and
  worker-delay recovery, radio speaker diagnostics, and P2/P1 speaker catch-up.
- **Test portability:** `NEREUS_GUI_EXPORT` on Longpath instrument/filter/
  overlay classes, MSVC `/bigobj` for the remote media test, and local
  PureSignal auto-tune status wording allowlist.

## Phone/iPad release branch integrated (2026.12.25-wd5y)

All non-merge commits of `upstream/claude/rel-20261203-phone-6ba5c9` are
included, with conflicts resolved to keep WD5Y overlay features, attribution
and WDSP 2.2.0 behavior:

- **WaveNode USB power meter:** Core reads a WaveNode meter directly over USB
  (`WaveNodeUsb`, `docs/protocols/wavenode-usb.md`, `waveNodeUsbVersion`),
  desktop panel and remote-window meter selection.
- **Palstar HF-Auto control:** Auto, Bypass and antenna controls from the
  panel and from a remote window (`HfAutoControl`, `HfAutoPanel`,
  `hfAutoControlVersion`, `hfAuto.control`).
- **PA Gain Calibration band by band:** `PaGainCalibrationRun`,
  `PaGainCalibrationService`, Setup > PA > PA Gain panel and remote-window
  drive (Start/Go/Skip/Stop-Esc, dummy-load confirm, Keep/Revert), dated
  `AutoCal` profile and Copy Bands. Supersedes the old WD5Y passive
  Auto-Calibrate/Linearization UI (`b42635f36` omitted).
- **Per-band RF Power and Tune limits:** `PowerLimitSlider`/`LimitSlider`,
  right-click Limit menu, red mark, Setup > Transmit > Power Limits rows,
  `powerLimitsVersion` with `limitPowerByBandJson`/`limitTunePowerByBandJson`,
  iOS controls and `tst_power_limits`.
- **TX stage lights:** optional LEV/EQ/CFC/COMP/ALC row (`TxStageLights`).
- **CAT serial PTT:** Input PTT serial-port switch keys the radio
  (`CatSerialTransport`, `CatService`, `tst_cat_serial_ptt`).
- **Docked-panel keep width:** `keepWidthPx`/Keep this width unified with the
  WD5Y `anchorWidthPx`/`applyWidthSizing` width calculation.
- **Phone/iPad screens and link:** ANF controls, CW peak filter shape, RX1
  preamp gating, FreeDV Reporter spot visibility, per-band watt meter
  correction, power limits, PA calibration screens/pictures, link surface
  fixtures (135 capabilities, 178 SliceModel properties, 57 TransmitState
  properties, 251 commands) and Swift test updates.
- **Radio/audio/UI fixes:** precise 30 ms TX RF wait timer; VAX TX gain and
  noise-gate output; ANF Taps/Delay/Gain/Leak/Position; four NNR model
  choices; CW break-in/QSK/speed/APF from controllers and CAT; controller
  search and direct controls; HL2 output pins with N2ADR off; slice flag
  present values; typed-in radio identification; MMIO reading names; speaker
  volume half on first run; text-box fill on RX/TX swap; ANF naming; disabled
  slider/dropdown look; clearer wording; Windows CW-settings sync.

## Reviewed upstream branches (2026.12.21-wd5y)

- **PR #917 (`codex/wd5y-display-build`):** adopted the recalled/DSR waterfall
  row palette-map hoist and the S9 rounding regression test; its FFTW
  both-precision import-library fix, S9 rounding fix and docked edge-splitter
  guard were already in the WD5Y tree (redundant).
- **PR #918 (`codex/wd5y-pa-tile`):** adopted per-window status-bar PA tile
  smoothing/pacing (`src/gui/widgets/PaReadingSmoother.h`, `PaRowDisplay.h`,
  group `0015`), keeping `RadioModel` telemetry raw and removing the
  core-wide smoother (`src/core/PaReadingSmoother.h`).
- **PR #916 (`codex/wdsp-2.2.0-integration`):** integrated in separate WD5Y
  feature-block commits on `wd5y/2026.12.21` â€” TAPR WDSP 2.2.0 integration
  and four bundled NNR models with Voice/CW choices; broadband/floor nulling
  controls, PureSignal feedback, true-peak ALC and four CFC sizes;
  paired-desktop broadband nulling via diversity control v2 (live pair
  ownership, estimator state, v1 compatibility); WD5Y-adapted safety fixes
  in `main.c`, `calcc.c`, `impulse_cache.c` (group `0013`); source
  manifest/license census; and station/iOS fixture, remote-nulling,
  PureSignal-pause, playback-backlog and live-bit-at-exit verification. All
  WD5Y WDSP extensions remain in place; the task record is
  `docs/architecture/2026-12-21-wdsp-2.2.0-upstream-integration-task.md`.
- **`codex/wdsp-2.2.0`:** opt-in backend over a 2.10 default; redundant
  because WD5Y already vendors full WDSP 2.2.0 with its extensions.
- **Signal / Max Bin RX meter selection:** not in J.J. Boyd's PRs; retained
  in WD5Y 2026.12.21 as the fifth S-meter RX mode (`SMeter_RxSelect = 4`) with
  its true calibrated -73 dBm reference and `tst_smeter_signal_maxbin` tests.

## Upstream 2026.12.2 adopted in this update

`upstream/main` `49005f8ae` (PR #911/#907/#912 and 2026.12.2 release/docs)
brings, and this branch keeps:

- **FreeDV / RADE:** RADE Auto listening for V1 and V2 on USB/LSB with
  version/sideband narrowing and **Match TX**, the RADE 2.5 codec2 speech
  interface and receive bypass, X NNR clear, and FreeDV Reporter/QSY follow.
- **Roundtable:** desktop chat read marks and **Clear**, live talkers marked
  as keyed in the inspector, compact-dock/clear placement, and iPhone
  Roundtable transmit display/mentions/RX passband.
- **Tuning/controls:** Voice keyer Record level, VFO ANF saved-setting fix,
  TCI spot logger callsign/frequency, Andromeda saved button assignments/Band
  Shift, Sigi tuning/Roundtable/band-zoom and Red Pitaya meter fixes.
- **Workspaces/instruments:** **Fit to dock**, **Group applets into tabs**,
  Blank Canvas applet pop-out / `placeNewCanvasPanel` and single-pass free
  container placement, Frequency lock padlock/RX Passband switch, ANAN
  multi-meter menu/compact stack, LongPath passband, Cross needle updates,
  website and manual/docs refresh.

Conflict resolutions keep every WD5Y feature and marker: width anchor,
fill-height, text/text-box editing, PA reading smoothing, Anvelina DX outputs,
helper panels and overlay comments. The relocated `fitNewCanvasPanel` /
`tidyCanvas` copies carry upstream's new `placeNewCanvasPanel`, and container
placement combines WD5Y's strip-edge guard with upstream's `!placedBelow`
once-per-reconcile guard.

## Post-2026.12.21 WD5Y overlay additions (2026.12.24-wd5y)

- **PureSignal 3.0 fine-tuning:** optional WDSP 2.2.0 `calcc.c` setters and
  PureSignal window controls (STBL, EMA alpha, Pin/Pin alpha, TINT, Outlier,
  EQ density, DCB enable/cap, feedback target offset). Stock WDSP 2.2.0
  defaults are preserved; Anvelina Pro 3 defaults to 10 dB extra feedback
  attenuation; settings persist per radio and mirror in station links. This
  is a WD5Y overlay integration crediting Warren Pratt (NR0V) and WDSP
  contributors, Richard Samphire (MW0LGE) and Thetis contributors, Yurij
  (EU2AV) and contributors, and J.J. Boyd (KG4VCF) and NereusSDR contributors.
- **Manual/auto Auto-tune IMD3 (two-tone bench):** persisted
  `imd3AutoTuneEnabled` checkbox, Manual safe default. Explicit Auto runs
  only on the local station with an active two-tone test, MOX, permitted
  transmit, calibration processing and valid IMD3 frames; it sweeps bounded
  single-variable tuning candidates, scores settled averaged `worstImd3DBc`,
  restores baseline tuning on cancel/failure/gate loss/timeout, and applies
  and recalibrates the winner when it clears the improvement margin.

## Post-2026.12.20 WD5Y overlay addition â€” Signal / Max Bin S-meter

A WD5Y-original, right-click-selectable fifth S-meter mode carried by the
overlay patch series (groups `0001`, `0008`, `0009`, `0010`, `0012`, `0015`;
`overlay/verify.ps1` guards it). The S-meter right-click menu and VFO-flag
menu offer **Signal / Max Bin** beside Signal, Sig Avg, Signal Peak and Max
Bin:

- Quiet band: keeps the exact Max Bin reading (traditional low S floor; an
  80 m noise floor near -115 dBm stays low rather than showing the wideband
  Signal mode's -81 to -83 dBm).
- Signal in the active filter width: reads true in-filter channel power
  (total FFT power in the passband minus noise PSD estimated from bins
  outside the passband, never below the strongest bin), so SSB/wideband
  signals filling the filter stay linear and CW tracks the strongest bin. A
  fast-attack, 10 dB/s-release peak hold makes the reading follow true
  signal peaks instead of an average.
- S9 remains -73 dBm (S0 -127 dBm, 6 dB per S-unit), with the same RX offset
  applied once in the main S-meter and persistence (`SMeter_RxSelect = 4`;
  existing values 0-3 unchanged). `tests/tst_smeter_signal_maxbin.cpp` checks
  the mode against a true calibrated -73 dBm reference carrier, linearity,
  the exact Max Bin floor and peak hold. Test builds also carry the WDSP
  2.2.0 compatibility getter (`getMp_nbp` in `nbp.c/.h`, used with
  `getMp_bandpass` by the `NEREUS_BUILD_TESTS`-only `TxChannel` helpers) so
  `-DNEREUS_BUILD_TESTS=ON` compiles after 2.2.0 moved the `_nbp` and
  `_bandpass` structs private; overlay groups `0007` and `0013`.

## What's new in 2026.12.20-over-2026.12.19

WDSP 2.2.0 upgrade (release 2026-12-15, version 220): Adaptive/Automatic
Nulling for Diversity Reception, PureSignal optimization and about 3x faster
calibration calculation, Broadcast FM 384 kHz, increased Half-band Resampler
functionality, extensive parameter checking/return information, same-source
Windows/Linux/macOS portability, Reference Manual Appendices E/F/G; all WD5Y
WDSP hooks retained.

## What's new in 2026.12.19-over-2026.12.17

1. **PA voltage/current reading smoothing** â€” overlay groups `0008`, `0009`,
   `0012`.
   - `src/core/PaReadingSmoother.h` (new) plus `RadioModel` state
     (`m_paVoltsSmoother`, `m_paCurrentSmoother`, `m_paVoltsSmoothed`,
     `paReadings`, `handlePaTelemetry`): a 250 ms time-weighted EMA for native
     PA drain voltage and current. First sample and gaps >50 ms (RX status
     rate, key/unkey) snap to the true reading, steady values have no offset,
     and disconnects / calibration edits reset the filter. No settings keys or
     radio wire bytes change.
   - `MainWindow.cpp`: status-bar PA tile repaints at most 10 Hz so the
     1-decimal volt / 2-decimal amp text stays steady while keyed telemetry is
     dense.
   - `tests/tst_pa_reading_smoother.cpp`: first-sample exactness, 250 ms
     response, sparse-gap snap, reset, RadioModel volts/current and
     voltage-only change signal.
2. **Text and text box items** â€” overlay groups `0002`, `0003`, `0014`.
   - WaveNode items window (`WaveNodeItemsDialog.*`, `WaveNodeApplet.*`): the
     catalog adds **Text** (plain `TEXTOVERLAY` label) and **Text box**
     (`TEXTOVERLAY` with a filled background box); **Edit text / boxâ€¦** (or
     double-click) edits text, font size, text colour, background box on/off
     and box colour; `SOLID` background panels edit colour and `TEXT` readouts
     edit label/size/colour. Arrange mode also offers **Edit text / boxâ€¦** and
     **Delete selected item**.
   - Ordinary containers (`ContainerSettingsDialog.*`,
     `ContainerContentHost.cpp`): **Add > Indicators** offers **Text** and
     **Text box** beside the existing Text Readout and Text Overlay; item
     right-click **Edit text / boxâ€¦** opens Container Settings on that entry
     and Remove deletes it.
   - Edits are stored in the existing container/face records and overrides; no
     new settings keys or radio wire fields.
   - Manual: `docs/manual/10-customize.md` ("Add, edit and delete text and text
     boxes").

## Overlay groups (review map)

Each file belongs to exactly one patch; the patches apply in filename order
and never overlap.

| # | Patch | Files | What it covers |
|---|---|---:|---|
| 0001 | `0001-version-and-packaging.patch` | 81 | Version/title bumps, MSI + portable packaging, docs staging, build/export lists, release notes, licences, root README/WD5Y notes, phone-branch assets/docs |
| 0002 | `0002-containers-and-workspace.patch` | 56 | Containers, edge strips, workspace profiles, locks, minimums, width anchor, WaveNode items menu action, container text/text-box add and quick edit |
| 0003 | `0003-wavenode.patch` | 26 | Native WaveNode panel, faces, readouts, USB reader, Output Spectrum, SWR protect test, WaveNode items dialog (Text / Text box catalog and editor) |
| 0004 | `0004-hf-auto.patch` | 14 | Palstar HF-Auto panel, controls, MMIO bridge, tuner follow |
| 0005 | `0005-helpers-and-scripts.patch` | 8 | Helper runtime/supervision, start/exit scripts, station helper options |
| 0006 | `0006-rx-tx-applets.patch` | 16 | RX/TX applets, stage badges, chain sections, TX stage lights, RF/Tune power rows |
| 0007 | `0007-audio-and-dsp.patch` | 32 | RX/TX EQ, CFC, live waveforms, Power Hold, StageGuard, Audio Engine/TX channel audio tools |
| 0008 | `0008-chrome-and-status.patch` | 22 | Main window integration, VFO flag, station/status chrome, 10 Hz PA tile pacing |
| 0009 | `0009-models-and-core.patch` | 262 | RadioModel, calibration, Anvelina PureSignal/DX outputs, OC matrix, audio engine, PA reading smoother, Core helpers, PR #916 model/station wiring |
| 0010 | `0010-meters-and-presets.patch` | 25 | Meter items, presets, legacy items, WaveNode per-item fit/Arrange |
| 0011 | `0011-setup-and-dialogs.patch` | 39 | Setup pages and dialogs, OC Outputs, PA Gain Calibration/power limits, hardware pages |
| 0012 | `0012-tests.patch` | 453 | Unit/regression tests, including `tst_pa_reading_smoother`, PR #916 test suites and container/WaveNode workflows |
| 0013 | `0013-third-party.patch` | 214 | Vendored WDSP/FFTW/helper payloads, PR #916 WDSP 2.2.0 integration and shipped container-face files |
| 0014 | `0014-docs.patch` | 74 | Architecture, manual, handoff, WDSP 2.2.0 verification records and operator documentation |
| 0015 | `0015-misc-gui-and-root.patch` | 349 | Remaining GUI files and root assets |

See `overlay/GROUPS.md` for the detailed per-feature notes (PA Gain,
Anvelina DX outputs, WaveNode SWR protect, text/text boxes, PA smoothing, etc.)
and `overlay/INVENTORY.md` for the feature-by-feature file map.

## Suggested review order and taking only what you want

The small, independent groups can be reviewed or applied on their own:

- Helper panels: `0003-wavenode` and `0004-hf-auto`
- Helper runtime/scripts: `0005-helpers-and-scripts`
- Chrome/status: `0008-chrome-and-status`
- Meters/presets: `0010-meters-and-presets`
- Setup pages: `0011-setup-and-dialogs`
- Tests: `0012-tests`

For the new 2026.12.19 changes (PA smoothing moved per-window in 2026.12.21):

- PA reading smoothing: `0008` (tile listener/pacing) + `0015` (`PaReadingSmoother`
  and `PaRowDisplay` GUI widgets) + `0009` (raw `RadioModel` telemetry) +
  `0012` (tests)
- Text / text boxes: `0002` (container menu/edit) + `0003` (WaveNode catalog
  and editor) + `0014` (manual)
- Release/packaging only: `0001`

For the 2026.12.21 reviewed-branch updates:

- Recalled waterfall palette hoist and PA tile widgets: `0015`
- S9 rounding test, PA smoothing tests and the PR #916 test suites: `0012`
- PR #916 WDSP 2.2.0 feature integration and safety fixes (`RXA.c`, `TXA.c`,
  NNR/anull/CFC/ALC/AGC hooks, `main.c`, `calcc.c`, `impulse_cache.c`,
  `source-manifest.csv` and related WDSP files): `0013`
- PR #916 Core/model/station/iOS wiring (NNR choices, nulling controls,
  diversity control v2, link surface/fixtures, source scripts): `0001`,
  `0007`, `0009`, `0011`, `0012`, `0015`
- Version, packaging, release notes and overlay docs: `0001`

Apply one group (with `--3way` to resolve context against a newer branch):

```powershell
git apply --3way overlay\patches\0003-wavenode.patch
git apply --3way overlay\patches\0004-hf-auto.patch
```

Apply the whole overlay to a clean checkout at the base:

```powershell
git worktree add C:\NereusSDR-overlay 9cf603d51
powershell -ExecutionPolicy Bypass -File overlay\apply.ps1 -Repo C:\NereusSDR-overlay
```

The series was exported with `--no-renames`, so a moved file is deleted from
its old path as well as added at its new one.

## Verification

- Release build: Visual Studio 18 2026, x64, Release.
- `overlay/verify.ps1`: passes all 543 WD5Y marker and patch-series checks
  (including upstream 2026.12.2 merge preservation, PA smoothing and
  text/text-box checks).
- `overlay/patches/0001`â€“`0015` apply to `9cf603d51` and reconstruct the WD5Y
  tree; `overlay/INVENTORY.md` and `overlay/GROUPS.md` match the exported
  series.
- Bench: PA voltage/current smoothing confirmed on the Anvelina Pro 3;
  text/text-box add, edit and delete verified in WaveNode and containers.
- Packaging: MSI and portable ZIP built from this tree with helpers, container
  files and docs; the staged binaries match the Release build.

