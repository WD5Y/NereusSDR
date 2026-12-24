# NereusSDR 2026.12.24-wd5y - PureSignal 3.0 fine-tuning and Auto-tune IMD3

This is a **WD5Y overlay release** building on **2026.12.21-wd5y** and the
official **WDSP 2.2.0** (version 220) tree. The published
`wd5y-2026.12.21`, `wd5y-2026.12.20` and earlier tags, branches, releases and
artifacts remain intact. The 2026.12.24 work is on branch
`wd5y/2026.12.24`.

## Upstream features retained

All official WDSP 2.2.0 behavior and WD5Y overlay features carried by
2026.12.21 remain in place:

- PureSignal 3.0 with the stock NURBS fit as the default calibration engine
- all four bundled NNR models (Voice Standard/Premium, CW Standard/Premium)
- adaptive/automatic broadband and floor nulling, including paired-desktop
  diversity control
- Broadcast FM at 384 kHz and the half-band resampler
- CFC / ALC, true-peak ALC and the existing TX safety state machine
- the fifth **Signal / Max Bin** S-meter RX selection (`SMeter_RxSelect=4`)
- reviewed upstream branch updates and all WD5Y overlay extensions

## WD5Y overlay addition - PureSignal 3.0 fine-tuning (2026-12-24)

This is a **WD5Y overlay integration**, not a replacement of WDSP 2.2.0 and not
a claim over upstream work. Attribution and provenance:

- **WDSP 2.2.0 PureSignal 3.0** is by **Warren Pratt, NR0V**, and WDSP
  contributors (GPLv2-or-later). The optional per-channel setters live only in
  the overlay's vendored `third_party/wdsp/src/calcc.c`; every default is the
  stock 2.2.0 constant, so callers that do not use a setter get the unmodified
  engine.
- Controls and names follow **Thetis** by **Richard Samphire, MW0LGE**, and
  Thetis contributors (STBL/EMA alpha, Pin/Pin alpha, TINT, Outlier, EQ/PSEQ,
  DCB). The Anvelina Pro 3 feedback-target offset and advanced-control
  experiments follow **Yurij (EU2AV)** and contributors' custom Thetis/WDSP
  work. Model defaults (10 dB extra feedback attenuation on Anvelina Pro 3,
  0 dB elsewhere; hardware peak 0.2899; 192 kHz feedback) come from Thetis
  `PSForm.cs` / `clsHardwareSpecific.cs`.
- The host is **NereusSDR** by **J.J. Boyd, KG4VCF**, and contributors. This
  overlay only integrates, exposes and persists these existing WDSP controls
  in the PureSignal window.

What is added:

- Optional WDSP 2.2.0 `calcc.c` setters for STBL, EMA alpha, Pin, Pin alpha,
  TINT mapped to the NURBS fit resolution (16x256 -> 20 control points stock,
  8x512 -> 12, 4x1024 -> 8), Outlier enable/sigma, EQ density, DCB enable/cap,
  and a reset-to-WDSP-2.2.0-defaults helper.
- PureSignal window controls for those values and a per-radio feedback target
  offset. The effective Auto-Attenuate target is
  `152.293 x 10^(-dB/20)`; the indicator colour zones, Auto-Attenuate
  thresholds and single-calibration range scale with it.
- Anvelina Pro 3 defaults to 10 dB extra feedback attenuation; a per-radio
  override accepts 0-20 dB. All other boards default to 0 dB.
- Settings are persisted per radio, mirrored in station links, and included in
  the link surface/session fixtures.

## WD5Y overlay addition - manual/auto Auto-tune IMD3 (2026-12-24)

The PureSignal window gains a persisted checkbox **Auto-tune IMD3 (two-tone
bench)** (`imd3AutoTuneEnabled`), with **Manual** as the safe default.

- **Manual (default, unchecked):** the operator owns every tuning control; no
  automatic sweep runs.
- **Auto (explicit bench-only choice):** runs only on the local station when a
  two-tone test is active, MOX is keyed, calibration processing is enabled,
  transmit is permitted, and valid two-tone IMD3 measurement frames arrive.
  It never starts during an ordinary QSO and never runs from a remote window.
- **Bounded sweep:** baseline plus single-variable candidates are tested:
  TINT 8x512, TINT 4x1024, STBL off, Pin off, Outlier off, Outlier sigma 5,
  EQ off, DCB on, EMA alpha 0.50, and Pin alpha 0.20.
- **Scoring:** each candidate is recalibrated, allowed two settling frames,
  then scored by the average of three valid `worstImd3DBc` readings (higher is
  better). A candidate must improve on baseline by at least 0.10 dB; otherwise
  baseline is kept.
- **Completion:** the winning tuning values are applied and calibrated again.
  One sweep runs per explicit arming / two-tone test; valid frames after
  completion do not restart it.
- **Safety:** cancellation, gate loss (MOX/two-tone off, permission loss),
  unchecking Auto, PureSignal reset/disable, session retirement, or a timeout
  (15 s calibration, 12 s collection, 30 s per candidate) restores the
  baseline tuning variables. The operator's Auto-Cal preference is not
  modified by the tuner, and tuning controls lock while the sweep is running.
- **Status:** the window shows the current candidate, sample progress, best
  IMD3 result, cancellation/timeout notice, or Manual state.

Attribution for the auto-tune integration remains with the upstream PureSignal
3.0, Thetis and NereusSDR authors listed above; the tuner is a WD5Y overlay
feature implemented and maintained by WD5Y on top of that work.

## Version and packaging

- Project version `2026.12.24`; display/title `2026.12.24-wd5y`; MSI product
  version `1.12.24.0`; installer docs stage `RELEASE-2026.12.24-wd5y.md`.
- Release artifacts: `NereusSDR-2026.12.24-wd5y-Windows-x64.msi` and
  `NereusSDR-2026.12.24-wd5y-portable.zip`.
- Overlay patch series, documentation and verification checks move to
  `2026.12.24-wd5y`; the published `wd5y-2026.12.21` release, tag, branch and
  artifacts remain untouched.
