# NereusSDR release - revision 2026.11.28

Build of product version 2026.11.28, revision **2026.11.28**.
This note supersedes the 2026.11.27 build note; that one remains in
`archive/` as history.

## Carried forward from earlier revisions

These were already in the tree and are part of this build:

- **WDSP 2.11** â€” the updated DSP engine, including the xPA / PureSignal
  improvements (Pâ€‘TU) and Fixed Tune.
- Thetis OC matrix and N2ADR gating, helper containers.
- Recordings, voice keyer and DSR.
- RX/TX EQ preamp fix and the NR readouts.

## Highlights in this revision

### jjboyd screen/thread performance merge
- This revision merges the `claude-screen-thread-perf` work from
  `boydsoftprez/NereusSDR` (`6916e9dc8`, based on upstream `e56b3b44c`).
  The merge touches 103 files: the pan spectrum reduction pipeline, waterfall
  catch-up, GPU painted textures, bandwidth trace geometry, Roundtable tag
  repaint, S-meter texture surface, container background handling, and the
  34 new tests.
- All WD5Y additions are preserved: the audio chain inspector and RX/TX
  audio guards, AGC-T and placement work, WaveNode Output Spectrum, container
  helpers, and the WD5Y release records. The 2026.11.27 tree is untouched.

### Tuning without retune clicks

- The DDC stream centre no longer moves on every small tuning step. The slice
  shifts inside the stream window and the stream recentres only when it nears
  the edge (70% of the half window), so ordinary wheel tuning causes no
  hardware retune.
- A 120 ms click-free fade covers the demodulator phase step whenever the
  frequency changes; the audio returns as soon as tuning stops.

### Console GPU reading and System usage window
- The console now shows **CPU and GPU** side by side. The GPU figure is this
  process's busiest engine from the Windows GPU Engine counters (the source
  Task Manager uses); it reads 0% when the app is not using the GPU.
- **General Options -> Options** has a **Show process CPU / GPU usage...**
  button. It opens a once-a-second table of Process / PID / CPU% / GPU%,
  sorted by load, with NereusSDR itself always listed for reference.

### PureSignal on the Anvelina Pro 3
- The BYPS feedback path now uses the Thetis two-step relay sequence:
  a run-only high-priority packet latches the Alex relay before the keyed
  packet, so the amp feedback reaches the PureSignal receiver.
- Alex0 no longer carries the TR-relay bits on this board; they routed the
  RX path away from BYPS. Alex1 keeps the Thetis T/R status.
- HPF Bypass (Alex0 bit 12) is forced while PureSignal runs on this board,
  so the two HPF Bypass checkboxes do not have to be remembered.
- "Rx Bypass on Tx Auto" is applied at connect, so Ext 2 follows xPA even
  when xPA was already on before the saved state loaded.

### OC matrix persistence and identity
- The same radio can be reached by MAC (discovery) or by a saved
  `MANUAL:ip:port` entry. The connect path now adopts the discovered MAC for
  the session, and copies any missing per-radio values from the manual
  identity to the MAC once, so one identity owns the session's settings.
- OC loads adopt a non-empty pattern from the other identity when the current
  block has no pins (including a block that only holds the xPA flag).
- OC refuses to save before it has loaded.
- An all-zero pin matrix is never persisted unless it was a deliberate clear
  (Reset defaults only).
- The HL2 N2ADR reconciliation is gated to HL2-family boards. It could
  previously run on any board when the per-radio `n2adrFilter` key existed,
  clearing the whole OC matrix just by opening Setup.
- Pin edits and pin actions are ignored until the matrix has loaded.

### Thetis OC import
- TX/RX pin assignments imported from the Thetis database and verified
  band-for-band.
- Thetis pin-6 xPA flag (`chkPin6TXPAHF`) imported as
  `oc/extPa/txPin6 = True`; other pins remain off as in Thetis.
- Pin 6 TX key is on for 160, 80, 40, 20, 17, 15, 12, 10 and 6 m; off for
  60 m and 30 m (as in the Thetis database), and off for 2 m/XVTR.
- Pin actions default to MOX/Tune/TwoTone. Set pin 6 to **MOX** for a pure
  amplifier key line.

### WaveNode temperatures
- The WaveNode USB helper publishes Celsius and Fahrenheit for both sensors
  side by side (`xx.x C / yy.y F`), and its factor/offset edits stick when
  applied.
- The WaveNode container shows **Temp 1 C**, **Temp 1 F**, **Temp 2 C** and
  **Temp 2 F**. The Celsius bars use a 0-100 Â°C scale and the Fahrenheit bars
  0-200 Â°F; each bar's minimum and maximum can be set independently.
