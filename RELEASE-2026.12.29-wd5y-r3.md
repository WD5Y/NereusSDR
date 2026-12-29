# NereusSDR 2026.12.29-wd5y-r3 - S-meter alignment for RX Noise Floor mode

Continues the **2026.12.29-wd5y-r2** test build. All earlier tags, branches,
releases, artifacts and live settings are preserved. Display/title version is
`2026.12.29-wd5y-r3`; MSI product version is `1.12.29.3`.

## Fix

The panadapter lowered its drawn noise floor, but S-meter modes that read a
raw passband measurement (`Max Bin` and `Signal / Max Bin`, including the
analog S-meter and `Signal / Max Bin` the flag and container meters) bypassed
the noise-floor display shaping. Those passband measurements now use the same
depth and threshold shaping as the trace:

- `SpectrumWidget::peakDbmInPassband` (Max Bin S-meter source) returns the
  shaped reading using the pan's tracked noise floor.
- `SpectrumWidget::hybridDbmInPassband` (Signal / Max Bin source) shapes both
  its fallback and held-signal readings with the same rule.
- The panadapter trace/waterfall, S-meter flags/meters, and S-meter modes
  (`S-Meter`, `Sig Avg`, `Signal Peak`, `Max Bin`, `Signal / Max Bin`) now all
  display the lowered floor and the restored true signal level consistently.

No transmit changes; receive-only; schema remains v11.

## Verification

- `tst_rx_noise_floor`: 11/11 passed.
- `tst_agc_alc_fixed_gain_sync`: passed.
- `tst_settings_scope`: passed.
- Overlay verification re-exported for `2026.12.29-wd5y-r3`; all earlier
  releases and notes remain available.
