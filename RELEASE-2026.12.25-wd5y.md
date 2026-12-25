# NereusSDR 2026.12.25-wd5y - reviewed upstream updates on the WD5Y overlay

This new WD5Y version builds on **2026.12.24-wd5y** and retains the complete
WD5Y overlay and the official **WDSP 2.2.0** (version 220) engine. The
published `wd5y-2026.12.24`, `wd5y-2026.12.21` and earlier tags, branches,
releases and artifacts remain intact. The 2026.12.25 work is on branch
`wd5y/2026.12.25` (tag `wd5y-2026.12.25`).

## WD5Y overlay retained

All WD5Y overlay features remain in place and are carried by the re-exported
patch series:

- PureSignal 3.0 fine-tuning: optional WDSP 2.2.0 STBL, EMA alpha, Pin/Pin
  alpha, TINT-to-NURBS fit resolution, Outlier enable/sigma, EQ density, DCB
  enable/cap, feedback-target offset and reset-to-WDSP-2.2.0-defaults.
- Anvelina Pro 3 feedback target default of 10 dB extra attenuation, with a
  per-radio 0-20 dB override; all other boards default to 0 dB.
- Optional **Auto-tune IMD3 (two-tone bench)** with **Manual** as the safe
  default, explicit local two-tone/MOX/valid-frame gating, bounded candidate
  sweep, baseline restore on cancel/failure/gate loss/reset/timeout, and
  apply-plus-recalibrate of the winner. Auto-Cal preference is preserved.
- Fifth **Signal / Max Bin** S-meter RX selection (`SMeter_RxSelect=4`),
  highest CPU/GPU priority option, GPU badge NA fallback, four-model NNR menus,
  PA Gain controls, helper applications and all earlier WD5Y additions.
- Official WDSP 2.2.0 behavioral defaults: PureSignal 3.0 NURBS default, four
  bundled NNR models, adaptive/automatic broadband and floor nulling, Broadcast
  FM 384 kHz, half-band resampler, CFC/ALC, true-peak ALC and the TX safety
  state machine.

## Upstream additions adopted for 2026.12.25

The additions below are improvements adopted from reviewed J.J. Boyd
(`boydsoftprez/NereusSDR`) branches and the upstream main merges after the
2026.12.24 baseline. They are integrated as additions; none replaces or
removes a WD5Y overlay feature. The vendored WDSP and overlay patches remain
intact and were re-exported from the resulting tree.

### WDSP NNR ARM64 performance and verification (PRs #921, #924, #926)

- Specialized five-tap NNR convolution paths on Linux ARM64 for the Pi 4 and
  Pi 5, processing adjacent decoder bins together while preserving TAPR WDSP
  accumulation order and exact model output. Non-ARM64 and other geometries
  keep the original loops.
- GCC scheduling flags for the Pi 4 NNR kernels and reproducible NNR benchmark,
  live G2E timing, and packaged Core smoke-test records:
  `docs/architecture/wdsp220-verification/pi5-nnr-*` and `pi4-*`.
- `scripts/verify-nnr-output.py` checks exact output against the reference;
  `tools/nereus-nnr-bench.c` and the WDSP build files gained matching benchmark
  and compile support. WDSP defaults and the WD5Y overlay C files are
  unchanged.

### Filter display and passband refinements (#920, #931)

- The passband and filter response in the Longpath filter pane are drawn
  around the CW receive shift, with handles and WDSP response following the
  CW offset while the axis and dial line stay on the VFO and filter numbers
  remain baseband. The pane follows mode and CW pitch changes. (Simo IU3QEZ,
  adapted into the WD5Y tree.)
- Filter display receipt windows are centred on filter offset 0 in the
  receiver display, avoiding a shifted CW passband.
- Recalled/DSR waterfall rows and the S9 rounding regression remain covered.
- `recomputeExtendedMode` no longer publishes a transient old-band width
  during local band-zoom sample-rate changes, preventing a brief Alex filter
  bypass.

### Recording, monitor and limiter before PureSignal

- Contact recordings, monitor (MON) audio and the spectrum recorder's transmit
  audio now take the operator's voice after ALC and **before** PureSignal
  correction, or ahead of the AM/FM modulators, instead of the corrected final
  output that could sound distorted. A shadow of WDSP's output ring keeps the
  monitor blocks paced with transmission; the transmitted I/Q is unchanged.
- Setup > Recordings has separate recording levels for what you hear and for
  your own voice (-20 to +10 dB; both start at -3 dB), changing recordings
  only. The setting is exposed on desktop, iPhone and iPad and carried over
  the station link (recordings version 5).
- A look-ahead limiter with a -1 dB ceiling replaces the hard clamp in contact
  recordings and "Save sound only", including receive audio with AGC Slope 0.
- Existing WD5Y PureSignal controls and auto-tune operate on the same transmit
  path without changing their behavior.

### RADE V2 1000 Hz filter

- RADE2-U and RADE2-L use a 1000-2000 Hz filter on receive and transmit
  instead of RADE V1's 650-2350 Hz. RADE V1 is unchanged.
- The default, presets and transmit snap take the width from one place;
  settings schema 11 migrates a saved V2 filter that was exactly the old
  default once, leaving other widths alone. A transmit filter of 1000-2000 Hz
  chosen by the operator is not taken for RADE.
- Moving transmit between slices follows the newly transmitting slice's RADE
  version. The VFO flag tab padding was reduced so RADE2-U/L labels fit.

### Remote and local audio reliability

- Remote audio receiver concealment avoids a missing packet starving native
  playback before a delayed successor arrives; consecutive arrival gaps,
  worker delays and one-interval rewinds keep native playback fed.
- Playback diagnostics distinguish packet-arrival gaps, worker stalls and
  radio-mixer starvation; radio speaker silence and queue depth are visible on
  recovery. P2 and P1 speaker catch-up retains queued audio and accounts for
  pending P1 speaker zones.
- Remote Wi-Fi stall tests run against the same speaker clock matcher as the
  app and judge skips by the delay they remove.

### Integration and test-build improvements

- `NEREUS_GUI_EXPORT` is applied to Longpath instrument, filter and overlay
  classes whose `staticMetaObject` is imported by tests and callers on
  Windows, keeping their signals and exports consistent.
- The remote media controller test builds with `/bigobj` on MSVC where its
  added Qt template instantiations exceed the COFF section limit.
- The station wording audit lists the local PureSignal auto-tune status
  helpers as window-local bench text (never sent to an app).
- Upstream documentation, attribution records, link/settings fixtures and
  tests accompanying the adopted changes are included.

## Not merged from the reviewed branches

The unmerged station-logbook feature branch, the phone release-picture/PA
batch and the transverter design notes were reviewed but not merged into this
WD5Y overlay release because they are separate feature/design branches not
yet part of upstream main and are outside the WD5Y overlay integration. They
remain untouched on their own branches. The WD5Y source, overlay patch groups
and credits remain authoritative.

## Version and packaging

- Project version `2026.12.25`; display/title `2026.12.25-wd5y`; MSI product
  version `1.12.25.0`; installer docs stage `RELEASE-2026.12.25-wd5y.md`.
- Release artifacts: `NereusSDR-2026.12.25-wd5y-Windows-x64.msi` and
  `NereusSDR-2026.12.25-wd5y-portable.zip`.
- Overlay patch series, manifest, documentation and verification checks move
  to the 2026.12.25 tree; previous `wd5y-2026.12.24`, `wd5y-2026.12.21`,
  `wd5y-2026.12.20` and earlier releases/tags remain intact.
