# NereusSDR 2026.12.29-wd5y-r6 - Per-band adaptive RX Noise Floor floors

Continues **2026.12.29-wd5y-r5**. Display/title `2026.12.29-wd5y-r6`; MSI
product version `1.12.29.6`. All earlier tags, artifacts and settings remain
preserved. Receive-only; schema remains v11.

## Change

The noise floor differs by band and moves with time of day, band openings,
mode/filter width, preamp/attenuator and antenna. RX Noise Floor now keeps
per-receiver/per-band learned floors as a starting baseline while every
tracker continues adapting live:

- **Audio gate (`RxNoiseFloor`)**: `RxNoiseFloorParams` carries the slice
  band (packed in the existing settings word). Each receiver keeps a separate
  learned floor per band; a band change saves the old floor, restores the new
  band's floor (or learns it), and a bounded re-learn window follows the new
  noise quickly while no station is present. With no station present, slow
  upward tracking continues for band openings/time-of-day changes; a detected
  station still holds the floor so a carrier is never learned as noise.
- **S-meter core pump (`SliceMeterPump`)**: peak and average quiet floors are
  keyed by slice + band, with a bounded band/filter-width re-learn window.
  Fast down tracking stays; upward tracking is allowed when the station gate
  is clear, protected while a station is present.
- **Panadapter S-meter sources (`SpectrumWidget`)**: Max Bin and Signal / Max
  Bin keep their own per-band quiet floors and band/passband-width state.
  They shift with the panadapter's live trace-follower floor when a band-wide
  noise rise or band opening is seen, while a single channel station does not
  move that floor. Hybrid passband width changes apply the expected
  10*log10(width ratio) noise shift.
- S-meter calibration is unchanged: S0 = -127 dBm, S9 = -73 dBm, 6 dB per
  S-unit; a true -73 dBm carrier above threshold reads -73.0 dBm / S9 in both
  40 m and 20 m tests.

## Verification

- `tst_rx_noise_floor`: 12/12 passed, including per-band floor recall, a
  20 m noise step and a same-band noise-rise follow test.
- `tst_smeter_signal_maxbin`: 11/11 passed, including separate 40 m/20 m
  quiet floors, recalled 40 m floor and true -73 dBm/S9 carrier checks on
  both bands.
- `tst_rx_leveler`: 44 passed, 2 skipped.
- `tst_rx_meter_stamps`: 17 passed.
- Overlay verification re-exported for `2026.12.29-wd5y-r6`.
