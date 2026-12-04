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
- Tests: **10/10 passed** with the rebuilt 2026.12.4 library, with the test
  suite enabled (`-DNEREUS_BUILD_TESTS=ON`):
  - `tst_stage_guard` 7/7
  - `tst_power_servo` 11/11
  - `tst_audio_engine_multi_slice_mix` 17/17
  - `tst_audio_engine_antivox_mix` 9/9
  - `tst_audio_engine_rx_leak_during_mox` 9/9
  - `tst_tx_channel_eq_setters` 17/17
  - `tst_tx_channel_leveler_alc_setters` 22/22
  - `tst_tx_channel_cfc_cpdr_cessb_setters` 50/50
  - `tst_remote_transmit_client` passed (0.60 s)
  - `tst_remote_keying` passed (16.16 s) with its DTLS/Juice fixtures
  - The earlier remote-keying limitation was the opt-in test suite not being
    configured (`NEREUS_BUILD_TESTS=OFF`) plus a stale dependency state. With
    tests enabled and the libdatachannel/plog/libsrtp headers present, the
    fixture builds and the test runs green.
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
- Classic solution: `build\NereusSDR-2026.12.4.sln` (and
  `build\NereusSDR-2026.12.4.slnx` for Visual Studio 2026) is the full
  1,576-project CMake solution, including the test projects. The project
  files live in `build\`; the copy at the release root is an archival copy.
  The regenerated `build\NereusSDR.sln` follows the cache and drops the test
  projects when the release cache is tests-off.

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

Installed hashes after the container-editing hotfix (superseded by the IMD3
build below):

- `NereusSDR.exe`: `4B1C34927D276B4014CA690DEA9E947D299FDEF4AA6E0083024DA5CAB6687444`
- `NereusSDRLib.dll`: `74071323E1CA4838BB7892BA8A03E46DA315B010526CCF3697B2684CFC279C2E`
- `NereusCore.dll`: `E0C667E056C2D36F3BC05556AE034007FFAADB2CF3A2A1E41D84916872557F98`

The original 2026.12.4 MSI does not contain these fixes. The current hotfix
package includes the container-editing fixes, the IMD3 overlay and the
Quality/Shoulder selector:

- `NereusSDR-2026.12.4-Hotfix-Windows-x64.msi`
- Size: 227,655,680 bytes
- SHA-256: `2D9B09518A5DCE825EA46E4C59596ABE9F699962E2658884E552E06CF930C0E7`
- Installed over 2026.12.4; `NereusSDR --version` reports
  `NereusSDR 2026.12.4`. The MSI product version is 1.12.4.3 so it upgrades
  the original 1.12.4, 1.12.4.1 and 1.12.4.2 packages. Shortcuts remain
  `NereusSDR 2026.12.4`.
- The installed app connects to the Anvelina Pro 3 with this package.

## 2026-12-04 Output Spectrum IMD3 overlay

Added to the installed 2026.12.4 app; no version bump.

- **IMD3 monitor on the WaveNode Output Spectrum.** A new **IMD3** checkbox
  (on by default) draws a magenta `IMD3 -xx.x dBc` summary in the corner of
  the plot and a labelled marker at each third-order product, `2f1 - f2` and
  `2f2 - f1`. The summary is the worse of the two products, relative to the
  stronger tone.
- **Overlay only.** The spectrum trace, its data path and the dBc scale are
  not modified; the markers and summary are painted on top. The summary sits
  on the side away from the carrier (LSB: left, USB/centred: right) so it
  does not cover the strongest part of the trace.
- **Follows the display.** The reading is measured from the trace that is
  actually drawn, so it follows **Live**, **Hold**, **Peak hold**,
  **Average**, **Floor** and the current **View** mapping. With Hold frozen,
  the reading and markers freeze with it.
- **Mode positions.** Markers use the same mapping as the trace. Auto places
  AM/CW at the centre and USB/LSB with 0 Hz at the left/right edge. For AM,
  choose **Centered** or **One-sided** in View as usual; the markers land at
  the corresponding positions.
- **Two-tone source.** The analyser finds the two strongest comparable tones
  in the display (the two-tone test or Demo). **Demo** now generates real
  IMD3 products at 0.7 and 1.6 kHz (about -29 / -36 dBc) so the overlay can
  be checked without transmitting.
- **Two-tone only.** IMD3 is a two-tone measurement. The overlay now uses the
  two-tone test's own frequencies (700/1900 by default) instead of guessing
  the two strongest peaks, so SSB voice cannot produce a false reading. It
  clears at key-down and during the settling window, and it shows no value
  for SSB/CW/voice.
- **Quality selector.** The IMD3 checkbox is now a **Quality** dropdown:
  **Auto / IMD3 / Shoulder / Off**. Auto shows IMD3 when the two-tone test is
  running and **Shoulder** otherwise. Shoulder is the worst out-of-band
  product just outside the TX filter passband, relative to the strongest
  in-band component; more negative is cleaner. It is the voice/CW/AM
  cleanliness number, and PS on/off at proper drive should lower it. The old
  setting migrates: `imd3=true` becomes Auto, `imd3=false` becomes Off.
- PureSignal needs enough drive to converge; at very low power it may not
  correct the amplifier. Measure the amplifier first with PS off, then enable
  PS at normal drive to see what it is correcting.
- Settings key: `wavenode/spectrum/quality`
  (legacy fallback: `wavenode/spectrum/imd3`).
- Verified live with Demo: summary -28.8 dBc; markers `2f1-f2 -28.8` at
  0.7 kHz and `2f2-f1 -35.5` at 1.6 kHz (LSB view).
- Tests on this final build: **10/10 passed**, including `tst_remote_keying`
  (16.25 s), with the test suite enabled and the release build restored to
  tests-off afterwards.

Installed hashes after the IMD3 and Quality/Shoulder additions:

- `NereusSDR.exe`: `BD3F24B0C0FD459A9978E56F8508BEB21571B4087374F4EC098D7AFDE77B1EE1`
- `NereusSDRLib.dll`: `6AE48D4B27FC2EEB3114759AE55ACDFCC6AD08DE3169515D89342FA0C273E343`
- `NereusCore.dll`: `B95F97F1AD76116441A2242BD6F7179ED01D7DF4E88C0F4E4293DF606F76097A`

## Pending upstream PRs

WD5Y work that is not in J.J. Boyd's `boydsoftprez/NereusSDR` yet is tracked in
[`docs/development/upstream-pr-backlog.md`](docs/development/upstream-pr-backlog.md).
In particular, **RX EQ is WD5Y-only** (`RxEqModel`, `RxEqDialog`,
`AudioEngine::sliceRxPeak` are absent upstream); the Audio Chain inspector
shows that row without a reading until an RX EQ PR lands.

## Not included

- The GPU single-surface/offscreen research (`wd5y/gpu-single-surface`) is
  not part of 2026.12.4. It is documented separately and remains
  experimental.
- No AMD driver change, no GPU-meter package, no new runtime dependency.
