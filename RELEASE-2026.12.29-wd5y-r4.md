# NereusSDR 2026.12.29-wd5y-r4 - S-meter peak-floor alignment for RX Noise Floor

Continues **2026.12.29-wd5y-r3**. Display/title `2026.12.29-wd5y-r4`; MSI
product version `1.12.29.4`. All earlier tags, artifacts and settings remain
preserved. Receive-only; schema remains v11.

## Fix

The default S-meter mode reads WDSP's peak signal meter while the noise-floor
display tracking used the average signal reading. Peak noise sits several dB
above average noise, so the S-meter stayed above the shaping threshold and
showed the original floor. Now:

- `SliceMeterPump` tracks the quiet **peak** and **average** levels separately
  and shapes each reading against its own floor.
- `SpectrumWidget` tracks the passband-peak quiet floor for Max Bin and
  Signal / Max Bin S-meter sources.
- S-Meter, Sig Avg, Signal Peak, Max Bin and Signal / Max Bin all lower the
  displayed floor by the selected noise-floor depth and return to the true
  calibrated signal level above the threshold.

## Verification

- `tst_rx_noise_floor`: 11/11 passed.
- `tst_agc_alc_fixed_gain_sync`: passed.
- `tst_settings_scope`: passed.
- Overlay verification re-exported for `2026.12.29-wd5y-r4`.