- Re-importing or resetting the helper containers rebuilds all four bars, so
  both units survive a reset.

### Helper endpoint binding safety
- WaveNode (`Zjjg`) and HF-Auto (`QxG4`) keep the same endpoint GUID when
  their helper is disabled and enabled again, instead of creating a new one.
- At startup, helper-container items whose saved endpoint GUID no longer
  exists are rebound to the live endpoint; a live custom binding is left
  alone. Power, SWR and temperature meters no longer go blank after a helper
  toggle or restart.

### CFC panel display controls
- The CFC config panel now matches the RX and TX EQ panels: **Follow filter
  edges** for both curves, a persisted manual **Range** while Follow is off,
  **Comp max** for the compression scale (bottom fixed at 0 dB, since
  compression amount is never negative), **Gain max/Gain min** for the
  post-EQ gain scale, and a **Show audio** overlay with a **Floor** and live
  audio-floor **dB** readout.
- **Show audio** also shows a live TX waveform strip between the two curves,
  with time on the X axis, so the compression and post-EQ effects can be
  seen in the time domain as well as the frequency domain.
- Fixed: the manual Range was sampled back from the graph at startup before
  the Follow state had loaded, so it could be replaced by the filter range
  and the top band point appeared stuck at its last setting. The manual
  Range now survives dialog close and app restart, and Follow off restores
  it exactly.

### WaveNode output spectrum
- The WaveNode container now has a centred **Output-Spectrum** button. It
  opens a movable, pinnable container showing the selected WN-2 high-speed
  input as a spectrum centred on 0 Hz, so the signal and its IMD products
  are symmetric around the carrier.
- Controls: a Hz **Span** spin (1-40 kHz, centred on 0 Hz), input **Ch. 1/2**,
  WN-2 sampling **Range** (High 0-10 W, Med 0-150 W, Low 0-2400 W), a
  **Floor** from -100 to -40 dBc for low-IMD viewing, **Average**, **Peak
  hold** with Reset, **Pause**, and a two-tone **Demo**. A **Rate** spin
  (20-100 ksps, default 40) trims the frequency axis to the fast sampler,
  and a **Peak xx kHz** readout identifies the strongest tone.
- The button is checked while the panel is shown and unchecked when it is
  hidden; the panel's position, size and settings persist across restarts.
- The display continues with the amplifier off: the WN-2 input is sampled
  continuously, so it still shows the exciter/through signal.
- WaveNodeUsb now forwards the 1050-byte fast-sample frames (1045 samples)
  as `WNFS` UDP on port 9390, and accepts `FAST`, `SCOPE`, `CHANNEL` and
  `RANGE` commands; the panel sends them automatically.

### Output spectrum hold, range warnings and re-arm (2026-11-23 update)
- **Hold** captures the transmitted waveform: it clears at the key, follows
  the signal while keyed (or during TX/N), then freezes at unkey and stays
  until the next transmission or Reset. Peak hold works alongside it and the
  two clear together on key.
- The caption now explains a flat trace instead of leaving it silent:
  `OVER RANGE (select Med/Low)` when the measured power exceeds the selected
  scale, and `NO SIGNAL for this range (select Med/Low)` when the frame's
  sample spread is one count or less. Either turns the caption amber.
- Stale-frame watchdog: after 3 seconds with no `WNFS` frame the panel drops
  back to waiting and re-sends `SCOPE=1; FAST=1; CHANNEL=n; RANGE=n`, so a
  WaveNodeUsb restart or a stalled USB stream re-arms itself.
- The eight-bit fast sampler gives roughly 240 steps per range, so the useful
  band is about High 2-10 W, Med 20-150 W, Low 300-2400 W. Purity/IMD work
  belongs at 5-10 W on High; 15 W needs Med and is coarse.

### Output spectrum key-up burst (2026-11-26 update)
- Hold and Peak hold no longer freeze the DC/noise burst at the start of a
  transmission. The capture waits 500 ms after the key, then rejects any
  frame whose energy is still DC-dominated or whose lobe fills more than half
  the span; bin 0 follows the live frame instead of being max-held, so a
  start-up needle cannot remain for the whole PTT. The Peak readout ignores
  the DC bin. Very short transmissions (under half a second) may capture
  nothing.
- A frame that is no signal for the selected range (sample spread of one
  count or less) or that carries a long flat/marker burst is kept out of the
  holds too, so a mid-transmission marker frame can no longer comb the held
  trace.

