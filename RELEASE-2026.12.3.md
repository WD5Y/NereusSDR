# NereusSDR 2026.12.3 (WD5Y)

This is the WD5Y build of NereusSDR 2026.12.3. It merges upstream
**2026.12.0** into the WD5Y tree and keeps the WD5Y work from **2026.11.21**
and **2026.11.29**.

## What is new from upstream 2026.12.0

- **Recordings.** Press **Record** on a slice flag and the Core records what
  you hear, with your own voice while you transmit, as MP3 or WAV. **Play**
  sends it to the speakers of the device that pressed it, and **Recordings**
  finds, renames, copies and deletes files. **Send a recording on the air**
  keys the radio and plays it instead of the microphone.
- **Voice keyer.** Eight messages kept on the Core, sent from the **Voice
  keyer** panel, the **VOICE** button, or **F1** to **F8** (CW messages in CW
  modes).
- **Digital Spectrum Recorder.** The Core keeps the band on disk in a loop.
  Drag the waterfall back and the slice plays from that moment; **LIVE**
  returns and **SAVE** keeps a stretch.
- **Receive leveler (RXL).** Evens out voice stations per receiver, off until
  you turn it on, with **Off**, **Auto** and **Custom** on the flag's DSP tab
  and in Setup.
- **Faster launch and lighter display.** The saved workspace is rebuilt once,
  a splash shows the launch steps, and the Windows spectrum/waterfall work is
  lighter. Sound from a Core keeps playing while windows move.
- **Remote windows, Roundtable, hot keys, band stacks and TX profile
  import/export** receive the 2026.12.0 fixes and additions.

The complete upstream list is in `CHANGELOG.md` under **2026.12.0**.

## WD5Y additions kept

- **WaveNode and HF-Auto.** Helper safety work, the **Output Spectrum** panel,
  Celsius/Fahrenheit meter bindings and persisted helper endpoints.
- **Anvelina Pro 3.** PureSignal BYPS feedback and Rx Bypass on Tx Auto.
- **Audio Chain, TX/RX EQ and CFC.** Stage badges, Follow filter edges, live
  floor, TX waveform and the CFC display controls.
- **Stage guards.** TX EQ/CFC/COMP, RX EQ, the RX panel/output guard and the
  input drive guard, with the uniform attack/release policy. The RX panel
  guard starts on; the others start off.
- **Power hold.** The WaveNode peak/average or PA forward-power servo, its
  target rules, reset behavior and the opt-in `powerhold.csv` bench trace.
- **Thetis container model.** The container/workspace helpers, imported
  Thetis OC matrix and per-radio persistence.

## Deliberate defaults in this build

- **Audio stays on the CPU** for the lowest practical latency. The 2026.12.0
  audio work is in, but the DSP workers are still CPU threads.
- **GPU meters stay on the CPU path on Windows.** The spectrum and waterfall
  use the GPU (`NEREUS_GPU_SPECTRUM`), but the texture-painted meters, scope,
  dial and filter strip are compiled on their CPU path
  (`NEREUS_METER_GPU` off), as in 2026.11.29. Several QRhiWidgets in one
  window can crash current AMD drivers; the AMD-safe path is the default.
  An opt-in GPU-meter build is a follow-up.
- **The RX panel/output guard starts on**; the TX stage guards and the input
  drive guard keep their saved/default state.

## Verification

- Clean Release build: `NereusCore`, `NereusSDRLib` and `NereusSDR` built with
  0 errors.
- Tests: _to be filled after the test run._
- WD5Y audit: 64/64 WD5Y-only files present; WaveNode/HF-Auto, Anvelina,
  Audio Chain, StageGuard, PowerServo, TX display and TX/N markers match
  2026.11.29.

## Installer

- `NereusSDR-2026.12.3-Windows-x64.msi`
- Size: _to be filled._
- SHA-256: _to be filled._
- Installed on 2026-12-03, `NereusSDR --version` reports
  `NereusSDR 2026.12.3`.
- Installed hashes: _to be filled._
