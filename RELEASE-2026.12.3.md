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

## WD5Y fixes in this build

- **HF-Auto and WaveNode helper containers.** The upstream merge had dropped
  the helper-kind call on restore and had enabled per-entry header rows on
  Thetis legacy canvases, so the placeholder items were drawn over the helper
  faces. The helper kind is applied again, legacy canvases keep their absolute
  layout and fill their container, and the faces render as in 2026.11.29.
- **WD5Y verifier.** `scripts/windows/verify-wd5y.ps1` checks the 64 WD5Y-only
  files and the shared-file invariants (helper kind, legacy-canvas headers and
  stretch, HF-Auto/WaveNode controls, stage guards, Power hold, Anvelina,
  Audio Chain, helper apps). Run it after every upstream sync and before
  packaging; it exits non-zero instead of letting a silent merge regression
  reach an installer.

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

- Release build: `NereusCore`, `NereusSDRLib` and `NereusSDR` built and linked
  with 0 errors. `NereusSDR --version` reports `NereusSDR 2026.12.3`.
- Tests (10/10 passed):
  - `tst_stage_guard` 7/7
  - `tst_power_servo` 11/11
  - `tst_audio_engine_multi_slice_mix` 17/17
  - `tst_audio_engine_antivox_mix` 9/9
  - `tst_audio_engine_rx_leak_during_mox` 9/9
  - `tst_tx_channel_eq_setters` 17/17
  - `tst_tx_channel_leveler_alc_setters` 22/22
  - `tst_tx_channel_cfc_cpdr_cessb_setters` 50/50
  - `tst_remote_keying`
  - `tst_remote_transmit_client`
- `tst_container_content_host` and `tst_mirror_schema` cannot link in this
  shared-library build because some GUI/session classes' `staticMetaObject`
  symbols are not exported; this is the same pre-existing test-link
  limitation noted for 2026.11.29, not a runtime failure.
- WD5Y audit: 64/64 WD5Y-only files present; WaveNode/HF-Auto, Anvelina,
  Audio Chain, StageGuard, PowerServo, TX display and TX/N markers match
  2026.11.29.
- `scripts/windows/verify-wd5y.ps1`: 17/17 checks passed (WD5Y-only files,
  helper kind on restore, legacy-canvas header/stretch rules, HF-Auto and
  WaveNode controls, and the WD5Y feature markers).
- Visual check after install: HF-Auto and WaveNode helper faces render
  correctly.

## Optional GPU-meter package (experimental)

- `NereusSDR-2026.12.3-GPU-Meters-Windows-x64.msi`
- Size: 227,696,640 bytes
- SHA-256: `C65DEC4885EE68AD6A4B9CF4870BC5B3F70F4376D042C5217CBB1589E76F5C9A`
- Built with `-DNEREUS_GPU_METERS=ON`: the filter strip, bar meters,
  modulation meters, SSB scope, S-meter dial and flag S-meter bars draw
  through QRhi.
- **Test result on 2026-12-03 (AMD Radeon RX 9060 XT, driver
  32.0.32029.2010): the app crashes in `amdxx64.dll` immediately after the
  D3D11 QRhi backend starts.** This is the multi-`QRhiWidget` AMD fault the
  default build guards against.
- Further tests: making the meter and spectrum QRhiWidgets **non-native**,
  and pinning the app to the RX 9060 XT, still crash at the same
  `amdxx64.dll` offset. The driver fails on the **second RHI surface/device**,
  not on the native-window style or adapter choice.
- Phase 2 prerequisite: render the spectrum and the instrument faces into
  **one shared RHI surface per top-level window**, or render the instruments
  offscreen into the spectrum's existing RHI device, and add a QRhi-init
  failure fallback. That is a larger refactor and is not part of 12.3. The
  GPU package is kept for that work only; the default package remains the
  CPU-meter build.

## Installer

- `NereusSDR-2026.12.3-Windows-x64.msi`
- Size: 227,688,448 bytes
- SHA-256: `D08206DFB6E1DCD4EAD53C8F43AB40085D4E0A9B164BB85D64F6DEDD29E33CFA`
- Installed on 2026-12-03, `NereusSDR --version` reports
  `NereusSDR 2026.12.3`.
- Installed hashes:
  - `NereusSDR.exe`: `D8E47D55D602E6CD2F8C95347A3BF63251BDABE8D636985B679D4A6CD4C2111E`
  - `NereusSDRLib.dll`: `723CBE8E9A53F987F60FDE72F5D050CED21F97D077275DED140F7FEEED8DE7E1`
  - `NereusCore.dll`: `77725A0AEBF05271AE74904C6F3C14F66A623D34DAD8317C06719D837B9EED86`
- Visual check after install: the **PALSTAR HF-AUTO** and **WaveNode**
  helper containers render their proper faces (no placeholder headers) and the
  WD5Y helper strips are present.
- The installer carries the WD5Y helper set (WaveNode USB, HF-Auto Controller,
  HF-Auto MMIO, SDR Scripts), the Thetis container files, the dat bridge and
  the DFNR runtime.
- Desktop shortcut: `NereusSDR 2026.12.3`.
- Source-bin shortcut: `NereusSDR 2026.12.3 (src bin)` →
  `C:\NereusSDR_2026-12-03\src\bin`.
- Classic solution: `NereusSDR-2026-12-03.sln` in
  `C:\NereusSDR_2026-12-03`.