### Output spectrum view by mode (2026-11-26 update)
- A **View** selector offers **Auto (mode)**, **Centered** and **One-sided**.
  Auto centres AM/CW, puts the carrier at the left edge for USB (0..+span)
  and at the right edge for LSB (-span..0). One-sided shows the real sideband
  instead of mirroring it into a false second side; Centered keeps the old
  symmetric view. The Peak readout follows the side, and the choice persists.

### TX audio check (TX/N) convenience
- Selecting TX/N lifts **display duplex** for the duration of the check
  (without saving that change) before the panadapter takes the transmit view,
  so the transmit trace and waterfall appear; DUP returns to the operator's
  setting when TX/Y comes back.
- MON is never touched: it keeps whatever on/off position the operator set,
  through the check and after it, exactly as in Thetis.
- A red strip appears in the TX applet while the check runs: no RF,
  MOX/PTT/VOX blocked, enable MON to hear it, press TX/N for TX/Y.

### Rx Bypass on Tx Auto
- New checkbox on Setup Ã¢â€ â€™ Hardware Ã¢â€ â€™ Antenna: while checked, **Ext 2 on TX**
  follows xPA (on with xPA, off without). Applied at connect and on every xPA
  change; persisted per radio.

### TX stage badges
- Live badges under LEV / EQ / CFC / TX-Y: leveler (COMP) gain reduction,
  post-EQ level, CFC gain reduction and ALC gain reduction.
- Yellow = low drive, green = good, red = overdriven; `--` when the stage is
  off or not keyed.
- Clicking a badge opens the matching editor or Setup Ã¢â€ â€™ DSP Ã¢â€ â€™ AGC/ALC
  (TX Leveler / TX ALC).

### RX EQ badges and editing
- **BOOST** badge: largest boost in the RX EQ curve (headroom).
- **LVL** badge: live peak after the RX EQ stage (10 Hz), with a slow
  peak-hold.
- **Follow filter edges** on both TX and RX EQ panels, visible in Graphic and
  Parametric modes. It replaces the range with the live filter skirts and
  rescales every band proportionally, at 10 updates/second; unticking restores
  the pre-follow range/layout. Follow-on/off ranges are persisted.
- **Range** group appears only when Follow is off.
- **Live floor** readout beside Floor (10th percentile of the drawn spectrum).
- Live EQ pushes are coalesced to 70 ms; waveform refresh is 50 ms.

### EQ and CFC live-audio hold (2026-11-26 update)
- The RX EQ, TX EQ and CFC dialogs' live audio overlays gain a **Hold**
  checkbox and an adjustable **decay** (0-60 dB/s; 0 keeps the peaks), so a
  narrow EQ or CFC notch stays visible between speech peaks. The held trace
  is drawn above the live fill and uses the same frequency and dBFS axes as
  the curve, so Follow/manual span and Floor changes apply to both.
- The overlays take each channel's real DSP sample rate (RX 48 kHz, TX 96 kHz)
  instead of a fixed number, with an 8-192 kHz sanity clamp, so a future
  engine or mode rate cannot silently mis-scale the frequency axis.
- The dialogs' gain scale allows cuts only when **Gain min** is below 0 dB;
  a 0 dB minimum permits boosts alone, which reads as a flat, ineffective EQ.

### TX/N transmit meters (2026-11-26 update)
- TX audio check now drives the transmit meter poller, so the Phone/CW
  Compression gauge and the other transmit meters work in TX/N exactly as in
  TX/Y. MON is never switched by the check.

### TX audio REC/PLAY (2026-11-26 update)
- PLAY now plays through the audio engine's local speaker slot, the same
  output as RX and MON, instead of Qt's default WDM endpoint. When the ASIO
  client owns the interface, a second WDM stream opens but stays silent; the
  engine path is the one that is heard. The engine's playback feed ends the
  clip and reports it, which re-enables PLAY. A clip-length watchdog remains
  on the fallback (no-engine) path.
- Playback logs the file and clip length it sends to the engine.
- PLAY is a checkable button now: it lights red while the clip plays, releases
  itself at the end, and a second click stops the clip.
- After a restart PLAY falls back to the newest `tx-audio-*.wav` in
  `Music/NereusSDR`, so the last recording stays playable across sessions.
  Empty or header-only clips are skipped, and REC then PLAY closes the
  recording first so the clip just made is the one that plays.

### Audio chain inspector and audio-path fixes (2026-11-27 update)
- The RX and TX applets gain a **STG** button that opens the Audio Chain
  inspector: every stage in signal order with a live meter and its current
  setting. TX shows mic/EQ/leveler/CFC/ALC/output; RX shows NB/NB2, SNB, ANF,
  the active NR slot, bandpass, AGC, RX EQ, APF, Dolly, AF and master. Off or
  inactive stages are dimmed; the meters change nothing. The Placement group
  can move only the stages that have a second call site, and RX EQ moves at the
  next unkey.
