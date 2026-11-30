# NereusSDR 2026.11.29

## Stage guards

- **TX now guards each stage independently.** EQ, CFC, COMP/PROC, ALC and the
  leveler each read their own WDSP peak meter and trim only their own gain when
  that stage is over its ceiling. The existing input/mic drive guard remains.
- **RX now guards two stages.** The existing EQ-preamp guard is joined by a
  panel/output guard. The panel guard is a temporary output gain applied by the
  audio mixer; the saved AF and slice levels are untouched.
- **One uniform policy.** Every stage uses the same attack, release, hysteresis,
  ceiling and 0 to -12 dB range. The input drive guard keeps its existing
  wider -24 dB range.
- **Only hot stages move.** A stage below its ceiling holds its trim until the
  release timer expires. A stage that is off or disabled is left at its saved
  value.
- **Saved settings are never changed.** Each guard layers a temporary trim on
  top of the operator's value and removes it on release, reset or unkey.

## Console and Audio Chain

- The RX and TX applets now use the same compact guard language: a stage pill
  keeps its normal reading and shows `/trim` only while that stage is guarding.
  Correcting is a red outline; holding is a green outline.
- A single `GUARD` pill on both applets shows the deepest active trim, with the
  per-stage list in its tooltip. RX and TX use the same red/green colours.
- The Audio Chain dialog has a **Stage guards** grid for TX and RX: per-stage
  enable, ceiling, live meter, trim, state, plus Test on TX and Reset for both.
- Shared attack/release controls drive all stages in their path.

## Preserved from 2026.11.28

- AMD-safe GPU spectrum, waterfall, meters and filter strip.
- Texture-painted instruments stay on the CPU on Windows.
- The 120 ms click-free tuning fade and the restored pan/VFO recentring.
- CPU/GPU badge and System usage window.

## Verification

- `tst_stage_guard`: 7/7 passed (attack, release, range, only-hot-stage,
  external-trim adoption).
- `tst_tx_channel_eq_setters`: 17/17 passed.
- `tst_tx_channel_leveler_alc_setters`: 22/22 passed.
- `tst_tx_channel_cfc_cpdr_cessb_setters`: 50/50 passed.
- `tst_audio_engine_multi_slice_mix`: 17/17 passed.
- `tst_audio_engine_antivox_mix`: 9/9 passed.
- `tst_audio_engine_rx_leak_during_mox`: 9/9 passed.
- `tst_audio_engine_slice_tap`: 7/7 passed and the process exits cleanly. The
  earlier teardown crash was the test-only FFTW wisdom cache freeing a string
  allocated in the FFTW DLL across CRT heaps; the support now leaks that small
  process-lifetime string instead and no longer crashes. The application does
  not link this test support.
- The TX applet/section GUI tests cannot link in this shared-library build
  because the section classes' `staticMetaObject` symbols are not exported;
  this is a pre-existing test-link limitation, not a runtime failure.

## Installer

- `NereusSDR-2026.11.29-Windows-x64.msi`
- Size: 239,796,224 bytes
- SHA-256: `0A2E1DF89E4E0799054D2ECCD4966A83C63692E2029DA69FB90CB3E110A8CC4E`
- Installed on 2026-11-29, `NereusSDR --version` reports `NereusSDR 2026.11.29`.
- Installed hashes:
  - `NereusSDR.exe`: `52A1A3B720044081C92646110A9494EE9C42516D42CF1C45E7CC7B6707A0DBB1`
  - `NereusSDRLib.dll`: `8B25D49D8952D8EF99A238E4DE152B982B6B47A06C9CF091D26E93B18DA1A3BD`
  - `NereusCore.dll`: `708F3FCD7269B6ACE0AE3DAC0E68F64CA64F4D84D7CB10CFC4CCF1FC809A4BA3`
