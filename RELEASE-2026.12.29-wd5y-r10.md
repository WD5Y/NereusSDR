# NereusSDR 2026.12.29-wd5y-r10 - IMD3 startup consistency and TX ATT readout

Continues **2026.12.29-wd5y-r9**. Display `2026.12.29-wd5y-r10`; MSI product
version `1.12.29.10`. All earlier tags, artifacts and settings remain
preserved. Receive-only; schema remains v11.

## Change

- **IMD3 measurements start off with every launch.** The panadapter's
  two-tone IMD3/IMD5 header rail, the RF-spectrum overlay, the PureSignal
  applet button, the TxApplet button and the PureSignal Bench checkbox now
  all start off and follow one live coordinator flag. A previous session's
  saved `puresignal/showTwoToneMeasurements=True` no longer opens the
  measurement header while the IMD3 button is unselected. Toggling IMD3
  from any of those controls updates the coordinator and all of them stay in
  sync during the session.
- **PureSignal applet TX ATT readout.** While PureSignal is engaged
  (PS-A enabled, PS active, correction applied or engine active) the applet
  shows one compact line: `Auto-ATT: ON · TX ATT: 0 dB`. `ON/OFF` is the
  Auto-Attenuate setting and the dB value is the current TX step attenuation
  (`ATT on TX`, Setup > Transmit > Power). It updates from the mirrored
  StepAttenuatorFacade and hides when PureSignal is idle, so the idle applet
  stays uncluttered. Tooltip names the stock feedback target (152.293,
  green range 129-181).
- **Safe TX ATT refresh at PS-A start and persistence after unkey.**
  `StepAttenuatorController::setPsActive(true)` now re-publishes the TX ATT
  readback (`attOnTxEnabled`, `attOnTxValue`, `forceAttWhenPsOff`) so a UI
  showing the forced 31 dB from "Force ATT on TX to 31 when PS-A is off"
  resyncs when PS-A engages. This is readback-only: it never changes the
  stored value, never pushes attenuation to the radio and never changes the
  force-31 safety gate. On the TX to RX transition the controller now
  schedules its debounced settings save so the settled per-band TX ATT
  (for example the 31 to 0 dB Auto-Attenuate result) is on disk for the
  next launch instead of reloading the older value.
- **Calibration engine unchanged.** WDSP 2.2.0 NURBS fitting, correction
  acceptance, stock Auto-Attenuate target (152.293, green 129-181),
  Auto-tune IMD3, PS-A demand mode and settings schema remain unchanged.
  Attribution remains **Warren Pratt (NR0V)** and WDSP contributors for the
  engine, **Richard Samphire (MW0LGE)** and Thetis contributors for the host
  logic, **Yurij (EU2AV)** for the optional Anvelina feedback-target
  experiment, and **J.J. Boyd (KG4VCF)** / Nereus contributors for host
  integration.

## Verification

- `tst_applet_ps_wiring`: the compact Auto-ATT / TX ATT line appears only
  when PureSignal is engaged, reflects the Auto-Attenuate setting, and
  hides again when idle.
- `tst_imd_rail_controls`: a saved True does not restore the IMD3
  measurement header at startup; runtime toggles still update Bench, rail
  and every pan.
- `tst_psform`, `tst_puresignal_refresh_state`, `tst_puresignal_coordinator`
  and `tst_ps3_lifecycle` pass unchanged.
- Focused TX step-attenuator tests pass; overlay verification re-exported
  for `2026.12.29-wd5y-r10`.
