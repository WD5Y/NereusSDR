# NereusSDR 2026.12.29-wd5y-r2 - receive-only noise-floor mode (test build)

This is the WD5Y hybrid release continuing the verified **2026.12.29-wd5y**
line. All earlier tags, branches, releases, artifacts and settings remain
untouched. Display/title version is `2026.12.29-wd5y-r2`; MSI product version
is `1.12.29.2`.

## Receive-only RX Noise Floor mode

New per-receiver, opt-in feature (receive only; no transmit path changes):

- **RX pallet:** `NFL` toggle and a depth spin box. Right-click either for a
  compact adjustment popup with Enable, Lower noise floor (depth),
  Signal threshold, Reset to defaults and More Settings. **NFL** defaults to
  Off, depth `18 dB` (0-40), threshold `6 dB` (2-20). The full controls and
  tooltips are also in Setup > DSP > AGC/ALC > **RX Noise Floor (receive only)**.
- **Receive audio:** a look-ahead downward expander (10 ms look-ahead, 1 ms
  attack, 120 ms release, 250 ms hold) pulls noise at the tracked floor down
  by the selected depth and returns to unity gain (0 dB) when a signal is
  detected. The detector reads the pre-gate audio with look-ahead, so the
  gate opens before a signal reaches the output and does not clip the start
  of SSB/CW audio. The attenuation is capped by the selected depth rather
  than hard muting.
- **No sensitivity lost:** the gate is after demodulation and only affects
  the local speaker/remote-monitor mix. RF gain, AGC, NR, S-meter/FFT,
  decoders, VAX and TCI receiver taps still receive the plain, un-gated
  audio. The existing panadapter/passband station check (`RxStationGate`)
  also forces the gate open (RF-aware keep-open) when a station is seen
  above the noise, even before the audio detector crosses its threshold.
- **Panadapter and S-meter aligned:** the same depth and threshold shape
  the drawn panadapter trace/waterfall and the S-meter readings. Floor
  readings are shown lower by the selected depth and lift smoothly to the
  true signal level above the threshold. The raw noise-floor follower and
  Auto AGC reference still measure the true trace.
- **Persistence:** additive per-slice settings keys
  `Slice<N>/RxNoiseFloorEnabled`, `RxNoiseFloorDepthDb`,
  `RxNoiseFloorThresholdDb`; schema remains **v11**. New receiver defaults
  copy the noise-floor settings like other receiver settings.

## Verification

- New `tst_rx_noise_floor`: 11/11 passed (params pack/round-trip, off
  bit-identical bypass, noise lowered by depth, onset not chopped, signal
  unity, RF station keep-open, display shaping, SliceModel clamp/copy).
- Existing focused sets re-run: `tst_settings_scope` passed;
  `tst_agc_alc_fixed_gain_sync` passed. Other related suites are checked
  separately in the release verification.
- Overlay verification and re-export for `2026.12.29-wd5y-r2` preserve the
  15-patch WD5Y series and all earlier releases.

## Attribution

- WD5Y receive noise-floor mode, RF-aware keep-open, display shaping and
  RX pallet/setup controls: **WD5Y** with AI-assisted integration.
- Existing RX Leveler/station gate and Nereus/Thetis host architecture:
  **J.J. Boyd (KG4VCF)**, **Brian Sutton (W4KZO)**, **Richard Samphire
  (MW0LGE)** and Thetis/Nereus contributors as recorded in the earlier
  release notes and source headers.
