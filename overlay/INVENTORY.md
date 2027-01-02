# WD5Y Nereus overlay - day one to 2027.01.01-wd5y

This is the human-readable inventory of every WD5Y addition carried by the
2026.12.29-wd5y-r10 WD5Y Nereus overlay (stock-Thetis PureSignal
Auto-Attenuate feedback target with the Anvelina offset opt-in, PureSignal
AmpView failed-calculation display publication with Fit PASS/FAIL flag,
PureSignal applet Auto-ATT/TX ATT readout with safe TX ATT refresh,
IMD3 startup-off consistency,
receive-only RX Noise Floor mode with persisted per-band adaptive floors and
Signal / Max Bin alignment on top of 2026.12.29-wd5y; the immutable
2026.12.26-wd5y base with
official WDSP 2.2.0, version 220, PureSignal 3.0 fine-tuning, manual/auto
Auto-tune IMD3, verified Thetis v2.10.4 dev19/dev20 updates, the Thetis
dev21/dev22 hybrid review, and reviewed upstream main/branch updates). It
carries every item from the 2026.12.13 overlay plus the 2026.12.14,
2026.12.17, 2026.12.19, 2026.12.20, 2026.12.21, 2026.12.24, 2026.12.26,
2026.12.27, 2026.12.28 and 2026.12.29 additions listed below. The 2026.12.25
overlay re-export and phone-only architecture remain excluded from this
maintenance tree.


## Eras and dates

| Era | Dates | What it covers |
|---|---|---|
| Thetis additions | 2023-01-14 → 2026-11-22 | Meter faces, cross-needle and round dials, stage badges, VFO ideas, EQ/CFC displays, container/panel model, helper handoffs |
| HF-Auto / WaveNode handoff | 2026-11-09/10 | HF-Auto MMIO frontend, controller supervision, WaveNode USB reader and MMIO variable set |
| Nereus working trees | 2026-10-08 → 2026-11-19 | Early Nereus experiments, preserved trees and snapshots |
| Nereus releases | 2026-11-21 to 2026-12-21 | 12.3, 12.4, 12.5, 12.6, 12.7, 12.8, 12.11, 12.13, 12.14, 12.17, 12.19, 12.20-wd5y and 12.21-wd5y |

The commits remain the authoritative record; `WD5Y-README.md` has the long-form
history. This inventory is the feature map used by the overlay.

## Release timeline

- **2027.01.02-wd5y - 2027-01-02 upstream hybrid sync.** Thetis `dev`
  unchanged at `ece3269` (`2.10.4-dev22`). Ported compatible upstream
  NereusSDR desktop/core fixes with J.J. Boyd (KG4VCF) attribution: Windows
  spectrum direct presentation and due-time waterfall pacing (`1c16883f9`,
  `3749945b7`), P2 pre-connect primary receiver-rate seed (`eede013ff`), and
  composite Windows meter stacks across dock changes (`1dda102f3`). Deferred
  temporary spectrum-own-thread test build, digital-voice/RADE feature set,
  transverter program, main docs/iOS-only changes and README visual refresh.
  Display `2027.01.02-wd5y`, MSI `2.1.2.0`; release note
  `RELEASE-2027.01.02-wd5y.md`; earlier notes/tags preserved. Overlay groups
  `0001`-`0015`.
- **2027.01.01-wd5y-r10 - late-bound IMD3 control sync.** PureSignal Bench
  forms (including embedded container copies) late-bind to
  `pureSignalCoordinatorReady` and sync `show2ToneMeasurements` immediately;
  TxApplet owns one coordinator connection for all processing-row copies; and
  PureSignalApplet picks up an existing coordinator at construction. Auto-tune's
  automatic IMD3 enable now updates the "Show 2Tone measurements" checkbox and
  applet/TxApplet IMD3 buttons together with the panadapter display. Display
  `2027.01.01-wd5y-r10`, MSI `2.1.1.10`; release note
  `RELEASE-2027.01.01-wd5y-r10.md`; earlier notes/tags preserved. Overlay
  groups `0001`-`0015`.
- **2027.01.01-wd5y-r9 - one-shot arm hardening, Keep-best across Single Cal.**
  One-shot Auto-tune clears both its persisted preference and explicit arm
  token at completion/failure/cancel so a later two-tone stop/start cannot
  re-arm from a stale enabled value; only a fresh operator check arms another
  sweep, with arm/start/clear logging. Single Cal's PS-A-off forced 31 dB
  safety TX ATT is remembered and restored when PS-A re-engages, persisted as
  the operator value, and excluded from Keep-best condition clearing and
  evaluation; after returning to the operator condition a clean two-tone
  calibration >2 dB worse restores the kept best. Display
  `2027.01.01-wd5y-r9`, MSI `2.1.1.9`; release note
  `RELEASE-2027.01.01-wd5y-r9.md`; earlier notes/tags preserved. Overlay
  groups `0001`-`0015`.
- **2027.01.01-wd5y-r8 - IMD3 auto-enable, panadapter Smooth trackbar, exit script.**
  One-shot Auto-tune automatically turns on IMD3 measurements/overlay when
  the bench starts/arms if the IMD3 button was off and leaves them on for the
  result; the Display pill Spectrum page gains a Smooth PTB trackbar with
  Off/Light/Medium/Smooth/Extra profiles covering Spectrum Detector/Averaging/
  Avg Time and FFT Size/Fixed sizing/Window/FPS; and normal window close
  launches the configured exit script (Denkovi relays off) before audio/WDSP/
  radio teardown, once per exit, waiting up to 15 s and logging the outcome,
  with the aboutToQuit fallback skipping if already started. Display
  `2027.01.01-wd5y-r8`, MSI `2.1.1.8`; release note
  `RELEASE-2027.01.01-wd5y-r8.md`; earlier notes/tags preserved. Overlay
  groups `0001`-`0015`.
- **2027.01.01-wd5y-r7 - one-shot IMD3 Auto-tune (auto-unchecks).**
  Auto-tune IMD3 now arms one sweep per check and automatically unchecks its
  persisted preference after successful completion, failure/timeout or
  automatic cancellation, retaining the outcome status and returning to
  Manual so another two-tone test never repeats the sweep without a fresh
  check. The checkbox label, tooltip, status lines, Manual / Auto test steps
  dialog, manual and protected-marker list document the one-shot behavior.
  Display `2027.01.01-wd5y-r7`, MSI `2.1.1.7`; release note
  `RELEASE-2027.01.01-wd5y-r7.md`; earlier notes/tags preserved. Overlay
  groups `0001`-`0015`.
- **2027.01.01-wd5y-r6 - keep best IMD3 correction (condition-scoped).**
  Added optional PureSignal bench memory that stores the best measured
  two-tone IMD3 correction for the current band / TX ATT / xPA state and
  restores it after a later calibration measures >2 dB worse, using safe
  local two-tone/MOX/feedback/solution gates and an in-memory WDSP CALCC/IQC
  snapshot; cleared on condition change and session-scoped. Display
  `2027.01.01-wd5y-r6`, MSI `2.1.1.6`; release note
  `RELEASE-2027.01.01-wd5y-r6.md`; earlier notes/tags preserved. Overlay
  groups `0001`-`0015`.
- **2027.01.01-wd5y-r5 - demand-mode low-power refinement and xPA trigger.**
  When feedback remains at or below 128 with TX ATT already at the board
  minimum, PS-A demand mode queues bounded extra Single-Cal refinement passes
  instead of holding the first fit; external PA (xPA) changes also arm a
  fresh demand snapshot. Added a visible PureSignal note plus tooltip/manual
  guidance for the 5 W / 0 dB TX ATT case. Display `2027.01.01-wd5y-r5`, MSI
  `2.1.1.5`; release note `RELEASE-2027.01.01-wd5y-r5.md`; earlier
  notes/tags preserved. Overlay groups `0001`-`0015`.
- **2027.01.01-wd5y-r4 - PureSignal Auto-Attenuate TX ATT reset handshake.**
  `StayOn` keeps the PureSignal feedback pipeline alive while Auto-Attenuate
  owns a reset/ATT transaction or a fresh calibration attempt awaits timer2,
  so WDSP acknowledges `LRESET` and TX ATT steps down from 31 dB during
  two-tone/Single-Cal/demand mode instead of stalling with raw feedback 1.
  Display `2027.01.01-wd5y-r4`, MSI `2.1.1.4`; release note
  `RELEASE-2027.01.01-wd5y-r4.md`; earlier notes/tags preserved. Overlay
  groups `0001`-`0015`.
- **2027.01.01-wd5y-r3 - NFL RX ATT tracking and S-meter floor alignment.**
  With NFL engaged, step ATT moves the panadapter noise floor and every
  S-meter source together; all meter modes align their quiet floor to the
  displayed panadapter noise floor while calibrated signals stay true.
  Removed forced Zero-floor-at-S0/range override. Display
  `2027.01.01-wd5y-r3`, MSI `2.1.1.3`; release note
  `RELEASE-2027.01.01-wd5y-r3.md`; earlier notes/tags preserved. Overlay
  groups `0001`-`0015`.
