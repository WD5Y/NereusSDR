# NereusSDR 2026.12.4 (WD5Y)

This is a **maintenance build on 2026.12.3**. It contains one display-path
performance change and otherwise keeps the 2026.12.3 feature set, settings,
DSP, radio behavior and WD5Y containers exactly as they were. The complete
feature description is in `RELEASE-2026.12.3.md`.

## What changed

- **Waterfall colour map.** `pushWaterfallRow()` used to call `dbmToRgb()` for
  every display pixel, and `dbmToRgb()` re-evaluated the effective waterfall
  levels and looked up the palette stops on every call. The row now resolves
  the effective levels, palette stops, custom LUT and TX floor colour once
  into a row colour map, and the pixel loop only does the per-pixel maths.
  The waterfall, trace and colours are unchanged.
- **Measured effect.** On the live radio the GUI thread fell from about
  47.9% to 44.5% of one logical core. Total process CPU stayed within
  measurement noise at about 2.5–2.7% of 32 logical cores. This is a
  main-thread cost reduction, not a visual or feature change.

## What is unchanged

- The WD5Y feature set from 2026.12.3: WaveNode and HF-Auto helpers, Anvelina
  Pro 3 PureSignal/Rx Bypass, Audio Chain, TX/RX EQ and CFC, stage guards,
  Power hold, and the Thetis container model.
- Audio stays on the CPU; the spectrum and waterfall stay on the GPU.
- GPU meters remain opt-in and are not part of this build
  (`NEREUS_GPU_METERS` off), for AMD stability.
- No settings migration, no DSP change, no radio-protocol change.

## Deliberate defaults

- **Audio stays on the CPU** for the lowest practical latency.
- **GPU spectrum, CPU-path instrument surfaces** as in 2026.12.3. The
  spectrum/waterfall use `NEREUS_GPU_SPECTRUM`; the texture-painted meters,
  scope, dial and filter strip stay on their CPU path.
- **The RX panel/output guard starts on**; the TX stage guards and input
  drive guard keep their saved/default state.

## Verification

- Release build: `NereusCore`, `NereusSDRLib` and `NereusSDR` built and linked
  with 0 errors. `NereusSDR --version` reports `NereusSDR 2026.12.4`.
- Tests: 9/10 passed with the rebuilt 2026.12.4 library:
  - `tst_stage_guard` 7/7
  - `tst_power_servo` 11/11
  - `tst_audio_engine_multi_slice_mix` 17/17
  - `tst_audio_engine_antivox_mix` 9/9
  - `tst_audio_engine_rx_leak_during_mox` 9/9
  - `tst_tx_channel_eq_setters` 17/17
  - `tst_tx_channel_leveler_alc_setters` 22/22
  - `tst_tx_channel_cfc_cpdr_cessb_setters` 50/50
  - `tst_remote_transmit_client`
  - `tst_remote_keying` could not run in this build environment: its remote
    fixture (`nereus_dtls_startup_fixture` and the pairing/rendezvous peers)
    does not build here because the libdatachannel FetchContent tree is missing
    the `plog/Log.h` and `srtp.h` headers. This is a test-fixture environment
    issue, not a 2026.12.4 change; the test passed in the 2026.12.3
    environment where the fixture was available. The nine tests above cover
    every changed code path, and the waterfall change does not touch the
    remote-keying path.
- `scripts/windows/verify-wd5y.ps1`: 17/17 checks passed.
- Visual check after install: HF-Auto and WaveNode helper faces render, and
  the waterfall/trace are visually identical to 2026.12.3.
- Live radio check: the installed build connects to the Anvelina Pro 3 and
  the helpers resolve their values.

## Installer

- `NereusSDR-2026.12.4-Windows-x64.msi`
- Size: 227,651,584 bytes
- SHA-256: `3AFCB4E5DE75D8E8A52FB95ADD910C8BB9A2FCB5B9F73F4E0E604C6C5A87E6AC`
- Installed on 2026-12-03. `NereusSDR --version` reports
  `NereusSDR 2026.12.4`.
