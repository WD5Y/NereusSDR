# WD5Y Nereus overlay - 2027.01.01-wd5y-r10

This folder is the complete **WD5Y Nereus overlay**: the WD5Y delta organised
as an ordered patch series against a clean upstream NereusSDR checkout. It is
the WD5Y 2027.01.01-wd5y-r10 tree (stock-Thetis PureSignal Auto-Attenuate
feedback target on every model with the Anvelina offset kept as an opt-in
override, PureSignal AmpView failed-calculation display publication and
Fit PASS/FAIL flag, opt-in PS-A demand mode with key-down re-arm fix,
PureSignal applet Auto-ATT/TX ATT readout with safe TX ATT refresh and IMD3
startup-off consistency,
receive-only RX Noise Floor mode with persisted per-band adaptive floors,
Signal / Max Bin alignment and NFL RX ATT tracking with all S-meter sources
aligned to the panadapter noise floor on top of the 2026.12.29-wd5y hybrid):
the immutable 2026.12.26-wd5y base (stable
2026.12.24-wd5y codebase with official WDSP 2.2.0, PureSignal 3.0
fine-tuning, manual/auto Auto-tune IMD3 and the 2026-12-26 PureSignal
updates), the verified Thetis v2.10.4 dev19/dev20 updates and dev21/dev22
hybrid review (Richard Samphire MW0LGE / Thetis contributors), and the
reviewed upstream main/branch updates (J.J. Boyd KG4VCF / Nereus contributors
and named upstream authors). The old WD5Y PA Gain page and all installed
settings remain unchanged. See `RELEASE-2027.01.01-wd5y-r10.md`,
`RELEASE-2027.01.01-wd5y-r9.md`,
`RELEASE-2027.01.01-wd5y-r8.md`,
`RELEASE-2027.01.01-wd5y-r7.md`,
`RELEASE-2027.01.01-wd5y-r6.md`,
`RELEASE-2027.01.01-wd5y-r5.md`,
`RELEASE-2027.01.01-wd5y-r4.md`,
`RELEASE-2027.01.01-wd5y-r3.md`,
`RELEASE-2027.01.01-wd5y-r2.md`,
`RELEASE-2027.01.01-wd5y-r1.md`,
`RELEASE-2027.01.01-wd5y.md`,
`RELEASE-2026.12.29-wd5y-r11.md`,
`RELEASE-2026.12.29-wd5y-r10.md`,
`RELEASE-2026.12.29-wd5y-r9.md`,
`RELEASE-2026.12.29-wd5y-r8.md`, `RELEASE-2026.12.29-wd5y-r7.md` and
`RELEASE-2026.12.29-wd5y.md`; earlier
notes remain `RELEASE-2026.12.27-wd5y-r3.md`, `RELEASE-2026.12.27-wd5y-r2.md`,
`RELEASE-2026.12.27-wd5y.md`, and 2026.12.26 remains preserved at
`wd5y-2026.12.26` and in `RELEASE-2026.12.26-wd5y.md`.
Split into feature groups so it can be replayed onto a future upstream pull.
See `GROUPS.md`, `INVENTORY.md` and `UPSTREAM-PR.md`.

## Terms

- **WD5Y Nereus overlay** — the whole WD5Y delta on top of upstream NereusSDR.
- **Overlay base** — the upstream commit the overlay applies to (`9cf603d51`).
  The 2026.12.20 tree carries upstream `main` at `49005f8ae` (2026.12.2,
  2026-12-19) merged on top of the 2026.12.17 upstream merges (`main`
  `933f7c3ae`, `codex/bench-20261213-spots-roundtable` `be22dc056`) folded
  into the WD5Y tree.
- **Overlay group** — one patch in the series (a feature area).
- **Overlay tree** — the WD5Y tree produced by applying the overlay.

## Provenance