- **2027.01.01-wd5y-r2 - calibrated noise floor at S0 and S-meter alignment.**
  Added opt-in **Zero floor at S0 (calibrated signals)** in RX Noise Floor:
  per-source tracked floors map to S0 (-127 dBm), panadapter/waterfall and
  Noise Floor line sit at S0, receive bottom held at S0 minus 3 dB, and
  calibrated signals above threshold return to true dBm. Audio gate depth
  unchanged. Display `2027.01.01-wd5y-r2`, MSI `2.1.1.2`; release note
  `RELEASE-2027.01.01-wd5y-r2.md`; earlier notes/tags preserved. Overlay
  groups `0001`-`0015`.
- **2027.01.01-wd5y-r1 - restore WD5Y panadapter and fix release title.**
  Reverted the `5b261f72f` spectrum level-scale port from the initial sync;
  kept remote pan redraw (`a1437ef15`) and Roundtable band grouping
  (`bae29519e`); fixed stale r11 display title via CMake regeneration.
  Display `2027.01.01-wd5y-r1`, MSI `2.1.1.1`; release note
  `RELEASE-2027.01.01-wd5y-r1.md`; earlier notes/tags preserved. Overlay
  groups `0001`-`0015`.
- **2027.01.01-wd5y - 2027-01-01 upstream hybrid sync.** Thetis `dev`
  unchanged at dev22. Ported standalone Nereus upstream fixes: remote pan
  redraw after receiver move (`a1437ef15`), still spectrum level scale with
  moving trace (`5b261f72f`), Roundtable frequency band grouping
  (`bae29519e`). Deferred transverter-support and digital-voice-modes feature
  programs, iOS, logbook, VST3 and dependent follow-ups. Display
  `2027.01.01-wd5y`, MSI `2.1.1.0`; release note
  `RELEASE-2027.01.01-wd5y.md`; earlier notes/tags preserved. Overlay groups
  `0001`-`0015`.
- **2026.12.29-wd5y-r11 - PS-A demand mode key-down re-arm fix.** Demand mode
  re-arms one Single-Cal on each MOX key-down and uses `info[14]` for the
  applied-correction check, fixing the post-unkey stuck-off state (Correction
  Off, stage Reset, feedback 1, TX ATT stuck at 31 dB). Display
  `2026.12.29-wd5y-r11`, MSI `1.12.29.11`; release note
  `RELEASE-2026.12.29-wd5y-r11.md`; earlier notes/tags preserved. Overlay
  groups `0001`-`0015`.
- **2026.12.29-wd5y-r10 - IMD3 startup consistency and TX ATT readout.** IMD3
  measurements start off every launch across the panadapter header rail,
  spectrum overlay, PureSignal applet, TxApplet and Bench; the PureSignal
  applet shows a compact `Auto-ATT: ON · TX ATT: 0 dB` line only while
  engaged; PS-A start refreshes the TX ATT readback safely (readback-only)
  and the settled per-band TX ATT is saved after unkey. Display
  `2026.12.29-wd5y-r10`, MSI `1.12.29.10`; release note
  `RELEASE-2026.12.29-wd5y-r10.md`; earlier notes/tags preserved. Overlay
  groups `0001`-`0015`.
- **2026.12.29-wd5y-r9 - PureSignal AmpView failure visibility.** Publish raw
  measured samples with flat identity correction on a failed `calcc.c`
  calculation clean-up path (matching WDSP 1.29's diagnostic display intent
  without changing the 2.2.0 engine), show **Fit: WAITING / PASS / FAIL**
  from native info[0..3]/info[6] in AmpView and the main PureSignal Bench,
  and add opt-in per-radio PS-A demand mode (**Recalibrate only when
  needed**) triggered by missing correction, TX ATT, TX band or calibration
  settings). Display `2026.12.29-wd5y-r9`,
  MSI `1.12.29.9`; release note `RELEASE-2026.12.29-wd5y-r9.md`; earlier
  notes/tags preserved. Overlay groups `0001`-`0015`.
- **2026.12.29-wd5y-r8 - stock Thetis PureSignal Auto-Attenuate target.**
  Restore stock target 152.293 and thresholds 128/181 as the default on every
  model, including Anvelina Pro 3 (feedback 41 at 31 dB ATT now steps to
  20 dB like Thetis); keep the Yurij/EU2AV Anvelina feedback-target offset
  as an opt-in per-radio 0-20 dB **Override feedback target** control.
  Display `2026.12.29-wd5y-r8`, MSI `1.12.29.8`; release note
  `RELEASE-2026.12.29-wd5y-r8.md`; earlier notes/tags preserved. Overlay
  groups `0001`-`0015`.
- **2026.12.29-wd5y-r7 - persisted per-band RX Noise Floor baselines.**
  Save learned per-band audio and S-meter/panadapter floor baselines as
  additive `RxNoiseFloor/` settings keys and reload them at startup while
  keeping live adaptive re-learning. Display `2026.12.29-wd5y-r7`,
  MSI `1.12.29.7`; release note `RELEASE-2026.12.29-wd5y-r7.md`; earlier
  notes/tags preserved. Overlay groups `0001`-`0015`.
- **2026.12.29-wd5y-r6 - per-band adaptive RX Noise Floor.** Keep learned
  quiet floors per receiver/band as a seed while live tracking follows time
  of day, band openings, mode/filter width, preamp/attenuator and antenna
  changes across audio, panadapter and S-meter modes; calibration remains
  linear S9 = -73 dBm. Display `2026.12.29-wd5y-r6`, MSI `1.12.29.6`;
  release note `RELEASE-2026.12.29-wd5y-r6.md`; earlier notes/tags
  preserved. Overlay groups `0001`-`0015`.
- **2026.12.29-wd5y-r5 - Signal / Max Bin RX Noise Floor S-meter floor.**
  Measure Max Bin from the raw pre-shaped trace and track the Signal / Max Bin
  hybrid quiet floor so noise drops by the full selected depth and real
  carriers return to true calibrated dBm. Display `2026.12.29-wd5y-r5`,
  MSI `1.12.29.5`; release note `RELEASE-2026.12.29-wd5y-r5.md`; earlier
  notes/tags preserved. Overlay groups `0001`-`0015`.
- **2026.12.29-wd5y-r4 - RX Noise Floor S-meter peak-floor alignment.**
  Track quiet peak/average S-meter floors separately and passband-peak floor
  for Max Bin / Signal / Max Bin so every S-meter mode follows the lowered
  floor and restores the calibrated signal level. Display `2026.12.29-wd5y-r4`,
  MSI `1.12.29.4`; release note `RELEASE-2026.12.29-wd5y-r4.md`; earlier
  notes/tags preserved. Overlay groups `0001`-`0015`.
- **2026.12.29-wd5y-r3 - RX Noise Floor S-meter alignment.** Panadapter
  passband Max Bin and Signal / Max Bin S-meter sources use the same noise-floor
  depth/threshold shaping as the trace and other S-meter modes. Display
  `2026.12.29-wd5y-r3`, MSI `1.12.29.3`; release note
  `RELEASE-2026.12.29-wd5y-r3.md`; earlier notes/tags preserved. Overlay
  groups `0001`-`0015`.
- **2026.12.29-wd5y-r2 - receive-only RX Noise Floor mode.** Per-receiver
  `NFL` control in the RX pallet (right-click quick popup) and Setup > DSP >
  AGC/ALC: look-ahead audio expander, RF/passband keep-open, panadapter and
  S-meter display shaping; defaults Off / 18 dB / 6 dB; schema v11. Display
  `2026.12.29-wd5y-r2`, MSI `1.12.29.2`; release note
  `RELEASE-2026.12.29-wd5y-r2.md`; earlier notes/tags preserved. Overlay
  groups `0001`-`0015`.
- **2026.12.29-wd5y - Thetis dev21/dev22 hybrid review and 2026-12-29 upstream
  update.** Adds OrionMKII Gnd BPF2 visibility and spectrum/waterfall divider
  right-click/double-click reset from Thetis v2.10.4 dev21/dev22; merges CAT
  RIT/XIT limit readback and callback safety, remote typed-CW hex identity,
  CAT Input PTT serial switch lines, TX audio meters across reconnect, P1
  speaker demand, first-run speaker level adaptation, FreeDV Reporter spots
  panadapter toggle, Audio Chain dash and settings-scope exemption fixes.
  Display/title `2026.12.29-wd5y`, MSI `1.12.29.1`; release note
  `RELEASE-2026.12.29-wd5y.md`; earlier notes/tags preserved. Overlay groups
  `0001`-`0015`.
- **2026.12.27-wd5y-r3 - Thetis dev20 profile review and 2026-12-28 upstream
  update.** Merges legacy-profile wiring inheritance and `Mic_Source` Vax
  round-trip from Thetis v2.10.4 dev20, plus background Core firewall rules,
  panadapter no-slice hint, MainWindow teardown disconnect, selected Core
  readability, WSJT-X spot modes, engine-owned audio pull buffers,
  per-profile spot/FreeDV logs, recordings Play names and MSVC/Qt 6.4 build
  fixes from the latest `boydsoftprez/NereusSDR` branches. Display/title
  `2026.12.27-wd5y-r3`, MSI `1.12.27.3`; release note
  `RELEASE-2026.12.27-wd5y-r3.md`; earlier 2026.12.27 and r2 notes/tags stay
  preserved. Overlay groups `0001`-`0015`.
