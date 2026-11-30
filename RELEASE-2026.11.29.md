# NereusSDR 2026.11.29

## Stage guards (2026.11.29 hotfix)

- **Per-stage guard defaults:** the TX EQ/CFC/COMP guards and the RX EQ guard start **off**. The RX panel/output guard starts **on** because it protects the output DAC from clipping. The input drive guard keeps its previous default. Saved enable choices are respected; a fresh settings load uses these defaults.
- **The RX PNL badge reads continuously**, like the TX stage badges: it shows the post-panel level whether the guard is on or off. When the guard trims, the badge adds `/trim`.

- **TX guards the stages that can run away.** EQ, CFC and COMP/PROC each read
  their own **average** WDSP meter (the meter Thetis shows for that stage) and
  trim only their own gain when the stage is over its ceiling. Peak was the
  wrong input: speech peaks and a compressor's controlled peaks sit near full
  scale continuously, so a peak guard trims away average power without ever
  lowering the peak it watches.
- **ALC and leveler are no longer offered.** They are the stages that set the
  level themselves; trimming their gain does not lower a regulated peak, it
  only makes them work harder. Any stale enabled setting for them is ignored.
- **The TX drive guard is a safety, not a leveler.** It now trims only when the
  mic peak is within 3 dB of digital clip, or the output/ALC is genuinely
  overloaded. Normal speech peaks no longer walk the drive down.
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

- TX Audio Chain gains a slow **Power hold** loop. It trims the post-chain TX
  gain to hold the RF Power row's displayed setting.
- **Sensor choice:** WaveNode peak (`Zjjg.fwdpwr1`), WaveNode average
  (`Zjjg.fwdpwravg1`), or the radio's own PA forward power (the Anvelina TX
  output).
- **Peak or average matters on speech.** The RF Power setting is a PEP
  setting, so the peak sensor is the one that holds it. SSB average power is
  naturally about half the PEP; an average sensor tries to hold that average at
  the PEP setting and runs into the digital ceiling.
- **The target follows the slider's own units.** A wattage row shows watts; a
  relative 0–100 row shows its percentage, and the HL2 dB row shows dB. The
  servo converts a relative row to watts with that band's PA max, or the
  radio's rated maximum when no PA max is set. Moving the slider re-centres
  the servo.
- **Attack/release:** one correction step every 100 ms to 5 s, by 0.1 to 3 dB
  (defaults 500 ms and 0.3 dB).
- It only runs while keyed in normal transmit, resets on unkey/disable/band
  change/TUNE/two-tone/SWR foldback, and holds when the sensor is stale.
- The correction is temporary (default max 6 dB); saved power, drive and audio
  chain settings are untouched.
- Stage guards and Power hold are independent. The guard State column's
  `holding` is guard status, not the Power Hold control.
- **Bench trace is opt-in.** Tick **Bench trace to powerhold.csv** to append a
  five-samples-a-second CSV beside the settings file while Power Hold is
  enabled and keyed: target, measured, Power Hold trim, state, sensor, each
  stage guard's trim and meter, the drive guard trim, mic peak/average, output
  peak and ALC gain. Off writes nothing.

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
- Size: 239,812,608 bytes
- SHA-256: `0C13D85FB351F5E96954C5F0A282775BA2F4697C624BEFE8F11EA0416B8C2F06`
- Installed on 2026-11-29, `NereusSDR --version` reports `NereusSDR 2026.11.29`.
- Installed hashes:
  - `NereusSDR.exe`: `BF655364162B72939DCBC5F69110A658972186345437EA8AF8E3DBA8D5488D71`
  - `NereusSDRLib.dll`: `8C62B520926B7E118C0ABF07816D3DE5D6CA38DC99AD14D27C19F42410EAB33F`
  - `NereusCore.dll`: `CE2A19427FCA4AA5011F45D0D4330BAFC96413DBB2D52D3199AE5F1FFED20678`