- The four deferred WDSP TX meters (EQ, leveler, CFC, compressor) are now
  real instead of returning 0.
- **VAX/PC TX gain** is applied to the VAX TX pull (it was stored but unused).
- **TX DEXP** applies WDSP's expanded audio to the transmit block, as Thetis
  does; with only VOX running the audio is untouched.
- APF (CW audio peak filter) is shown in the chain (it was already wired).

### AGC and audio chain levels (2026-11-27 update)
- AGC-T no longer defaults to the -20 dBu placeholder (which held the AGC
  at its 90 dB ceiling at ordinary signals). The default and the UI reset
  are -100 dBm, and saved values in the old placeholder range migrate once.
- Auto AGC-T now applies threshold = measured noise floor + offset; before it
  only displayed the floor. Its own threshold writes no longer switch AUTO
  off, so AUTO stays lit.
- The RX chain window now reads true dBFS probes after SNB, the pre-AGC NR
  and bandpass, AGC, the post-AGC NR and bandpass, RX EQ, APF and the output
  resampler. Off stages show no level; the AGC row shows the applied gain and
  the AUTO floor/offset.
- Auto AGC-T applies the 4096-referred measured floor with a 1 Hz update and a
  2 dB deadband, plus an adjustable **Floor cal** (default +7 dB) and the
  operator's **± Offset** (20 dB). The floor cal is the Nereus estimator's
  display-referred correction; it is incremental at 1 dB from the RX applet and
  Setup. The tick starts after the window and radio are up.
- Auto AGC-T has a **single writer**: publishing the measured floor calls the
  calibrated, hysteresis-gated threshold, and the old 500 ms path no longer
  recomputes it without the calibration. That duplicate writer flipped the
  threshold by 20 dB on alternate ticks — the remaining AUTO pumping.
- The AGC-T and RF/top sliders and their numbers now follow every AUTO update.
  The old shared one-second display throttle could consume the window on the
  AGC-T write and starve the RF/top write, so one or both looked frozen.
  While AUTO is on, both sliders are display-only (disabled) and still follow
  the values; click AUTO off to take manual control. CAL and the Setup
  ± Offset remain adjustable while AUTO is on.
- Click (or right-click) the live `NF · cal · offset` line to open
  **Setup → DSP → AGC/ALC** and adjust the ± Offset; the AGC-T slider and
  AUTO button right-click use the same shortcut.
- The chain row shows the same calibrated floor, cal and offset the threshold
  is built from (`NF · cal · offset`), so the numbers add up and 1 dB nudges
  move the sliders immediately.
- **Master volume ships at 50%**, matching Thetis's Master AF 50 (the old
  title-bar default was 100%, and an older profile could hold 25%). Saved
  levels are untouched.

### TX stage display and drive guard (2026-11-28 update)
- The TX applet's **LEV/CFC/ALC** badges are labelled **GR** (gain reduction);
  the **EQ** badge remains a level. The TX chain window adds the **PROC / COMP**
  stage and marks the TX output **CLIP** at full scale.
- A **drive guard** (TX chain window checkbox, default on) rides a temporary
  mic/panel trim of 0 to −24 dB: an input ALC on the mic meter plus a final
  output/ALC safety. It only attenuates; the saved mic gain and the
  EQ/CFC/PROC settings are untouched. It ratchets down and holds the clean
  drive while keyed. An **Attack** preset (Fast 100 ms / **Normal 250 ms** /
  Slow 500 ms) sets the step interval, and a **Release** preset (Fast 1 s /
  **Normal 3 s** / Slow 10 s / Hold) sets how long a genuinely weaker signal
  must persist before it recovers; Reset (or a mic-gain change) still releases
  it immediately. TX
  waits at least 10 s while keyed so syllable gaps cannot pump, releases after
  unkey, and in TX audio check (no RF) silence releases after the preset hold.
  The output row shows `GUARD −x dB`; the applet's STG button
  changes colour — red while correcting, green once settled, normal when
  idle — and the TX profile row carries a matching `GUARD` pill.
- **RX audio guard** (RX chain window checkbox, default on): ratchets the
  graphic-EQ or parametric preamp down by 0 to −12 dB when the post-EQ audio
  reaches full scale. The saved curve and the AF/master settings are untouched.
  The same **Attack** and **Release** presets control the step interval and
  recovery (defaults **Normal 250 ms** and **Normal 3 s**): the untrimmed
  signal is estimated by adding the trim back, so a genuinely weaker
  signal recovers at 1 dB/s while a still-loud one never releases. Test −6 dB
  and Reset are beside the checkbox, the RX EQ row shows `GUARD −x dB`, and
  both the RX EQ badge row and the STG button show the guard state (dim idle,
  red correcting, green holding).