- **2026.12.27-wd5y-r2 - upstream main and branch review update.** Reviews
  all 691 `boydsoftprez/NereusSDR` branches/tags and merges compatible
  desktop, core, recording, RADE V2, audio-reliability, safety and build
  fixes while preserving every WD5Y overlay feature. Adds complete MSVC DLL
  export generation (`cmake/NereusDllExports.ps1`) and export annotations.
  Display/title `2026.12.27-wd5y-r2`, MSI `1.12.27.2`; release note
  `RELEASE-2026.12.27-wd5y-r2.md`; the original 2026.12.27 note and tag stay
  preserved. Overlay groups `0001`, `0002`, `0003`, `0006`, `0007`, `0008`,
  `0009`, `0010`, `0011`, `0012`, `0013`, `0014`, `0015`.
- **2026.12.27-wd5y - verified Thetis v2.10.4 dev19 PureSignal and audio
  updates.** Maintenance release on the immutable 2026.12.26-wd5y base.
  PureSignal: 100 ms Auto-Attenuate settle; Monitor solution-status/feedback/
  retry gates; strict Single Cal fresh-attempt/LSTAYON/LRESET handling;
  severe-overdrive/top-bucket warnings, UI/toast and safe abort; signed
  rate-aware TX/feedback delay with applied-delay readout; 10 s correction
  file timeout; Auto-tune save/restore/overdrive guards. Audio: TX/RX EQ
  0 Hz safe curve-degree guard, corrected EQ cutoff labels and PC mic
  channel-pick tooltip. Attribution: Richard Samphire (MW0LGE)/Thetis
  contributors for host logic/UI; Warren Pratt (NR0V)/WDSP contributors for
  unchanged WDSP 2.2.0; J.J. Boyd (KG4VCF)/Nereus contributors for
  integration and tests; WD5Y overlay preserved. Version/title
  `2026.12.27-wd5y`, MSI `1.12.27.1`; release note
  `RELEASE-2026.12.27-wd5y.md`; overlay groups `0001`, `0007`, `0008`,
  `0009`, `0011`, `0012`, `0015`.
- **2026.12.26-wd5y - PureSignal Auto-tune reliability update.** Maintenance
  release on the stable 2026.12.24-wd5y baseline (not 2026.12.25), preserving
  the old WD5Y PA Gain page, PA profiles/settings and all WD5Y overlay
  features. Fixes post-sweep `state=0 corrApplied=0` by requiring fresh
  successful calibration for each candidate and the winning recalibration,
  ignoring stale corrections-applied state, and restoring baseline tuning and
  operator calibration mode on timeout/cancel/failure. Adds adjusted-item
  status/yellow highlight and a Save tuning action; clears highlight on
  defaults restore. Regression tests cover stale state, winner recalibration
  timeout/cancel recovery, Auto-Cal resume, highlight and save. Version/title
  `2026.12.26-wd5y`, MSI `1.12.26.1`; release note
  `RELEASE-2026.12.26-wd5y.md`; overlay groups `0001`, `0009`, `0012`, `0015`.
- **2026.12.24-wd5y - PureSignal 3.0 fine-tuning and optional manual/auto
  Auto-tune IMD3.** Builds on 2026.12.21-wd5y and keeps published
  `wd5y-2026.12.21`, `wd5y-2026.12.20` and earlier releases/tags intact.
  Optional WDSP 2.2.0 `calcc.c` setters expose STBL, EMA alpha, Pin/Pin
  alpha, TINT to NURBS fit resolution, Outlier, EQ density, DCB and
  reset-to-defaults, with stock 2.2.0 defaults and PureSignal window controls.
  Adds opt-in per-radio feedback-target offset scaling Auto-Attenuate target,
  indicator zones and single-cal range (0 dB default on every model, matching
  stock Thetis; 0-20 dB override, preserving the EU2AV Anvelina experiment).
  Persists per radio and mirrors in station links. Adds persisted
  `imd3AutoTuneEnabled` checkbox (Manual safe default):
  Auto is local-only and requires active two-tone test, MOX, transmit
  permission, calibration processing and valid IMD3 frames; it sweeps
  bounded single-variable candidates, scores settled averaged
  `worstImd3DBc`, restores baseline tuning on cancel/failure/gate loss/reset/
  timeout, preserves Auto-Cal preference, and applies plus recalibrates the
  winner. Version/title/package: `2026.12.24-wd5y`, MSI `1.12.24.0`; release
  note `RELEASE-2026.12.24-wd5y.md`; overlay groups `0001`, `0007`, `0009`,
  `0012`, `0013`, `0014`, `0015`.