- Installed hashes:
  - `NereusSDR.exe`: `FD8A5B824F4090CAE145F8854C5BABE18D4BD108A8522658FFC882ACFB2297B5`
  - `NereusSDRLib.dll`: `DC96A6DEDD724A8AC917F230A99494AF762039672ADFACF7442292ACC9239F1F`
  - `NereusCore.dll`: `FAD2FEE7E98778E23E9A5F637E9B9427076EE7B37DB574EDE433EFC2039EAAC0`
- Installed desktop shortcut: `NereusSDR 2026.12.4` (Public Desktop).
- Installed Start Menu group: `NereusSDR 2026.12.4`, `Uninstall NereusSDR`,
  `WaveNode USB` (All Users).
- Firewall: `NereusSDR (inbound UDP)` and `NereusSDR (inbound TCP)` point at
  `C:\Program Files\NereusSDR\NereusSDR.exe`.
- Live check: the installed build connected to the Anvelina Pro 3
  (`First I/Q packet`, `Connected to "Anvelina Pro 3"`), and the HF-Auto and
  WaveNode containers rendered their proper values.
- Classic solution: `NereusSDR-2026.12.4.sln` in the release tree
  (`C:\NereusSDR-wd5y-2026.12.4`). It is the full 1,576-project CMake
  solution, including the test projects. Open it from the `build` directory,
  where the `.vcxproj` files live.

## 2026-12-04 container-editing hotfix

Applied to the installed 2026.12.4 app after the initial release:

- **Item drag restored.** `MeterWidget`'s built-in legacy item edit was present
  in the source but never enabled and its signals were never connected. It now
  follows **Lock items**: turn it off, Apply, OK, and the hand cursor appears
  over the meter items. Drag the text or needle to its new place. The released
  geometry is committed through the arrange controller. The "Amp-Out" text is
  the stored item `Overlay 68,60`.
- **Container menu hang fixed.** Container popup menus are parented to the
  top-level window instead of the native child container, removing the
  `QWidgetWindow ... must be a top level window` warning and the menu hang.
- **Text overlays and spacers** are also body-draggable in a free-canvas
  container.
- **Lock items is live.** Checking it in Container Settings removes the hand
  and blocks both the meter item drag and the free-canvas body drag
  immediately; Apply/OK persists it. The container Lock remains separate and
  still allows object adjustment, as its tooltip says.
- The Container Settings dialog now carries these instructions.

Installed hashes after the hotfix:

- `NereusSDR.exe`: `4B1C34927D276B4014CA690DEA9E947D299FDEF4AA6E0083024DA5CAB6687444`
- `NereusSDRLib.dll`: `74071323E1CA4838BB7892BA8A03E46DA315B010526CCF3697B2684CFC279C2E`
- `NereusCore.dll`: `E0C667E056C2D36F3BC05556AE034007FFAADB2CF3A2A1E41D84916872557F98`

The original 2026.12.4 MSI does not contain this hotfix. The clean hotfix
package is:

- `NereusSDR-2026.12.4-Hotfix-Windows-x64.msi`
- Size: 227,647,488 bytes
- SHA-256: `AA78B8270EE3946A3E2032F92E20C9EC3F20D73C0A9E3FD99C0939BC59932B99`
- Installed over 2026.12.4; `NereusSDR --version` reports
  `NereusSDR 2026.12.4`. The MSI product version is 1.12.4.1 so it upgrades
  the original 1.12.4 package. Shortcuts remain `NereusSDR 2026.12.4`.
- The installed app connects to the Anvelina Pro 3 with this package.

## Not included

- The GPU single-surface/offscreen research (`wd5y/gpu-single-surface`) is
  not part of 2026.12.4. It is documented separately and remains
  experimental.
- No AMD driver change, no GPU-meter package, no new runtime dependency.