- **RX EQ placement**: the Receive Audio Chain window's Placement group
  selects Post-AGC (default) or Pre-AGC. The move is queued and applied on the
  next unkey, so the AGC operating point cannot shift mid-signal. The RX EQ
  meter follows the stage in either position.
- **NR placement**: the same group selects Pre-AGC or Post-AGC for the active
  NR1/NR2/NR3 stage (live); each module keeps its own stored position. The
  Reset button returns RX EQ and the active NR stage to Post-AGC.
- CFC placement is not exposed: the WDSP TX chain has one CFC call site, so
  selecting the other position would silently disable CFC.

### Build and packaging
- Combined solution: `build\NereusSDR.sln` (34 CMake projects + helpers),
  generated from the CMake `.slnx`; Release x64 build.
- Installer: `src\bin\Installers\NereusSDR-2026.11.28-Windows-x64.msi`.
  Shortcuts carry **NereusSDR 2026.11.28**; installer metadata remains
  ProductVersion 1.11.2 / DisplayVersion 1.11.2.
- The packager now derives the revision and the shortcut name from the
  product version, not the dated tree folder name.

## Tree layout

- Current revision: `C:\NereusSDR_2026-11-28`
  - solution: `build\NereusSDR.sln`
  - binary: `build\Release\NereusSDR.exe`
  - installer: `src\bin\Installers\NereusSDR-2026.11.28-Windows-x64.msi`
- Development tree: `C:\NereusSDR-dev-2026-11-27` (existing isolated
  `--profile dev`); the 2026.11.28 dev tree is the next step.
- Verified install: `C:\Program Files\NereusSDR` (MSI 2026.11.28, hash-checked).
- Prior install artifact: archived `NereusSDR-2026.11.20-Windows-x64.msi`;
  the old tree was renamed into this revision.
- Historical notes: `archive\`.
- Historical snapshots: `SNAPSHOT-*`.

## Installer verification

- MSI bytes: `239,775,744`
- MSI SHA-256: `BC94D4F43EC5FE8C8A51EF8376368F4CBDB2AEEA7C67910EFA93EBDBA55B6811`
- Exe SHA-256: `E79DF45F85089C7B8FBE3B1B6953CE19A177F0A1A7C14466B39BECBBA8FE960D`
- Lib SHA-256: `57C61E05D9D808E6016C36B30C869E4AA52FEA990959C4EAEC852939BA53F6A2`
- Core SHA-256: `EF30CB99CE97639B92D5C0907F3962B18D097053F9ED4B4ED83182D00DBEA524`
- Helper SHA-256: `B937C4B1561C28D9CB33760E6B113DD720BC6E112E2E0102162AB2655AD94909`

### GPU path on AMD (fixed and enabled)

The GPU path is enabled by default: GPU spectrum/waterfall, GPU meters and the
GPU filter strip. On the development machine's AMD Radeon RX 9060 XT
(Adrenalin 26.11.2, 32.0.32029.2010) the fault was AMD's D3D11 driver
(`amdxx64.dll`, `d3d11!UpdateSubresource`) when the static/dynamic overlay
textures uploaded in the very first GPU frame. The fix primes one frame: the
overlay layers upload from the second frame, and the filter pane and meter
surfaces defer their first paint to the next event-loop turn. The installed
build runs with the 3D engine active (the console GPU badge shows it).

The texture-painted instrument surfaces (modulation meters, the SSB scope and
the main panel's S-meter dial) remain on the CPU on Windows: several of those
QRhiWidgets still fault on this driver. Other platforms keep them on the GPU.
The full dump and stack remain in `QTBUG-2026.11.28-AMD-QRhiWidget-crash.md`
for the remaining upstream fix.

A CPU-render fallback installer is kept as
`NereusSDR-2026.11.28-CPU-stable-Windows-x64.msi`. The earlier GPU-test
installer is superseded and can be deleted.

- Built 2026-11-28 from the `NereusSDR.sln` Release x64 build (all 34
  projects). The installer stays local.

## WD5Y addition record

For the complete WD5Y addition list across Thetis and Nereus â€” the 2023â€“2026
Thetis work, the HF-Auto/WaveNode hand-offs and every Nereus commit â€” see
[`WD5Y-README.md`](WD5Y-README.md).
















