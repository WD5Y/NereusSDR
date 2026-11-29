# Stage guards — per-stage level protection (2026.11.29)

## Current state (11.28)

- The RX guard is one trim: it ratchets the graphic-EQ **preamp** down
  (`RxChannel::setEqPreampTrimDb`) from the post-EQ audio peak. Other RX stages
  are untouched.
- The TX guard is a slow input ALC on the **mic/panel drive**
  (`TxChannel::setAutoDriveTrimDb`) plus the output safety. It does not correct
  EQ, CFC, COMP, ALC or the leveler individually.
- Both use attack/release presets and a Test/Reset control, and never change
  the saved settings.

## Goal

A guard **between each controllable stage**, using one uniform policy, so only
the stages that are actually overdriving are trimmed. The operator's saved
settings stay untouched; the guard applies temporary trims that are removed
when the stage is no longer hot or the guard is off.

## Stages

### TX (WDSP TXA chain)

| Stage | Meter | Temporary control |
| --- | --- | --- |
| Input/mic panel | `TXA_MIC_PK` | `setAutoDriveTrimDb` (existing drive trim) |
| EQ | `TXA_EQ_PK` | EQ preamp (`setTxEqGraph10` preamp + trim) |
| CFC | `TXA_CFC_PK` | `setTxCfcPrecompDb` (pre-comp gain) |
| COMP | `TXA_COMP_PK` | `setTxCpdrGainDb` (compressor gain) |
| ALC | `TXA_ALC_PK` | `setTxAlcMaxGainDb` (ALC top) |
| Leveler | `TXA_LVLR_PK` | `setTxLevelerTopDb` (leveler top) |
| Output safety | existing TX output safety | not a stage guard |

The stage order is the WDSP order; a guard on an earlier stage is not undone by
a later stage's ALC because each guard targets that stage's own meter and has
its own hysteresis.

### RX

| Stage | Meter | Temporary control |
| --- | --- | --- |
| EQ | post-EQ audio peak (existing `m_rxEqLevelHoldDb`) | `setEqPreampTrimDb` (existing) |
| Panel/output | post-panel peak (existing peak) | AF/panel gain trim (new, temporary) |
| AGC | existing signal/AGC level | AGC max/fixed gain (optional, off by default) |

The RX chain has fewer independent gain stages than TX; the EQ and panel stages
are the meaningful guard points. AGC is listed but disabled by default so the
guard never fights the operator's AGC.

## Uniform policy

- **Ceiling**: -3 dBFS per stage by default (configurable per stage).
- **Attack**: 1 dB step, confirm 2–3 polls, step interval from the existing
  attack presets.
- **Release**: after a 3 s hold, 1 dB/s from the existing release presets.
- **Range**: 0 to -12 dB per stage (input drive may go to -24 dB, as today).
- **Only hot stages move**; a stage below its ceiling holds its trim until the
  release timer expires.
- **Ordering**: stages are evaluated in chain order; a guard never raises a
  stage, only trims it, so the chain cannot pump.
- **Test/Reset**: applies a temporary trim to every enabled stage for the test
  window, then releases; Reset clears all trims at once.

## Implementation

1. `core/StageGuard.{h,cpp}` — pure logic: ceiling, attack/release, hot
   confirmation, `step(peakDb, nowMs)` returning the new trim. Unit-tested
   without WDSP.
2. `core/StageGuardBank.{h,cpp}` — a list of stages, each with a meter getter
   and a trim setter; runs every meter poll.
3. TX: wire the deferred meters (`getEqMeter`, `getCfcMeter`, `getCompMeter`,
   `getLvlrMeter`) to `GetTXAMeter`, and add temporary per-stage trims applied
   on top of the user's values (input drive, EQ preamp, CFC precomp, CPDR gain,
   ALC top, leveler top).
4. RX: move the existing EQ guard into the bank and add the panel trim.
5. UI: Audio Chain dialog gains a **Stage guards** section: master enable,
   per-stage checkboxes and ceilings, shared attack/release (existing presets).
6. Tests:
   - `tst_stage_guard`: attack/release, ceiling, hysteresis, only-hot-stage.
   - `tst_stage_guard_tx`: synthetic stage peaks, assert only the overdriving
     stage's trim changes and saved values are untouched.
   - Existing RX/TX guard tests updated for the bank.

## Risks and guardrails

- Do not raise a stage; guards only trim.
- Never write the saved settings; every change is a temporary trim layered on
  top.
- A stage whose meter is unavailable is skipped, never guessed.
- ALC and the leveler are always-on in WDSP; their guards adjust their top/max
  gain, not their run flags.
- The output safety stays the final authority and is unchanged.

## 11.29 acceptance

- 11.28 remains untouched and installed until 11.29 is verified.
- Per-stage TX guards act independently on synthetic and live overdrive.
- RX keeps the EQ guard and gains the panel guard.
- All existing tests plus the new guard tests pass.
- The masked tuning fade and the AMD-safe GPU path from 11.28 remain.