- **2026.12.21-wd5y - reviewed upstream branch updates.** Keeps the complete
  2026.12.20 WDSP 2.2.0 + WD5Y overlay tree and the published
  `wd5y-2026.12.20` tag/release intact. Adopted from J.J. Boyd's branches:
  recalled/DSR waterfall rows resolve the palette map once per row and the S9
  rounding regression test (PR #917); per-window status-bar PA tile smoothing
  and 10 Hz pacing via `src/gui/widgets/PaReadingSmoother.h` and
  `PaRowDisplay.h` with raw model telemetry (PR #918; core
  `PaReadingSmoother.h` removed); and the complete PR #916 WDSP 2.2.0
  integration in separate feature-block commits: all four bundled NNR models
  with remembered Voice/CW choices, broadband/floor nulling controls,
  PureSignal feedback, true-peak ALC and four CFC sizes, paired-desktop
  broadband nulling through diversity control v2 (live pair ownership,
  estimator state, v1 compatibility), WD5Y-adapted safety fixes in `main.c`
  (exit publication order), `calcc.c` (partial PureSignal teardown guard) and
  `impulse_cache.c` (interrupted-save validation/recovery), WDSP source
  manifest/license census, and station/iOS contract, fixture, remote-nulling,
  PureSignal-pause, playback-backlog and live-bit-at-exit verification. WD5Y
  mirror policy now carries `autoAgcFloorCalDb`, `nnrDspLoadPercent` and
  `txAudioCheckEnabled`, and the link surface/session fixtures pin WD5Y's
  wire ordinals and defaults. `codex/wdsp-2.2.0` is redundant. The **Signal /
  Max Bin** fifth S-meter RX mode is not in J.J. Boyd's PRs and is retained in
  12.21. Version/title/package: `2026.12.21-wd5y`, MSI `1.12.21.0`; release
  note `RELEASE-2026.12.21-wd5y.md`; task record
  `docs/architecture/2026-12-21-wdsp-2.2.0-upstream-integration-task.md`;
  overlay groups `0001`, `0007`, `0008`, `0009`, `0011`, `0012`, `0013`,
  `0014`, `0015`.
- **Post-2026.12.20 WD5Y overlay addition - Signal / Max Bin S-meter mode.**
  Fifth S-meter RX mode selected by right-click on the S-meter (and in the
  VFO-flag S-meter menu). A WD5Y-original hybrid: quiet-band reading follows
  the exact Max Bin floor (traditional low S reading; e.g. 80 m noise near
  -115 dBm does not jump to the wideband Signal meter's -81 to -83 dBm);
  when a signal is present in the active filter width the reading is the true
  in-filter channel power (total FFT power in the passband minus noise PSD
  estimated from bins outside the passband with a window-mainlobe guard,
  linear with a 4-sigma significance gate), peak-detected with fast attack
  and 10 dB/s release so it reaches true peaks rather than following an
  average, and never below the strongest bin. SSB/wideband signals filling
  the filter stay linear and aligned (no in-passband q25 self-compression).
  Calibration is S9 = -73 dBm, S0 = -127 dBm, 6 dB per S-unit (same RX offset
  as the other signal readings, applied once in the main S-meter).
  Persisted as `SMeter_RxSelect = 4`; existing modes and values 0-3 are
  unchanged. Verified against a true calibrated -73 dBm reference carrier by
  `tests/tst_smeter_signal_maxbin.cpp`. Files:
  `src/gui/SpectrumWidget.cpp/.h`, `src/gui/SMeterWidget.cpp/.h`,
  `src/gui/meters/MeterPoller.cpp/.h`, `src/core/meters/SliceMeterPump.cpp/.h`,
  `src/gui/MainWindow.cpp`, `src/gui/widgets/VfoWidget.cpp`,
  `src/gui/instruments/SMeterDialContent.cpp/.h`,
  `tests/tst_smeter_signal_maxbin.cpp`, tests, `CHANGELOG.md`,
  `WD5Y-README.md`; overlay groups `0001`, `0007`, `0008`, `0009`, `0010`,
  `0012`, `0013`, `0015` (`0007`/`0013`: WDSP 2.2.0 test-build getter fix).
- **2026.12.20-wd5y** – upgrades the WDSP library to official WDSP 2.2.0
  (release 2026-12-15, version 220) while retaining the full WD5Y overlay and
  every Nereus/WD5Y WDSP extension. WDSP 2.2.0 adds Adaptive/Automatic Nulling
  for Diversity Reception (`anull.c/.h`, multiple modes), PureSignal
  optimization for hardware glitches and operating-condition changes, about
  3x faster PureSignal calibration, Broadcast FM 384 kHz operation, increased
  Half-band Resampler functionality, extensive parameter checking and return
  information, same-source Windows/Linux/macOS portability, and Reference
  Manual Appendices E/F/G. Version, MSI (1.12.20.0), docs and packaging move
  to `2026.12.20-wd5y`.
- **2026.12.19-wd5y** — release on the 2026.12.17 base (`upstream/main`
  `933f7c3ae` and `codex/bench-20261213-spots-roundtable` `be22dc056` merged
  into the 2026.12.14 WD5Y tree), updated with `upstream/main` `49005f8ae`
  (upstream 2026.12.2, 2026-12-19: RADE Auto and FreeDV RADE 2.5 codec2
  refresh, Roundtable chat read marks/Clear and live talkers, dock Fit to
  dock/tabbed applets, Blank Canvas panel placement and reconcile fixes,
  Andromeda/TCI spot fixes, website/docs). Adds native PA drain voltage and
  current display smoothing (`PaReadingSmoother`) and 10 Hz status-bar PA
  tile pacing (see the PA display smoothing table below), plus text and
  text-box add / edit / delete in the WaveNode items window and Container
  Settings (see the text item table below). Keeps every 2026.12.17 addition.
- **2026.12.17-wd5y** — merges `upstream/main` `933f7c3ae` and
  `codex/bench-20261213-spots-roundtable` `be22dc056` into the 2026.12.14
  WD5Y tree. Keeps every WD5Y addition (per-item text fit, width anchor,
  WaveNode items dialog, temperature twin placement, RX guard hidden polling,
  EQ/CFC waveform toggle persistence and post-EQ/post-CFC taps).
- **2026.12.14-wd5y** — upstream `codex/bench-20261213-spots-roundtable`
  `e58b5d6f8`; WaveNode independent item sizing, width anchor for strip
  pallets and horizontal groups, WaveNode add/delete items dialog, Celsius/
  Fahrenheit temperature twin placement and size, RX guard polling fix.
- **2026.12.11-wd5y** — merged upstream `9cf603d51`; keeps every 12.8 change;
  final native WaveNode/HF-Auto panels, helper runtime, Output Spectrum,
  AmpView, stage badges, VFO work, CPU/GPU usage, and the 12.11 MSI/docs.
- **2026.12.8-wd5y** — upstream `0ce18110d`; QRZ collapsed-card persistence,
  custom-bar scale-label size (1.12.8.1).
- **2026.12.7-wd5y** — upstream `00f118e2c`; PstRotator UDP aiming, editable
  serial path, main-panel pallets, Minimum Set/Reset, AmpView persistence,
  compact PureSignal, Output Spectrum toggle, locked dividers, VFO lock.
- **2026.12.6-wd5y** — upstream `0184c3fa6`; horizontal/vertical panel fill,
  orientation-aware container minimums, AmpView attachment, compact PureSignal,
  session VFO lock and memory recall.
- **2026.12.4** — waterfall colour-map row cache (display CPU cost).
- **2026.12.3** — upstream 2026.12.0 merge; WDSP 2.11, TX/RX EQ and CFC
  display, WaveNode helper safety, Output Spectrum, Anvelina PureSignal/Rx
  Bypass, Audio Chain, stage guards, Power hold, Thetis container model.
- **2026.12.5** — release note present in the tree (`RELEASE-2026.12.5.md`).

## Complete feature inventory

### VFO and slice flag

| Item | Where | Notes |
|---|---|---|
| Per-digit frequency toggle | `src/gui/widgets/VfoWidget.cpp/.h` (`FrequencyDigitsLabel`, `followWheelDigit`) | Click/wheel a digit to change its place value; the flag follows the resulting frequency |
| VFO mute fix and audio icon | `VfoWidget.cpp/.h` (`muteChanged`, `pc-on` / `pc-muted`), `MainWindow.cpp` | Flag mute reaches the slice; the audio-tab icon follows mute; listened flag uses the device mute |
| Flag audio seed | `MainWindow.cpp` (`setMuted`, `setAudioPan`, `setSsqlEnabled`, `setBinauralEnabled`, `setLocked`) | A slice that starts muted shows muted, so the first click unmutes |
| VFO lock banner | `MainWindow.cpp`, `VfoWidget.*` | Session-only lock, red banner, memory recall releases it |
| Hover / wheel behaviour | `VfoWidget.cpp` | Pointer follow and wheel-digit handling |

### CPU, GPU and system

| Item | Where | Notes |
|---|---|---|
| CPU usage tile | `src/gui/widgets/SystemTile.*`, `MainWindow::readProcessCpuPercent/readSystemCpuPercent` | Process or system CPU, smoothed |
| GPU usage | `src/gui/widgets/SystemTile.*` (`setGpuPercent`, `gpuRowText`), `MainWindow::readGpuPercent` | Windows GPU Engine counters, busiest engine for this process, hidden without data |
| Process CPU/GPU window | `src/gui/SystemUsageDialog.*` | Per-process list; Setup > General > Options button |
| Intel P-cores only | `src/core/platform/HybridCpu.*`, `GeneralOptionsPage.*` | Keeps Nereus and audio threads on P-cores |
| CPU row cycler | `MainWindow`, `SystemTile` | CPU/Core row source and warning colour |

### Anvelina Pro 3 DX open collector outputs (DX OUT 7–10)

| Item | Where | Notes |
|---|---|---|
| Anvelina DX Outputs group | `src/gui/setup/hardware/OcOutputsTab.cpp/.h` (`buildDxModeRow`, `buildDxGroup`, `applyDxVisibility`, `applyDxRunning`), `HardwarePage.cpp` (`setDxOutputsAvailable`) | Settings → Hardware Config → **OC Outputs**: **Anvelina DX outputs operation** buttons choose **Anvelina DX Outputs** (manual **DX OUT 7..10** checkboxes, name fields, **All on** / **All off**) or **Extended OC pins P8–P11** (rearranges the tab: P8–P11 columns/rows in HF/SWL matrices, TX Pin Action mapping, External PA, Live OC state). Shown only when the radio model is `HPSDRModel::ANVELINAPRO3`; manual group disabled with a note while stopped; remote gate (`radioHardwareVersion` 14). Mode key `hardware/<mac>/oc/dx/mode` (`dx`/`extended`). Group `0011` |
| DX output model / persistence | `src/core/AnvelinaDxOutputs.cpp/.h`, `src/models/RadioModel.cpp` (`ocDx` reload), `src/core/RadioConnection.h` (`setOcExtrasByte`, `setOcExtrasExtended`), `src/core/session/StationServer.cpp` | Per-radio state at `hardware/<mac>/oc/dx/out<7..10>/{enabled,label}` and `.../oc/dx/mode`; `wireByte()` masked with `kDxWireMask` (`0x1E`, bits 1..4) |
| Extended P8–P11 matrix pins | `src/core/OcMatrix.cpp/.h` (`kDxFirstPin`, `dxMaskFor`), `src/gui/setup/hardware/OcOutputsHfTab.cpp/.h` (`setAnvelinaDxPinsVisible`, `setCurrentOcExtras`), `OcOutputsSwlTab.cpp/.h`, `src/core/P2RadioConnection.cpp` (`composedOcExtrasByte`), `src/core/P1RadioConnection.cpp`, `src/models/RadioModel.cpp` (`bandOutputsExtras`) | Pins 7..10 = P8..P11 = DX OUT 7..10 run through the same per-band RX/TX matrix, TX pin actions and xPA flags as P1..P7; stored at `hardware/<mac>/oc/{rx,tx}/<band>/pin8..pin11`, `/actions/pin8..pin11/action`, `/extPa/{tx,rx}Pin8..pin11`; only on the Anvelina Pro 3 profile in extended mode. Groups `0009`/`0011` |
| Protocol 2 wire byte | `src/core/codec/P2CodecOrionMkII.cpp` (`buf[1397]`), `src/core/P2RadioConnection.cpp`, `src/core/codec/CodecContext.h` (`ocExtrasByte`, `kDxWireMask`) | Port 1027 high-priority C&C byte 1397: bit 1 = USEROUT7 … bit 4 = USEROUT10; bits 7:5 sent as 0; only for `ANVELINAPRO3`. Group `0009` |
| Protocol 1 wire byte | `src/core/codec/P1CodecAnvelinaPro3.cpp` (bank 17 C1) | Bank 17 carries the same mask on Anvelina Pro 3 (follows the P2 spec by analogy). Group `0009` |
| Tests | `tests/tst_anvelina_dx_outputs.cpp`, `tests/tst_oc_outputs_dx_group.cpp`, `tests/tst_p2_band_outputs_push.cpp`, `tests/tst_p1_codec_anvelina_pro3.cpp`, `tests/tst_remote_hl2_io.cpp` | Model, UI gating, wire byte, remote Core reload. Group `0012` |

**Credit:** the Anvelina Pro 3 extended open collector capability and the
*Specification: Open_Collector_Anvelina_DX for Thetis* (2026-05-21) were
designed and built by **Yury (EU2AV)** and **Aivars (Anvelina Pro 3)**.

### PureSignal WD5Y overlay additions

These are **WD5Y overlay host features**, not upstream Nereus/Thetis claims; the
underlying PureSignal engine remains Warren Pratt (NR0V)/WDSP and the Thetis
PureSignal control model remains Richard Samphire (MW0LGE)/Thetis contributors.

| Item | Where | Notes |
|---|---|---|
| Auto-Attenuate StayOn reset fix (r4) | `src/core/PureSignal.cpp` (`autoAttFreshAttempt`, StayOn case) | Keeps PSRunCal/PSEnabled alive while Auto-Attenuate owns a reset/ATT transaction or a fresh attempt awaits timer2, so WDSP acknowledges LRESET and TX ATT steps from 31 dB instead of stalling. Group `0009`. |
| Demand-mode low-power refinement and xPA trigger (r5) | `src/core/PureSignal.cpp` (`shouldRefineDemandLowFeedback`, `noteDemandExternalPaChanged`), `src/models/RadioModel.cpp`, `src/gui/PsForm.cpp` | Up to 8 bounded Single-Cal refinement passes when feedback <=128 at minimum TX ATT; xPA transitions arm a demand snapshot; visible 5 W/0 dB note, tooltip and manual guidance. Groups `0009`/`0015`. |
| Keep best IMD3 correction (r6) | `third_party/wdsp/src/calcc.c`/`ps3_abi.h` (in-memory snapshot ABI), `src/core/TxChannel.*`, `src/core/PureSignal.*`, `src/models/PureSignalSettings.*`, `src/gui/PsForm.*` | Optional session-scoped checkbox; stores the applied correction with the best measured two-tone IMD3 for the current band/TX ATT/xPA condition and restores it after a >2 dB worse calibration; safe local two-tone/MOX/feedback/solution gates; cleared on condition change; never changes saved files. Groups `0007`/`0009`/`0012`/`0013`/`0015`. |
| One-shot IMD3 Auto-tune (r7) | `src/core/PureSignal.cpp` (`disarmImd3AutoTuneAfterSweep`, completion/fail/cancel paths), `src/gui/PsForm.cpp`, `docs/manual/18-puresignal-diversity.md` | Checkbox label/tooltip/status notation (`one sweep; auto-unchecks`); a completed, failed/timeout or automatically canceled sweep unchecks the persisted preference and preserves the outcome status, so subsequent two-tone tests stay Manual until the operator checks it again; manual uncheck during a sweep still cancels and restores baseline. Groups `0009`/`0012`/`0014`/`0015`. |
| Auto-enable IMD3 measurements for Auto-tune (r8) | `src/core/PureSignal.cpp` (`ensureImd3MeasurementsShownForAutoTune`, preference/two-tone/start paths), `src/gui/PsForm.cpp`, `docs/manual/18-puresignal-diversity.md` | If IMD3 measurements/overlay are off when the bench starts or Auto-tune is armed during an active two-tone test, turns `show2ToneMeasurements` on before valid frames are needed and leaves it on to inspect the result; individual controls and all buttons follow the existing signal path. Groups `0009`/`0012`/`0014`/`0015`. |
| Panadapter Smooth trackbar / PTB (r8) | `src/gui/SpectrumOverlayPanel.h/.cpp` (`DisplayPanadapterSmoothing`, `kPanadapterSmoothingProfiles`), `src/gui/DisplayPillWiring.h/.cpp`, `src/gui/MainWindow.cpp` (`applySmoothing` hook), `docs/manual/10-customize.md` | Display pill FFT page trackbar with Off/Light/Medium/Smooth/Extra profiles; applies this pan's Spectrum Detector/Averaging/Avg Time plus station Fixed FFT Size/Window/FPS; Smooth = 32768 Hann Average Log Recursive 350 ms 30 FPS; seeds from current smoothing values and follows individual changes. Groups `0008`/`0012`/`0014`/`0015`. |
| Reliable Denkovi exit script (r8) | `src/gui/ScriptRunner.cpp/.h` (`m_stopRun`, 15 s wait, logs), `src/gui/MainWindow.cpp` (closeEvent early call), `tests/tst_script_runner.cpp` | Runs the configured stop script at the start of normal window close before audio/WDSP/radio teardown, once per app exit; the aboutToQuit fallback skips if already started; logs start/finish/timeout. Groups `0008`/`0012`/`0015`. |
| One-shot Auto-tune arm token hardening (r9) | `src/core/PureSignal.cpp` (`explicitly armed by operator check`, `consuming one-shot arm`, `onTwoToneActiveChangedForAutoTune`), `src/core/PureSignal.h`, `tests/tst_puresignal_coordinator.cpp` | Completion/failure/cancel clears persisted preference and explicit arm token; two-tone stop/start never recreates the token from a stale preference; fresh check arms exactly one sweep; logs arm/start/clear and honest completion-clearing outcome. Groups `0009`/`0012`/`0014`. |
| Keep-best across Single Cal forced 31 dB (r9) | `src/core/StepAttenuatorController.cpp/.h` (`operatorAttOnTxValue`, `isForced31TxAttActive`, pre-force memory/restore), `src/core/PureSignal.cpp` (Keep-best condition/gates), `tests/tst_step_att_tx_path.cpp`, `tests/tst_puresignal_coordinator.cpp` | Single Cal's PS-A-off forced 31 dB safety TX ATT no longer clears or evaluates Keep-best; PS-A re-engage restores the operator's prior TX ATT and persistence saves the operator value; after returning to the operator condition, a >2 dB worse clean two-tone calibration restores the stored best correction. Groups `0009`/`0012`/`0014`. |
| Late-bound IMD3 control sync (r10) | `src/gui/PsForm.cpp/.h` (`bindPureSignal`, `m_pureSignalWired`), `src/gui/applets/PureSignalApplet.cpp` (existing coordinator at construction), `src/gui/applets/TxApplet.cpp/.h` (`m_imd3ButtonConnection`, `syncImd3ButtonsFromCoordinator`), `tests/tst_psform.cpp`, `tests/tst_applet_ps_wiring.cpp` | PureSignal forms, TxApplet IMD3 buttons and PureSignal applet late-bind to `pureSignalCoordinatorReady` or pick up an already-ready coordinator and immediately mirror `show2ToneMeasurements`; Auto-tune's automatic IMD3 enable updates every checkbox/button along with the panadapter display. Groups `0006`/`0012`/`0015`. |
| Windows spectrum direct present and due-time waterfall (2027.01.02-wd5y) | `src/gui/SpectrumDirectPresent.cpp/.h`, `src/gui/SpectrumWidget.cpp/.h`, `src/gui/spectrum/WaterfallCatchUp.*`, `src/gui/spectrum/WaterfallTicker.*`, `src/gui/containers/WorkspaceSwitchCover.cpp`, `tests/tst_spectrum_direct_present.cpp`, `tests/tst_waterfall_catchup.cpp` | Upstream `1c16883f9` + `3749945b7` by J.J. Boyd (KG4VCF): Windows spectrum presents its own native window with spaced window refreshes; local waterfall rows glide from tick due time and slow frames up to 100 ms count toward catch-up. Groups `0008`/`0012`/`0015`. |
| P2 pre-connect primary receiver rate seed (2027.01.02-wd5y) | `src/core/P2RadioConnection.cpp/.h` (`m_pendingRxRateKhz`), `tests/tst_p2_ddc_mask_ownership.cpp` (`firstReceiverPacket`) | Upstream `eede013ff` by J.J. Boyd (KG4VCF): queued pre-connect sample rate is carried by the first CmdRx after primary DDC selection. Groups `0009`/`0012`. |
| Composite Windows meter stacks (2027.01.02-wd5y) | `src/gui/containers/ContainerContentHost.cpp`, `tests/tst_container_content_host_native.cpp` | Upstream `1dda102f3` by J.J. Boyd (KG4VCF): Windows GPU meter runs stay non-native so Qt composites the meter stack across dock/float/resize changes. Groups `0002`/`0012`. |

### Audio, EQ/CFC and TX behaviour

| Item | Where | Notes |
|---|---|---|
| RX EQ / STG buttons | `src/gui/applets/RxApplet.*`, `AudioToolsDialog.*` | Open the RX equalizer and audio-chain inspector for the applet's slice |
| TX stage badges | `TxApplet.*`, `TxChainSection.*` | LEV/EQ/CFC/COMP/ALC live pills and STG button |
| TX audio check | `TxApplet.*`, `RadioModel.*`, `TxKeyingSection.*` | TX/N button, banner, RX mute and restore |
| Power Hold | `src/core/PowerServo.*`, `RadioModel.*`, `TxApplet.*`, `AudioToolsDialog.*` | Slow post-chain trim holding RF Power; radio/WaveNode sensor choice |
| Audio guards | `AudioToolsDialog.*`, `AudioTools.*` | Temporary trims, reset, per-stage guard readings |
| EQ waveform overlay | `TxEqDialog.*`, `ParametricEqWidget.*` | Live time-domain display, floor, hold, saved display settings |
| Waveform toggle persistence | `RxEqDialog.*`, `TxEqDialog.*`, `TxCfcDialog.*` | **Show audio** checkbox restored from `Audio/RxEq/ShowAudio`, `Audio/TxEq/ShowAudio`, `cfc/showAudio` and saved on every toggle; waveform tap reads the post-EQ/post-CFC siphon |
| CFC waveform and follow | `TxCfcDialog.*` | Time-domain strip, spectrum, follow edges, `cfc/*` settings |
| Limit slider | `src/gui/widgets/LimitSlider.*`, `TxPowerSection.*` | Right-drag RF/tune power limit |
| Pulsed tune (P-TU) | `TxKeyingSection.*`, `TxApplet.*`, `RadioModel.*` | Protection-aware pulsed tune |
| 2-Tone / IMD3 | `TxApplet.*`, `PureSignalApplet.*` | IMD3 button and measurement overlay |
| Anvelina PureSignal / Rx Bypass | `RadioModel.*`, `src/core/AnvelinaDxOutputs.*` | BYPS feedback and Rx bypass on TX auto |

### PA Gain settings, Auto-Calibrate and power controls

| Item | Where | Notes |
|---|---|---|
| PA Gain by band tab | `src/gui/setup/PaSetupPages.cpp/.h` (`PaGainByBandPage`) | Profile New/Copy/Delete/Reset, per-band PA gain dB table, Max W ceiling, Use Max watt targets; patch group `0011` |
| Auto-Calibrate Sequence | `PaSetupPages.cpp` (`m_autoCalPanel`, `onAutoCalibrateToggled`, `startAutoCal`, `onAutoCalMeasureReady`, `onAutoCalWatchdog`, `applyAutoCalSuggestion`, `stopAutoCal`) | Dummy-load confirm, band, power source (`Anvelina FWD (radio)` or `WaveNode PWR1..4` over `Zjjg` `fwdpwr/refpwr`), key limit, tolerance, target watts, PA Gain dB, mode, key-time countdown, Measure/TUNE/Apply/Clear/PA Bnd Ln; watchdog unkeys at 100 W / target+10 W / key-limit timeout; patch group `0011` |
| PA Band Linearization popup | `PaSetupPages.cpp` (`openLinearizationPopup`, `selectLinearPoint`, `refreshLinearPointButtons`, `applyAutoCalGain`) | Base Gain (Max W) plus nine trim-point buttons showing percent and wattage (`% (% W)` — the wattage pointers), per-point dB trim spins, TUNE/Measure/Apply/Clear; patch group `0011` |
| RF Power and Tune Power during calibration | `PaSetupPages.cpp` (`selectLinearPoint`) → `TransmitModel::setPower`, `setTunePowerForBand`, `setTuneDrivePowerSource`, `setPowerLimit(100)`, `setTunePowerLimit(100)`, `refreshDrivePower` | Selecting a wattage point sets the RF Power or Tune Power trackbar/PTB to the point percentage, then restores the drive after measuring |
| Per-band watt targets | `PaSetupPages.cpp` (`refreshAdjustTargets`) | Nine trim points as a percentage of Max W (or Use Max ceiling); Auto-Cal target capped at 100 W; patch group `0011` |
| On-air gating | `PaSetupPages.cpp` (`applyOnAirState`, `refreshOnAirBand`, `applyCeilingEditOnAir`, `applyPaGates`) | PA profiles/bands follow the transmitting band and lock while keyed; watt-meter points kept available |
| Calibration controller | `src/core/CalibrationController.cpp/.h` | Loaded guard and WD5Y calibration state; patch group `0009` |
| RF Power / Tune Power rows | `src/gui/applets/TxPowerSection.cpp/.h`, `TxApplet.cpp/.h`, `src/gui/widgets/LimitSlider.cpp/.h` | WD5Y LimitSlider right-drag power limit on RF Power and Tune Power, power hold target in the row's units; patch groups `0006` and `0015` |
| Watt Meter tab | `PaSetupPages.cpp` (`PaWattMeterPage`) | Show PA values, reset peak/min, PA readout table and calibrated watt points; patch group `0011` |

### Text and text box items (2026-12-19)

| Item | Where | Notes |
|---|---|---|
| WaveNode text / text box catalog | `src/gui/applets/WaveNodeItemsDialog.cpp/.h` (`Kind::TextRow`, `Kind::TextBox`, `setTextOverlayBox`, `textOverlayHasBox`) | **Text** creates a plain `TEXTOVERLAY` label (background box off); **Text box** creates one with a filled background box. Both can bind `%Zjjg.<value>%` from the data-value list. Group `0003`. |
| WaveNode text / box editor | `src/gui/applets/WaveNodeItemsDialog.cpp` (`m_editButton` / `waveNodeItemsEdit`, `onEdit`, double-click current item), `src/gui/applets/WaveNodeApplet.cpp/.h` (`editFaceEntryText`, `editTextEntry`, `updateFaceEntry`, `waveNodeTextEdit`, `waveNodeTextBoxCheck`, `waveNodeTextColour`, `waveNodeTextBoxColour`) | Edit text (both lines), font size, text colour, **Show background box** and box colour for `TEXTOVERLAY`; edit label/font size/text colour for `TEXT` readouts; edit colour for `SOLID` background panels. Applied through the existing face record/overrides; Arrange right-click also has **Edit text / box…**. Group `0003`. |
| Container text / text box add | `src/gui/containers/ContainerSettingsDialog.cpp/.h` (`onAddItem` Indicators menu **Text** / **Text box**, `addNewItem(typeTag, styleOverlay, textBox)`) | Creates a visible `TEXTOVERLAY` label with the background box hidden or shown; a new item starts as **Text** and is editable in the properties panel. Existing **Text Readout** (`TEXT`) and **Text Overlay** remain. Group `0002`. |
| Container quick edit / delete | `src/gui/containers/ContainerContentHost.cpp` (`addEntryActions` **Edit text / box…**) and Container Settings **Remove object** | Right-click a text, text box or background panel item to open Container Settings on that entry; Remove object/Delete deletes it. Group `0002`. |

### PA voltage/current display smoothing (2026-12-18; per-window 2026-12-21)

| Item | Where | Notes |
|---|---|---|
| Native PA display smoother | `src/gui/widgets/PaReadingSmoother.h`, `src/gui/widgets/PaRowDisplay.h` | 250 ms time-weighted exponential filter and 10 Hz paint pacing for the status-bar PA tile only; first sample and >50 ms gaps (RX status rate, key/unkey) snap to the true reading; steady input has no offset; resets on connection, radio and calibration changes; paints the latest sample after a burst. Group `0015` |
| Raw model telemetry | `src/models/RadioModel.cpp/.h` (`paReadings`, `handlePaTelemetry`) | PA drain voltage/current stay raw for Core telemetry, logs, calibration and protection; the old core-wide `src/core/PaReadingSmoother.h` smoother was removed in 2026.12.21. Group `0009` |
| Paced status-bar PA tile | `src/gui/MainWindow.cpp` (`buildStatusBar`, `PaRowDisplay`) | SystemTile PA row paints immediately on the first change, then at most 10 Hz while keyed telemetry is dense, so 1-decimal volts and 2-decimal amps text stays readable. Group `0008` |
| Smoothing tests | `tests/tst_pa_reading_smoother.cpp`, `tests/CMakeLists.txt` | First-sample exactness, 250 ms response, sparse-gap snap, reset, `PaRowDisplay` pacing/source changes and raw `RadioModel` telemetry. Group `0012` |

### WaveNode

| Item | Where | Notes |
|---|---|---|
| Native panel | `src/gui/applets/WaveNodeApplet.*` | Cross-needle Amp-In/Amp-Out, SWR/protect, Amp band, temps, buttons |
| Round meter item | `src/gui/meters/WaveNodeRoundMeterItem.*` | Native cross-needle dial item |
| Readout item | `src/gui/meters/WaveNodeReadoutItem.*` | Movable FWD/REF/SWR numeric block |
| Output Spectrum | `src/gui/instruments/HelperContent.*` (`helper.wavenode_spectrum`) | WNFS fast-sample spectrum, `9390`, Shdr/IMD3 |
| USB reader | `src/wavenode/*` (`WaveNodeUsb.*`, `main.cpp`) | Direct WN-2 USB, status packets, fast frames, own panel |
| MMIO bridge | `HelperApps.*`, `Zjjg` endpoint | `fwdpwr1..4`, `refpwr1..4`, `swr1..4`, `tempC/F1..2` |
| Faces and layout | `Helpers/WaveNodeFace`, `Helpers/WaveNodePanel`, `Container Files/WaveNode-*.dat` | Classic/Modern face, saved item layout |
| Controls | `WaveNodeApplet.*`, `HfAutoControls`-style strip | Output Spectrum, Hold, PK/AVG, SWR Protect, Reset, amp buttons |
| SWR Protect test | `WaveNodeSwrTest.h`, `WaveNodeApplet.cpp`, `ContainerSettingsDialog.*`, `ContainerWidget.cpp`, `MmioEndpoint.*`, `ExternalVariableEngine.*` | **Test SWR Protect** / **Reset SWR Test** in the right-click menus and the right-click Container Settings window, never on the face. Forces SWR just above the reported limit and shows `SWR TRIPPED` only while SWR Protect is on; Reset restores live readings and pulses `SWRRESET` (the face SWR Reset also clears it). Patch groups `0002`/`0003`/`0009`. |
| Anvelina Exciter TX protect | `ContainerSettingsDialog.*`, `RadioModel.*`, `MoxController.*` | WaveNode settings checkboxes **Anvelina Exciter TX protect** and **Anvelina TUNE bypasses WaveNode SWR protect** (persisted as `Helpers/WaveNodeAnvelinaTxProtect`, `Helpers/WaveNodeAnvelinaTuneBypass`). While the connected Anvelina Pro 3 and `Zjjg` `swrtrip`/`swrstate` = `SWR TRIPPED`, the exciter is blocked from PTT, MOX and RF output (`MoxController::setWaveNodeExciterBlocked`). With TUNE bypass on, entering/staying in Anvelina TUNE lifts the block so the antenna tuner gets RF; ending TUNE re-applies it if the trip remains. Patch groups `0002`/`0009`. |
| Per-item fit / Arrange | `TextOverlayItem.*`, `WaveNodeApplet.cpp` | WaveNode face text rows opt into `TextOverlayItem::setFitTextToItem`, so the selected line is scaled to the item's own rectangle (single line, centred) instead of the shared canvas width. **Arrange items** (right-click) then moves and resizes buttons, text and background panels independently: drag an item to move it, drag its lower-right corner to resize. A wider pallet no longer grows text past its row. Runtime only (the flag is re-set each face rebuild); every other container keeps Thetis's canvas-width scaling. Patch groups `0003`/`0010`. |
| Add / edit / delete WaveNode text and items | `WaveNodeItemsDialog.*`, `WaveNodeApplet.*`, `ContainerWidget.*`, `ContainerManager.cpp` | Right-click the WaveNode face or the WaveNode container → **Add, edit or delete items…** opens the WaveNode items window. Add from the item catalog: **Text**, **Text box**, **Reading (FWD / SWR / REF)**, **Round meter (SWR / power)**, **Button** (MOX, Tune, Monitor, 2Tone, PureSignal, ANF, SNB, MNF, Peak, CTUN, VAX 1, VAX 2, Mute, Binaural, Duplex), **Spacer**, **Background panel**. Select an item under **Items on this face** and use **Edit text / box…** (or double-click) to edit text, font size, colours and box on/off; **Delete selected item** deletes it. The right-hand list shows the WaveNode data source values (`Zjjg`: `fwdpwr1..4`, `refpwr1..4`, `swr1..4`, averages, `tempC/F1..2`, `dcvolts`, `dcamps`, `band`, `swrstate`, `swrprotectstate`, `swrprotect`, `swrtrip`, `swrlimit`, plus every value the helper reports with its live reading). A text/text box becomes `%Zjjg.<value>%`; a reading or round meter binds `fwdpwrN`/`refpwrN`/`swrN` for the sensor of the chosen value. The bottom list shows the items on the face with **Edit text / box…** and **Delete selected item** (also **Edit text / box…** / **Delete selected item** in the Arrange right-click menu). Added items are saved with the face in the workspace `waveNodeFace` extension and selected in Arrange mode. Deleting a numeric readout sets the hidden face option `readoutsDismissed` so rebuild does not re-add it. Patch groups `0002`/`0003`. |

### HF-Auto

| Item | Where | Notes |
|---|---|---|
| Native panel | `src/gui/applets/HfAutoApplet.*` | Palstar face, AUTO/ANT/F, C/L/IMP, status |
| Control strip | `src/gui/containers/HfAutoControls.*` | Auto/Man/Byp, A1–A3/DL, TF, Fine, C/L, +/−, Store, Hold |
| MMIO bridge | `src/gui/HfAutoMmio.*` | UDP JSON command port 12052; `QxG4` readings |
| Frequency follow | `HfAutoApplet.*`, `MainWindow.*` | TX frequency and Tuner Follow, startup seed, Manual holds TF off |
| Helper | `HelperApps.*`, `HF-Auto MMIO`, `HF-Auto Controller` | Frontend supervises the controller; CAT 13013 owned by helper |
| Face and persistence | `Helpers/HfAutoFace`, `Container Files/Palstar_HF-Auto.dat` | Saved face and follow setting |

### Containers, layout and chrome

| Item | Where | Notes |
|---|---|---|
| Edge-strip workspace | `src/gui/containers/EdgeDockStrip.*` | Top/middle/bottom/left/right strips, divider handles |
| Divider lock | `EdgeDockStrip.*`, `ContainerManager.*` | Lock strip dividers |
| Container locks | `ContainerManager.*`, `ContainerWidget.*`, `MainWindow.*` | Lock all containers, all items, or both |
| Minimum Set/Reset | `ContainerSettingsDialog.*`, `ContainerManager.*` | Orientation-aware guarded minimum, persisted |
| Width anchor (fixed) | `ContainerWidget.*`, `ContainerManager.*`, `ContainerSettingsDialog.*`, `GroupContainerHost.cpp` | WD5Y: a Top/Bottom strip pallet or a **horizontal group pallet such as Main Panel 2** keeps a fixed width while the other pallets flex. Set from the container menu's **Anchor width (fixed)** or the same checkbox in Container Settings; saved as config `anchorWidthPx`. For Main Panel 2 and other horizontal groups: right-click the group pallet → **Anchor widths of all pallets** / **Release all pallet anchors**, or the same two actions on any child pallet. Patch group `0002`. |
| Main-panel pallets | `ContainerManager.*`, `HelperContent.*` | Pallet arrangement, stable helper pane sizes |
| Group fill / child widths | `ContainerManager.*` | Horizontal/vertical fill and persisted extents |
| Memories | `FrequencyMemoryStore.*`, `MainWindow.*` | Frequency memories menu and store |
| Station 24-bit badge | `StationBlock.*`, `MainWindow.*`, `RadioModel.*` | Anvelina PRO3 HwRev bit, saved/discovered fallback |
| Splash and notices | `StartupSplash.*`, `AboutDialog.*`, packaging notices | Faster splash, licence/third-party notices |
| DSP/NNR tags | `RxDashboard.*` | DSP load readback and NNR premium tag |

### Startup, radio and helpers

| Item | Where | Notes |
|---|---|---|
| Anvelina wire facts | `RadioModel.*` | P2 hardware revision, MAC, saved/discovered adoption |
| Startup quiet | `GuiConnectionController.*` | Connections hidden during startup retries |
| Auto-connect retry | `MainWindow.*` | 3 s × 60 s retry for a booting radio |
| Start/exit scripts | `ScriptRunner.*`, `StationHelperOptions.*`, `main.cpp` | Denkovi relay start/stop, power-on delay, bundled JRE/scripts |
| Helper supervision | `HelperApps.*` | Seed/install, MMIO endpoint wiring, start/stop, fault reporting |
| SDR Scripts | `packaging`/deploy `SDR Scripts` | `nereus-start.bat`, `nereus-stop.bat`, Denkovi jar + JRE |
| thetis-dat-bridge | deploy root | Thetis `.dat` envelope decoding |

### Other carried WD5Y items

- TX/RX EQ follow-filter snapshots and live floor.
- CFC compression scale and live waveform; manual range persistence.
- PureSignal compact panel, settings button and IMD overlay.
- Rotor PstRotator UDP aiming and editable serial path.
- Waterfall colour-map row cache.
- Custom-bar scale label size and QRZ collapsed-card persistence.
- Thetis container import/export and the native helper face model.
- MSI/deploy tree, desktop/Start-menu shortcuts, firewall rule, docs staging.

## Overlay map

Every item above is carried by one of the groups in `GROUPS.md`:

- `0001` version, packaging, docs, licences
- `0002` containers, strips, workspace, locks, minimums
- `0003` WaveNode
- `0004` HF-Auto
- `0005` helpers, scripts, station options
- `0006` RX/TX applets and stage badges
- `0007` audio, EQ/CFC, Power Hold, guards, DSP
- `0008` main window, VFO, station/status chrome
- `0009` models, radio, core
- `0010` meters, presets, WaveNode items
- `0011` setup pages and dialogs
- `0012` tests
- `0013` third-party payloads
- `0014` architecture/handoff docs
- `0015` remaining GUI and root assets

## Protected WD5Y markers

Do not remove or reword these while syncing upstream:

- Comments containing `WD5Y`, `WD5Y overlay`, or `2026.12.x-wd5y`.
- PureSignal WD5Y overlay additions: the persisted `KeepBestImd3Correction`
  setting; the in-memory snapshot ABI names `CapturePSCorrectionSnapshot`,
  `RestorePSCorrectionSnapshot`, `GetPSCorrectionSnapshotAvailable` and
  `ClearPSCorrectionSnapshot`; the PureSignal bench controls
  `chkPSKeepBestImd3` / `lblPSBestCorrectionStatus`; the r7 one-shot Auto-tune
  names `disarmImd3AutoTuneAfterSweep`, `m_autoTuneAutoDisarming` and the
  `one sweep; auto-unchecks` checkbox/status notation; the r8 names
  `ensureImd3MeasurementsShownForAutoTune`, `DisplayPanadapterSmoothing`,
  `kPanadapterSmoothingProfiles`, `smoothingRequested`, `applySmoothing`,
  `m_stopRun`, `tst_script_runner`, the r9 names `operatorAttOnTxValue`,
  `isForced31TxAttActive`, `m_preForce31TxAttValid`, the explicit arm-token
  log/status phrases, the r10 late-binding names `bindPureSignal`,
  `m_pureSignalWired`, `syncImd3ButtonsFromCoordinator`,
  `m_imd3ButtonConnection`, `lateBoundCoordinatorSyncsImd3CheckboxAfterConstruction`,
  `imd3ButtonsFollowCoordinatorWhenLateBoundOrConstructedAfterReady`, the
  2027.01.02-wd5y names `SpectrumDirectPresent`, `WindowRefreshGovernor`,
  `presentSpectrumDirectly`, `kTickerRowHoldMs`, `kSlowFrameMs`,
  `m_pendingRxRateKhz`, `firstReceiverPacket`, `windowsMeterStackResizes`,
  and the r4/r5/r6/r7/r8/r9/r10 and 2027.01.02-wd5y release notes and their
  `overlay/verify.ps1` checks. A future sync must carry these forward, not
  replace them with stock upstream code.
- `Helpers/*` settings keys and helper endpoint GUIDs.
- `Zjjg` (WaveNode) and `QxG4` (HF-Auto) four-character MMIO endpoints.
- `Helpers/WaveNodeFace`, `Helpers/HfAutoFace`, `Helpers/WaveNodePanel`,
  `Helpers/HfAutoFollow`.
- `Container Files/*.dat`, `SDR Scripts`, `WaveNodeUsb`, `HF-Auto MMIO`,
  `HF-Auto Controller`, `thetis-dat-bridge.exe`.
- The MSI docs staging in `packaging/windows/build-msi.ps1`.
- **PA Gain settings (group 0011):** `PaGainByBandPage`, `m_autoCalPanel`,
  `m_autoCalTuneButton`, `m_autoCalTargetWatts`, `onAutoCalWatchdog`,
  `openLinearizationPopup`, `refreshAdjustTargets`, `m_linearPointButtons`,
  `selectLinearPoint`, `applyAutoCalGain`, `PaAutoCal/PowerSource`,
  `PaAutoCal/KeyLimitSec`, `PaAutoCal/Tolerance`, and the Watt Meter page's
  PA values controls.
- **Calibration controller (group 0009):** `CalibrationController` loaded
  guard.
- **Power rows (groups 0006/0015):** `LimitSlider` wiring on RF Power and Tune
  Power, `setTunePowerForBand`, and the calibration drive switching.
- **WaveNode SWR Protect test (groups 0002/0003/0009):**
  `WaveNodeSwrTest` (`active`, `protectEnabled`, `statusText`, `start`,
  `reset`), `WaveNodeSwrTest.h`, `containerWaveNodeSwrTest`,
  `containerWaveNodeSwrTestStatus`, `m_waveNodeSwrTest`,
  `refreshWaveNodeSwrTest`, the **Test SWR Protect** / **Reset SWR Test**
  settings and right-click actions, `SWR TRIPPED` only while SWR Protect is
  enabled, and the `SWRRESET` reset handling. The test must stay in the
  right-click menus/settings window and never become a face item.
  Support in `MmioEndpoint` (`setLocalOverride`, `clearLocalOverride`,
  `clearLocalOverrides`, `hasLocalOverrides`, `m_localOverrides`) and
  `ExternalVariableEngine` (`notifyDataReceived`, `outboundQueued`) is also
  protected: the helper's live readings keep updating underneath and Reset
  restores them without restarting the helper.
- **Anvelina Exciter TX protect (groups 0002/0009):**
  `Helpers/WaveNodeAnvelinaTxProtect` (default off),
  `Helpers/WaveNodeAnvelinaTuneBypass` (default on),
  `containerWaveNodeExciterTxProtect`, `containerWaveNodeExciterTuneBypass`,
  `containerWaveNodeExciterNote`, `m_waveNodeExciterTxProtect`,
  `m_waveNodeExciterTuneBypass`, `updateWaveNodeExciterProtect`,
  `waveNodeSwrProtectEngaged`, `m_waveNodeTuneEntry`,
  `m_waveNodeExciterBlockActive`, `setWaveNodeExciterBlocked`,
  `isWaveNodeExciterBlocked`, `m_waveNodeExciterBlocked`,
  `m_waveNodeExciterReason`, and the Anvelina Pro 3-only `Zjjg`
  `swrtrip`/`swrstate` interlock. The TUNE bypass is required because the
  antenna tuner needs RF; do not remove the bypass from `RadioModel::setTune` /
  `completeTuneOff`.
- **Per-item fit / Arrange (groups 0003/0010):**
  `TextOverlayItem::setFitTextToItem`, `TextOverlayItem::fitTextToItem`,
  `m_fitTextToItem`, `fitSwapFont`, the fit branch in `paintSwap`, and the
  WaveNode face enabling `setFitTextToItem(true)` on every `TEXTOVERLAY` item
  in `WaveNodeApplet::rebuild`. Arrange mode (`MeterWidget` corner resize /
  `legacyGeometryEdited`) must keep resizing buttons, text and background
  panels independently; widening the pallet must not enlarge text past its
  row. Do not remove the fit opt-in or the Arrange corner grip.
- **WaveNode add / delete items (groups 0002/0003):**
  `WaveNodeItemsDialog`, `WaveNodeItemsDialog.h/.cpp` (group `0003`),
  `WaveNodeApplet::faceEntries`, `WaveNodeApplet::addFaceEntry`,
  `WaveNodeApplet::removeFaceEntry`, `WaveNodeApplet::showItemsDialog`,
  `isFacePrefsEntry`, `readoutsDismissed`, `markReadoutsDismissed`,
  `WAVENODEFACE`, the **Add or delete items…** and **Delete selected item**
  right-click actions, `waveNodeItemsRequested` (`ContainerWidget.*`,
  `ContainerManager.cpp`, group `0002`), the dialog widgets
  (`waveNodeItemsCatalog`, `waveNodeItemsMmio`, `waveNodeItemsCurrent`,
  `waveNodeItemsAdd`, `waveNodeItemsDelete`, `waveNodeItemsButtonChoice`) and
  the **Text row** / **Reading** / **Round meter** / **Button** / **Spacer** /
  **Background panel** catalog. Added items must stay bound to the `Zjjg`
  values the same way the shipped face is (`fwdpwrN`, `refpwrN`, `swrN` in
  the entry context; `%Zjjg.<value>%` for text rows). Deleting a readout must
  keep it deleted across rebuilds (`WAVENODEFACE` option entry).
- **WaveNode temperature item placement (group 0003):**
  `isWaveNodeTempName`, `temperatureCelsiusTwin`, `temperatureTwinName`,
  `temperatureItemPlaced`, `waveNodeTempPlaced`, and the
  `WaveNodeApplet::rebuild` pairing of `Temp 1/2 C/F` and
  `Overlay Temp 1/2 C/F`: the two unit copies share one rectangle (position
  and size), so the selected unit is drawn and the other stays hidden. A
  temperature readout or caption moved or resized in Arrange
  (`legacyGeometryEdited`) marks itself and its C/F twin and copies the
  rectangle to the twin, so switching the temperature unit lands on the same
  place and size. Never restore the old unconditional `unitRects` overwrite
  that sent a placed Fahrenheit item back to the Celsius position.
- **RX / TX audio stage guards (groups 0006/0007):**
  `StageGuard` (`step`, `adoptTrimDb`, `reset`), `TxChannel::pollStageGuards`,
  `applyStageGuardTrim`, `stageGuardMeter`, `stageGuardTrimDb`,
  `stageGuardHot`, `setStageGuardTestTrim`, `resetStageGuards`,
  `txStageGuardEnabled`, `txStageGuardCeiling`, `m_stageGuardTrimDb`,
  `m_eqGuardTrimDb` / `m_cfcGuardTrimDb` / `m_compGuardTrimDb`, the
  `tx/stageGuard/<stage>/{enabled,ceilingDb}` and `rx/stageGuard/...` /
  `rx/audioGuard` keys; `RxApplet::pollRxEqMeters` (`m_rxEqGuard`,
  `m_rxPanelGuard`, `refreshRxEqBadges`, `m_rxGuardBadge`, `m_rxEqMeterTimer`),
  `RxChannel::setEqPreampTrimDb`, `RadioModel::setRxPanelGuardTrimDb`,
  `AudioEngine::setSliceGuardGain` (`m_sliceGuardGain`), and the Audio Chain
  dialog's Stage guards group (`buildStageGuardGroup`,
  `refreshStageGuardGroup`). `pollRxEqMeters` must keep polling while the RX
  applet is hidden by an applet tab or hidden container (check
  `m_rxEqBadgeRow->isHidden()`, never `isVisible()`); TX guards run from
  `TxApplet::pollTxStageBadges` with no visibility check. The RX panel guard
  defaults on, the other stage guards default off; ALC and the leveler are
  never guarded. `tests/CMakeLists.txt` registers `tst_stage_guard` once
  (`CORE_ONLY`).
- **Width anchor (group 0002):** `ContainerWidget::setAnchorWidthPx`,
  `ContainerWidget::setWidthAnchored`, `ContainerWidget::applyWidthSizing`,
  `ContainerWidget::isWidthAnchorAvailable`,
  `ContainerWidget::isWidthAnchorInEffect`,
  `ContainerWidget::setWidthAnchorAlongGroup`, `m_anchorWidthPx`,
  `m_widthAnchorAlongGroup`, the **Anchor width (fixed)** container-menu
  action, `widthAnchorRequested`, the `anchorWidthPx` workspace config key,
  `m_anchorWidthCheck` / `containerAnchorWidth` in Container Settings,
  `groupWidthAnchorRequested`, `setGroupWidthAnchored`, the group menu's
  **Anchor widths of all pallets** / **Release all pallet anchors** and the
  `GroupContainerHost` anchored-child layout (`isAnchoredChild`,
  `anchoredWidth`). An anchored Top/Bottom strip pallet or horizontal group
  pallet (Main Panel 2 and the like) keeps min = max so its splitter holds
  its width and the other pallets take up the change. Do not drop the anchor
  on reconcile or replace it with a plain minimum width; still keep
  `anchorWidthPx` in `saveState` and the Container Settings draft; other
  containers must stay flexible.

## Updating from J.J. Boyd

1. Create a copy/worktree of this tree (never merge into the frozen base).
2. Merge the new upstream, keeping every marker above.
3. Build and verify the panels, audio, helpers and Anvelina connection.
4. Re-export the overlay against the new upstream anchor with
   `overlay/export.ps1`.
5. Apply the new series to a clean upstream checkout to prove it reconstructs
   the WD5Y tree.
