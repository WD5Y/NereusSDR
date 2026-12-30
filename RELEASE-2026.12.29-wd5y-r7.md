# NereusSDR 2026.12.29-wd5y-r7 - persisted per-band RX Noise Floor baselines

Continues **2026.12.29-wd5y-r6**. Display/title `2026.12.29-wd5y-r7`; MSI
product version `1.12.29.7`. All earlier tags, artifacts and settings remain
preserved. Receive-only; schema remains v11.

## Change

r6's per-band adaptive floors were in-memory only. r7 stores the learned
baselines as additive settings keys and reloads them at startup:

- **Audio gate**: `RxNoiseFloor/Slice<N>/Band<B>/AudioFloorDbfs` stores each
  receiver's learned audio quiet floor per band. RadioModel seeds AudioEngine
  from those keys when a slice starts and refreshes them as the gate learns.
- **S-meter pump**: `RxNoiseFloor/Slice<N>/Band<B>/PeakFloorDbm` and
  `.../AverageFloorDbm` persist Signal Peak / Sig Avg baselines per receiver
  and band. Loaded baselines enter the bounded re-learn window so time-of-day
  and band-opening changes are still followed live.
- **Panadapter S-meter sources**: `RxNoiseFloor/Pan<P>/Band<B>/MaxBinFloorDbm`
  and `.../HybridFloorDbm` plus `.../HybridWidthHz` persist Max Bin and
  Signal / Max Bin baselines per pan and band.
- Values are persisted at a bounded cadence (seconds, not every meter tick),
  validated/clamped on load, and remain live-adaptive; a saved band baseline is
  never frozen. No schema bump; all keys are additive under `RxNoiseFloor/`.
- Calibration is unchanged: S0 = -127 dBm, S9 = -73 dBm, 6 dB per S-unit;
  true signals above threshold still read true calibrated dBm.

## Verification

- `tst_rx_noise_floor`: 13/13 passed, adding seed/readback of per-band audio
  floors alongside per-band recall and noise-rise following.
- `tst_smeter_signal_maxbin`: 11/11 passed, including separate 40 m/20 m
  floors and -73 dBm/S9 carrier checks on both bands.
- `tst_rx_meter_stamps`: 17/17 passed.
- Overlay verification re-exported for `2026.12.29-wd5y-r7`.
