# NereusSDR 2026.11.29

## Stage guards (2026.11.29 hotfix)

- The new per-stage TX guards and the new RX panel guard default **off**. The existing input drive guard and RX EQ guard keep their previous defaults. Enable only the stages you want in the Audio Chain grid; ALC and leveler should normally stay off because their meters sit at the target.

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

## Power hold

- TX Audio Chain gains a slow **Power hold** loop. It reads the WaveNode
  forward-power variable (`Zjjg.fwdpwr1`) and trims the post-chain TX gain to
  hold the current RF Power slider setting.
- Target follows the RF Power slider live; moving it re-centres the servo.
- It only runs while keyed in normal transmit, resets on unkey/disable/band
  change/TUNE/two-tone/SWR foldback, and holds when the sensor is stale.
- The correction is temporary (default max 6 dB); saved power, drive and audio
  chain settings are untouched.
- Stage guards and Power hold are independent. The guard State column's
  `holding` is guard status, not the Power Hold control.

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
- `tst_power_servo`: 11/11 passed (deadband, step limits, target change,
  stale sensor, unkey reset).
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
- Size: 239,808,512 bytes
- SHA-256: `1920B45A5648FDEF7DC44DB95C14D70C0C7A63856C2416A2DC727657DB9A2FAC`
- Installed on 2026-11-29, `NereusSDR --version` reports `NereusSDR 2026.11.29`.
- Installed hashes:
  - `NereusSDR.exe`: `D9F4D76BA394EEA6BF4CE114D7CBDB0A6D2BB84A71C392384A8901BD346A15F2`
  - `NereusSDRLib.dll`: `33D6CC6894AA2A786DFC918ED77CA6BD10F06B469A4D490CEF2AA722DBCDD2AD`
  - `NereusCore.dll`: `82BDA23C859C5A9D2EB78F69DD6F0054E694794B5BDE69263834E20815EB0D12`
