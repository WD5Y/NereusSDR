# NereusSDR 2026.12.29-wd5y-r5 - Signal / Max Bin S-meter floor for RX Noise Floor

Continues **2026.12.29-wd5y-r4**. Display/title `2026.12.29-wd5y-r5`; MSI
product version `1.12.29.5`. All earlier tags, artifacts and settings remain
preserved. Receive-only; schema remains v11.

## Fix

Signal / Max Bin uses a peak-held in-filter channel-power residue whose quiet
level sits about 11 dB above the single Max Bin passband peak. The previous
shaping compared that hybrid reading against the Max Bin peak floor, so its
noise-only reading stayed above the threshold and did not drop with the
selected RX Noise Floor depth. Now:

- `SpectrumWidget` measures the passband peak from the raw (pre-display-shaped)
  trace copy, so Max Bin / Signal / Max Bin measurement and shaping do not
  feed shaped pixels back into the floor tracker.
- The Signal / Max Bin peak-hold state tracks its own quiet floor, time-based
  on the same frame/poll clock, and shapes the final raw hybrid reading against
  it. Noise-only drops by the full selected depth; real carriers above the
  threshold return to the true calibrated dBm level.
- The peak/average S-meter paths from r4 remain unchanged.
- Temporary diagnostic logging was removed.

## Verification

- `tst_smeter_signal_maxbin`: 10/10 passed, including the 40-seed quiet-band
  shaping sweep and true -73 dBm carrier check.
- `tst_rx_noise_floor`: 11/11 passed.
- Overlay verification re-exported for `2026.12.29-wd5y-r5`.
