# NereusSDR 2026.12.29-wd5y-r8 - PureSignal Auto-Attenuate stock feedback target

Continues **2026.12.29-wd5y-r7**. Display/title `2026.12.29-wd5y-r8`; MSI
product version `1.12.29.8`. All earlier tags, artifacts and settings remain
preserved. Receive-only; schema remains v11.

## Change

- **Stock Thetis Auto-Attenuate default on Anvelina Pro 3.** The model
  feedback-target offset default is now **0 dB for every model** instead of
  the 10 dB Anvelina Pro 3 default ported from Yurij (EU2AV)'s custom Thetis
  experiments. Stock Thetis uses target **152.293** and thresholds
  **128 / 181**; with feedback 41 at 31 dB TX ATT, Auto-Attenuate now computes
  `20 * log10(41 / 152.293) = -11.4 dB` -> `-11 dB` and steps **31 -> 20 dB**
  (the usual Thetis 20-21 dB result), then feedback rises into the green
  range (129-181). The old scaled window (40.5-57.2) treated 41 as in-range
  and left TX ATT stuck at 31 dB.
- **Offset remains available as an opt-in fine tune.** The PureSignal
  window's **Override feedback target** checkbox and **FB target offset
  (extra ATT dB)** 0-20 dB spinbox remain; unchecked / 0 dB is stock Thetis.
  Enabling the override scales the target (`152.293 * 10^(-dB/20)`), feedback
  zones and Auto-Attenuate thresholds/step for high-gain setups or trimming
  near the feedback range limits.
- **Attribution preserved.** Anvelina Pro 3 feedback-target offset
  experiments and the 0-20 dB override remain credited to **Yurij (EU2AV)**
  and contributors; stock Auto-Attenuate logic and controls remain credited
  to **Richard Samphire (MW0LGE)** and Thetis contributors; the calibration
  engine remains official **TAPR WDSP 2.2.0 PureSignal 3.0** by **Warren
  Pratt (NR0V)** and WDSP contributors; host integration and tests remain
  with **J.J. Boyd (KG4VCF)**, Nereus contributors and the WD5Y overlay.
- Updated PureSignal bench guidance and tooltips to refer to the stock green
  range and the opt-in override; no settings schema change.

## Verification

- `tst_puresignal_coordinator`: all passed, including the new regression
  `autoAttentionTick_anvelinaDefaultMatchesThetis31To20` (Anvelina Pro 3
  default, feedback 41 at 31 dB ATT -> 20 dB) and the opt-in offset scaling
  test.
- `tst_puresignal_caps`: all passed; model default offset is 0 for every
  model.
- `tst_psform`: all passed; override checkbox unchecked by default, 0 dB
  default, 0-20 dB opt-in adjustment works.
- `tst_psa_indicator`: all passed.
- Overlay verification re-exported for `2026.12.29-wd5y-r8`.