| Item | Value |
|---|---|
| Upstream anchor (overlay base) | `9cf603d51` (boydsoftprez/NereusSDR) |
| Upstream merged in 2026.12.17 | `main` `933f7c3ae`, `codex/bench-20261213-spots-roundtable` `be22dc056` |
| Upstream merged in 2026.12.19 (upstream 2026.12.2) | `main` `49005f8ae` (RADE Auto/FreeDV RADE 2.5 refresh, Roundtable chat read/clear, dock Fit to dock/tabbed applets, Blank Canvas placement fixes, Andromeda/TCI fixes) |
| WD5Y source | `wd5y/2026.12.14` (`2d3556d01`) + 2026.12.17 merges + 2026.12.19 upstream merge + 2026-12-18 PA reading smoothing + 2026-12-19 text/box items |
| Re-versioned tree | `wd5y/2026.12.20` (`2026.12.20-wd5y`) |
| Current tree (2027.01.01-wd5y-r10) | `wd5y/2027.01.01` (`2027.01.01-wd5y-r10`): 2027-01-01 hybrid sync with the WD5Y panadapter restored (level-scale port reverted), remote pan redraw, Roundtable band grouping, NFL RX ATT tracking with every S-meter source aligned to the displayed panadapter noise floor, the PureSignal Auto-Attenuate StayOn reset-pipeline fix, demand-mode low-feedback refinement with xPA-change re-arm plus the low-power note, condition-scoped keep-best-IMD3 correction in memory with Single Cal forced-31 preservation/restore, one-shot IMD3 Auto-tune with explicit arm-token hardening that auto-unchecks after completion/failure/cancel and auto-enables IMD3 measurements for the bench, late-bound IMD3 checkbox/button sync for forms and applets built before or after coordinator ready, a Display-pill FFT-tab panadapter Smoothing trackbar, and Denkovi exit-script launch before shutdown teardown, on the immutable 2026.12.26-wd5y base; preserves old WD5Y PA Gain page and all earlier tags/releases intact |
| Published base (2026.12.26) | `wd5y/2026.12.26` (`2026.12.26-wd5y`): maintenance update on the stable 2026.12.24-wd5y baseline (PureSignal Auto-tune fresh-calibration/recovery fix, yellow adjusted-item highlight, Save tuning action); keeps old WD5Y PA Gain page, `wd5y-2026.12.25`, `wd5y-2026.12.24`, `wd5y-2026.12.21`, `wd5y-2026.12.20` and earlier tags/releases intact |
| Published tree (2026.12.24) | `wd5y/2026.12.24` (`2026.12.24-wd5y`): PureSignal 3.0 fine-tuning and manual/auto Auto-tune IMD3 on top of 2026.12.21; published tag/branch/release kept intact |
| WDSP upgraded in 2026.12.20 | Official WDSP 2.2.0 (release 2026-12-15, version 220) with the retained Nereus/WD5Y extensions; 2026.12.21 integrates the remaining PR #916 WDSP 2.2.0 product features and verification |
| Post-2026.12.20 WD5Y overlay addition | **Signal / Max Bin** fifth S-meter mode (linear, peak-responding in-filter channel-power + Max Bin hybrid, true -73 dBm S9 reference, S9 = -73 dBm), carried by overlay groups `0001`, `0008`, `0009`, `0010`, `0012`, `0015` |
| Post-2026.12.21 WD5Y overlay addition | **PureSignal 3.0 fine-tuning (WDSP 2.2.0 optional calcc controls)** plus the opt-in 0-20 dB feedback-target offset (**Override feedback target**; stock 0 dB default on every model since r8, preserving Yurij/EU2AV's Anvelina Pro 3 experiments as the optional shifted-target mode), carried by overlay groups `0007`, `0009`, `0012`, `0013`, `0014`, `0015` |
| Post-2026.12.21 WD5Y overlay addition | **Manual/auto Auto-tune IMD3 (two-tone bench)** with persisted `imd3AutoTuneEnabled`, Manual safe default, local two-tone/MOX/valid-frame gating, bounded candidate sweep, baseline restore on cancel/failure, best-candidate recalibration, carried by overlay groups `0001`, `0009`, `0012`, `0014`, `0015` |
| Patch series | `overlay/patches/0001…0015` |
| Verification | all patches apply to `9cf603d51`; the resulting code tree matches the WD5Y tree (the `overlay/` documentation folder is the series itself and is not part of the delta) |

No WD5Y feature is removed or rewritten by this organisation. The patches are
a byte-for-byte split of the existing delta; applying all of them reconstructs
the WD5Y tree exactly.

The post-2026.12.20 WD5Y overlay feature **Signal / Max Bin** is included in
the series as well: the S-meter right-click menu and VFO-flag S-meter menu
gain the fifth RX mode (`SMeterWidget`, `SpectrumWidget::hybridDbmInPassband`,
`MeterPoller`, `SliceMeterPump`, `MainWindow`, `VfoWidget`,
`SMeterDialContent` and tests, including `tests/tst_smeter_signal_maxbin.cpp`).
It is a WD5Y-original hybrid: Max Bin's exact low noise floor is kept; a
signal in the active filter width reads true in-filter channel power (noise
PSD estimated from bins outside the passband, subtracted linearly, never
below the strongest bin), peak-detected with fast attack and 10 dB/s release
so it reaches true peaks instead of an average; S9 stays -73 dBm, S0 -127 dBm,
6 dB per S-unit, with the slice RX offset applied once. The Signal / Max Bin
selection is not in J.J. Boyd's upstream PRs and remains a WD5Y overlay mode
in 2026.12.21.

The 2026.12.21 WD5Y tree also adopts from J.J. Boyd's reviewed upstream
branches: recalled/DSR waterfall rows resolving the palette map once per row
(PR #917), per-window status-bar PA tile smoothing and 10 Hz pacing in
`src/gui/widgets/PaReadingSmoother.h` and `PaRowDisplay.h` (PR #918; model
telemetry stays raw), and the complete PR #916 WDSP 2.2.0 integration in
separate feature-block commits: four bundled NNR models and trained
Voice/CW choices, broadband/floor nulling controls, PureSignal feedback,
true-peak ALC and four CFC sizes, paired-desktop broadband nulling via
diversity control v2 (live pair ownership, estimator state, v1
compatibility), WD5Y-adapted safety fixes (`main.c`, `calcc.c`,
`impulse_cache.c`), source manifest/license census, and the associated
station/iOS contract, fixture, remote-nulling and playback verification.
All WD5Y WDSP extensions remain in place; the opt-in `codex/wdsp-2.2.0`
backend is redundant because WD5Y already vendors WDSP 2.2.0.

### WD5Y overlay addition: PureSignal 3.0 fine-tuning (2026-12-24)

This is a **WD5Y overlay addition**: a WD5Y-authored integration that combines
existing WDSP controls into one optional fine-tuning surface for the stock
PureSignal 3.0 engine. It does not replace WDSP 2.2.0 or claim authorship of
any upstream algorithm or control.

Attribution and provenance:

- The calibration engine remains official **TAPR WDSP 2.2.0 PureSignal 3.0**
  (`calcc.c` / NURBS fit), by **Warren Pratt, NR0V**, and WDSP contributors,
  GPLv2-or-later. The optional per-channel setters are additions in the
  overlay's vendored `third_party/wdsp/src/calcc.c`; all defaults are the
  stock 2.2.0 constants and callers that do not use the setters get the
  unmodified 2.2.0 engine.
- The control set and naming follow **Thetis** (`ramdor/Thetis`) `PSForm` and
  its custom WDSP work by **Richard Samphire, MW0LGE**, and Thetis
  contributors (STBL/EMA alpha, Pin/Pin alpha, TINT, Outlier, EQ/PSEQ and
  DCB). Stock Auto-Attenuate uses fixed target 152.293 and thresholds
  128/181 on every model. The optional 0-20 dB feedback-target offset and
  advanced-control experiments follow **Yurij (EU2AV)** and contributors'
  custom Anvelina Pro 3 Thetis/WDSP work; the 10 dB Anvelina default from
  that experiment is retained only as an opt-in override, not a model
  default. Model defaults `PSDefaultPeak = 0.2899` and 192 kHz feedback are
  from Thetis `PSForm.cs` / `clsHardwareSpecific.cs`.
- The host is **NereusSDR** by **J.J. Boyd, KG4VCF**, and contributors. The
  WD5Y overlay only integrates and exposes these controls in the PureSignal
  window and persists them per radio; the original WDSP, Thetis and
  NereusSDR work and credits remain intact.

What the overlay adds: optional WDSP 2.2.0 `calcc.c` setters and PureSignal
window controls for STBL, EMA alpha, Pin, Pin alpha, TINT mapped to NURBS
fit resolution, Outlier enable/sigma, EQ density, DCB enable/cap, plus the
opt-in per-radio **Override feedback target** checkbox and 0-20 dB
feedback-target offset (effective target `152.293 x 10^(-dB/20)`; indicator
zones, Auto-Attenuate thresholds and single-cal range follow it when enabled).
Defaults reproduce WDSP 2.2.0 and stock Thetis Auto-Attenuate on every
model: unchecked / 0 dB gives target 152.293 and green range 129-181, so
feedback 41 at 31 dB ATT steps down to 20 dB as in Thetis. All other WDSP
2.2.0 features (NNR, nulling, resamplers, CFC/ALC, routing and safety state
machine) remain untouched.

### WD5Y overlay addition: manual/auto Auto-tune IMD3 (2026-12-24)

This is also a **WD5Y overlay integration** built on the same upstream
PureSignal 3.0, Thetis and NereusSDR work credited above. The PureSignal
window adds the persisted **Auto-tune IMD3 (two-tone bench)** checkbox
(`imd3AutoTuneEnabled`), with **Manual** as the safe default. Auto is an
explicit local bench choice gated on an active two-tone test, MOX, permitted
transmit, calibration processing and valid IMD3 frames. It never runs from a
remote window or during an ordinary QSO. The bounded sweep calibrates and
scores baseline plus single-variable candidates (TINT 8x512/4x1024, STBL off,
Pin off, Outlier off, Outlier sigma 5, EQ off, DCB on, EMA alpha 0.50, Pin
alpha 0.20), using settle frames and averaged valid `worstImd3DBc` readings.
Cancel, failure, gate loss, reset and timeouts restore baseline tuning; a
winning candidate must clear a small improvement margin, then is applied and
recalibrated. The operator's Auto-Cal preference is preserved and tuning
controls lock while the sweep runs.

## Apply it

```powershell
# clean upstream checkout at the anchor
git worktree add C:\NereusSDR-upstream 9cf603d51
powershell -ExecutionPolicy Bypass -File overlay\apply.ps1 -Repo C:\NereusSDR-upstream
```

The same series can be applied to a newer upstream branch with
`git apply --3way`; resolve any conflicts in favour of keeping the WD5Y blocks.

## Take only what you want

Each patch is a self-contained feature group (see `GROUPS.md` and
`INVENTORY.md`). For example, to take only the helper panels:

```powershell
git apply --3way overlay\patches\0003-wavenode.patch
git apply --3way overlay\patches\0004-hf-auto.patch
```

J.J. Boyd can use the same series to pull specific WD5Y items into upstream
without taking the whole overlay.

## Release artifacts

The packaged release is independent: `bin\Release` and the MSI include the
app, Qt, all helper payloads (`WaveNodeUsb`, `HF-Auto MMIO/Controller`,
`SDR Scripts` + JRE, `thetis-dat-bridge.exe`), `Container Files` and `docs`.
Nothing has to be loaded or copied after installation. The patch series is
source-only; see `HELPERS.md` for the payload list.

## Keep it current

1. Merge the new upstream into a copy of the WD5Y tree.
2. Resolve conflicts, keeping every WD5Y block.
3. Re-export against the new upstream anchor:

```powershell
powershell -ExecutionPolicy Bypass -File overlay\export.ps1 -BaseRef <new-upstream-sha> -WipRef HEAD
```

The export partitions every changed file into exactly one group, so the series
never overlaps and always applies in order.

## Files

- `patches/` — ordered plain diffs (`git apply --binary --3way`).
- `patches/MANIFEST.md` — generated group/file counts.
- `GROUPS.md` — group → feature → files → original release/date.
- `INVENTORY.md` — the full WD5Y item inventory from day one.
- `UPSTREAM-PR.md` — short upstream reviewer guide: group map, what is new in
  2026.12.20, suggested review order and how to take individual patches.
- `export.ps1` — regenerate the series from any WD5Y tree and upstream anchor.
- `apply.ps1` — apply the series to a clean checkout.
- `HELPERS.md` — the compiled helper payload list and the independent release.
- `verify.ps1` — guard that checks protected WD5Y markers (including PA Gain) in the tree and patch series.
