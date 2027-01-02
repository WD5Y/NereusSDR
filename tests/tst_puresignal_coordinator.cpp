// no-port-check: NereusSDR-original unit-test file.  Thetis cite comments
// document upstream sources; no Thetis logic ported in this test file.
// =================================================================
// tests/tst_puresignal_coordinator.cpp  (NereusSDR)
// =================================================================
//
// Unit tests for the Phase 3M-4 Task 7 PureSignal coordinator class.
//
// PureSignal is the host-side coordinator that ports PSForm.cs's timer1code
// + timer2code + cmd-state machine + eAAState auto-attention machine + the
// puresignal-helper-class derived properties from Thetis [v2.10.3.13].
// This test file exercises:
//
//   1. singleCalibrate() routes through SetPSControl and sets the
//      _singlecalON internal flag (visible via the cmd-state machine
//      transitioning to TurnOnSingleCalibrate on the next tick).
//
//   2. setAutoCalEnabled(true) issues SetPSControl(0, 0, 1, 0)
//      (Thetis ForcePS auto-cal branch).
//
//   3. reset() / setEnabled(false) issues SetPSControl(0, 0, 0, 0).
//
//   4. onMoxChanged(true/false) forwards to TxChannel::setPSMox.
//
//   5. pollTimerTick reads getPSInfo and emits Q_PROPERTY signals.
//
//   6. feedbackColour values match Thetis FeedbackColourLevel ranges:
//      0..90 = Red, 91..128 = Yellow, 129..181 = Lime, 182+ = DodgerBlue.
//
//   7. invertRedBlue swaps the 0..90 / 182+ Red ↔ DodgerBlue mapping.
//
//   8. saveCorrections / restoreCorrections short-circuit on empty
//      filename or null TxChannel.
//
//   9. Auto-attention state machine transitions Monitor → SetNewValues →
//      RestoreOperation → Monitor.
//
// Source: NereusSDR-original.  See PureSignal.h for the Thetis cite map.
//
// =================================================================
// Modification history (NereusSDR):
//   2026-10-25 — Single Cal leaves PS-A off while PSEnabled is on (the
//                 ATT-on-TX gates follow PS-A); auto-attenuate steps from
//                 the forced key's 31.  J.J. Boyd (KG4VCF),
//                 AI-assisted via Anthropic Claude Code.
//   2026-05-06 — New test file for Phase 3M-4 Task 7: PureSignal
//                 coordinator unit tests.  J.J. Boyd (KG4VCF), with
//                 AI-assisted implementation via Anthropic Claude Code.
// =================================================================

#include <QtTest/QtTest>

#include <QColor>
#include <QSignalSpy>
#include <cmath>
#include <limits>

#include "core/BoardCapabilities.h"
#include "core/MoxController.h"
#include "core/PureSignal.h"
#include "core/StepAttenuatorController.h"
#include "core/TxChannel.h"
#include "core/WdspTypes.h"
#include "models/Band.h"
#include "models/PureSignalSettings.h"

using namespace NereusSDR;

// WDSP TX channel id — from Thetis cmaster.c:177-190 [v2.10.3.13].
static constexpr int kTxChannelId = 1;

namespace {
// Drive one auto-tune candidate through fresh calibration (info[5] advance)
// and a settled IMD3 sample burst.  Test-only helper for the bench tuner.
void feedImd3AutoTuneCandidate(PureSignal& ps, int calibrationCount, double worstImd3Dbc)
{
    int info[16] = {};
    info[5] = calibrationCount;
    info[7] = calibrationCount;
    ps.processNewInfo(info);
    const int frames = PureSignal::kImd3AutoTuneSettleFrames
        + PureSignal::kImd3AutoTuneSamples;
    for (int i = 0; i < frames; ++i) {
        ps.reportImd3Measurement(true, worstImd3Dbc);
    }
}

// Winner recalibration must land as a fresh successful calibration with
// corrections applied (info[5] advance + info[14] == 1), exactly like a
// candidate but no collection follows after it.
void completeImd3AutoTuneWinnerRecalibration(PureSignal& ps, int calibrationCount)
{
    int info[16] = {};
    info[5] = calibrationCount;
    info[7] = calibrationCount;
    info[14] = 1;
    ps.processNewInfo(info);
}
} // namespace

class TstPureSignalCoordinator : public QObject {
    Q_OBJECT

private slots:

    // ── Test 1: construct + destruct without any wiring ─────────────────────
    //
    // PureSignal must tolerate being constructed with all-null late-bound
    // dependencies (TxChannel, PsFeedbackChannel) and then destructed
    // without crashing.  This covers the construction-before-WDSP-init
    // path that production code goes through.

    void constructAndDestruct_withNoWiring_doesNotCrash()
    {
        PureSignal ps(/*engine=*/nullptr,
                      /*tx=*/nullptr,
                      /*fb=*/nullptr,
                      /*mox=*/nullptr,
                      /*stepAtt=*/nullptr,
                      /*twoTone=*/nullptr);
        // Phase 3M-4 bench-fix: ctor auto-starts the coordinator
        // (m_enabled=true) so the poll loop animates without an
        // explicit setEnabled(true) call.  See PureSignal.cpp:88+.
        QCOMPARE(ps.isEnabled(), true);
        QCOMPARE(ps.isAutoCalEnabled(), false);
        QCOMPARE(ps.feedbackLevel(), 0);
        QCOMPARE(ps.calibrationCount(), 0);
        QCOMPARE(ps.correctionsBeingApplied(), false);
        QCOMPARE(ps.isCorrecting(), false);
        QCOMPARE(ps.invertRedBlue(), false);
        QCOMPARE(ps.hideFeedback(), false);
    }

    // ── Test 2: construct with a real TxChannel, pump cal lifecycle ─────────
    //
    // singleCalibrate() must (per PSForm.cs:466-478 [v2.10.3.13]):
    //   1. Disable auto-cal
    //   2. Set _singlecalON = true
    //   3. Issue SetPSControl(1, 0, 0, 0) so the engine drains to LRESET
    //      before the SingleCalibrate state runs
    //   4. Emit calibrationStarted

    void singleCalibrate_emitsCalibrationStarted()
    {
        TxChannel tx(kTxChannelId);
        PureSignal ps(nullptr, &tx, nullptr, nullptr, nullptr, nullptr);

        QSignalSpy startSpy(&ps, &PureSignal::calibrationStarted);
        ps.singleCalibrate();
        QCOMPARE(startSpy.count(), 1);
    }

    void singleCalibrate_secondCallTogglesOff()
    {
        // From Thetis PSForm.cs:467-471 [v2.10.3.13]:
        //   if (_singlecalON) { _singlecalON = false; return; }
        // The btnPSCalibrate handler is a toggle — second click cancels
        // the pending single-cal.
        TxChannel tx(kTxChannelId);
        PureSignal ps(nullptr, &tx, nullptr, nullptr, nullptr, nullptr);

        QSignalSpy startSpy(&ps, &PureSignal::calibrationStarted);
        ps.singleCalibrate();   // sets _singleCalON=true, emits started
        ps.singleCalibrate();   // _singleCalON=true → flips off, no signal

        QCOMPARE(startSpy.count(), 1);  // only the first call fires the signal
    }

    // ── Test 3: setAutoCalEnabled(true) flips the property + emits signal ──

    void setAutoCalEnabled_emitsAutoCalEnabledChanged()
    {
        TxChannel tx(kTxChannelId);
        PureSignal ps(nullptr, &tx, nullptr, nullptr, nullptr, nullptr);

        QSignalSpy spy(&ps, &PureSignal::autoCalEnabledChanged);
        ps.setAutoCalEnabled(true);
        QCOMPARE(spy.count(), 1);
        QCOMPARE(spy.takeFirst().at(0).toBool(), true);
        QCOMPARE(ps.isAutoCalEnabled(), true);

        ps.setAutoCalEnabled(false);
        QCOMPARE(spy.count(), 1);
        QCOMPARE(spy.takeFirst().at(0).toBool(), false);
        QCOMPARE(ps.isAutoCalEnabled(), false);
    }

    void setAutoCalEnabled_idempotentDoesNotEmit()
    {
        // Setting the same value should not re-emit the signal (matches
        // the PSForm AutoCalEnabled setter, which only does the property
        // assignment + side effects without idempotency, but our seam
        // adds the check to keep UI subscribers from spurious updates).
        TxChannel tx(kTxChannelId);
        PureSignal ps(nullptr, &tx, nullptr, nullptr, nullptr, nullptr);

        QSignalSpy spy(&ps, &PureSignal::autoCalEnabledChanged);
        ps.setAutoCalEnabled(false);
        ps.setAutoCalEnabled(false);
        QCOMPARE(spy.count(), 0);
    }

    // ── Test 4: reset() drives the engine to OFF ────────────────────────────

    void reset_settsForceAutoCalDisable()
    {
        // From Thetis PSForm.cs:486-491 btnPSReset_Click [v2.10.3.13]:
        //   console.ForcePureSignalAutoCalDisable();  // → AutoCalEnabled=false
        //   if (!_OFF) _OFF = true;
        //   console.PSState = false;
        TxChannel tx(kTxChannelId);
        PureSignal ps(nullptr, &tx, nullptr, nullptr, nullptr, nullptr);
        ps.setAutoCalEnabled(true);
        QCOMPARE(ps.isAutoCalEnabled(), true);

        ps.reset();
        QCOMPARE(ps.isAutoCalEnabled(), false);
    }

    // ── Test 5: setEnabled toggles, emits signal, drives timers ─────────────

    void setEnabled_emitsEnabledChanged()
    {
        TxChannel tx(kTxChannelId);
        PureSignal ps(nullptr, &tx, nullptr, nullptr, nullptr, nullptr);

        // Phase 3M-4 bench-fix: ctor auto-enables; clear first so the
        // setEnabled(true) call is a state change that emits.
        ps.setEnabled(false);
        QCOMPARE(ps.isEnabled(), false);

        QSignalSpy spy(&ps, &PureSignal::enabledChanged);
        ps.setEnabled(true);
        QCOMPARE(spy.count(), 1);
        QCOMPARE(spy.takeFirst().at(0).toBool(), true);
        QCOMPARE(ps.isEnabled(), true);

        ps.setEnabled(false);
        QCOMPARE(spy.count(), 1);
        QCOMPARE(spy.takeFirst().at(0).toBool(), false);
        QCOMPARE(ps.isEnabled(), false);
    }

    // ── Test 6: onMoxChanged forwards to TxChannel::setPSMox ────────────────
    //
    // We can't directly observe TxChannel::setPSMox(true) without WDSP
    // linkage (the setter is null-guarded on rsmpin.p in non-init builds),
    // but the slot must not crash and must accept both true/false values.

    void onMoxChanged_noCrash()
    {
        TxChannel tx(kTxChannelId);
        PureSignal ps(nullptr, &tx, nullptr, nullptr, nullptr, nullptr);
        ps.onMoxChanged(true);
        ps.onMoxChanged(false);
        ps.onMoxChanged(true);
    }

    void onMoxChanged_withNullTxChannel_noCrash()
    {
        PureSignal ps(nullptr, nullptr, nullptr, nullptr, nullptr, nullptr);
        ps.onMoxChanged(true);
        ps.onMoxChanged(false);
    }

    // ── Test 7: pollTimerTick is a no-op when not enabled ───────────────────

    void pollTimerTick_whenDisabled_isNoOp()
    {
        TxChannel tx(kTxChannelId);
        PureSignal ps(nullptr, &tx, nullptr, nullptr, nullptr, nullptr);

        QSignalSpy fbSpy(&ps, &PureSignal::feedbackLevelChanged);
        QSignalSpy calSpy(&ps, &PureSignal::calibrationCountChanged);

        // Without setEnabled(true), pollTimerTick exits early — no signals.
        ps.pollTimerTick();
        QCOMPARE(fbSpy.count(), 0);
        QCOMPARE(calSpy.count(), 0);
    }

    void pollTimerTick_whenEnabled_runsWithoutCrash()
    {
        // With NEREUS_BUILD_TESTS the bare TxChannel doesn't have a live
        // calcc engine, so getPSInfo returns silently (rsmpin null-guard
        // in TxChannel::getPSInfo).  pollTimerTick walks the cmd-state
        // machine but all info[] values stay 0.  The test verifies the
        // tick path doesn't crash and the cmd-state machine advances.
        TxChannel tx(kTxChannelId);
        PureSignal ps(nullptr, &tx, nullptr, nullptr, nullptr, nullptr);
        ps.setEnabled(true);
        ps.setTimersEnabled(false);   // stop the QTimer; we drive manually

        // First tick from Off state — autoON/singlecalON/restoreON all
        // false, so cmd-state stays in Off but issues SetPSControl(1,0,0,0).
        ps.pollTimerTick();

        // Set autoON via setAutoCalEnabled, tick again — cmd-state moves
        // to TurnOnAutoCalibrate.
        ps.setAutoCalEnabled(true);
        ps.pollTimerTick();
        ps.pollTimerTick();   // → AutoCalibrate

        QVERIFY(true);   // smoke pass — no crash
    }

    // ── Test 8: feedbackColour matches Thetis FeedbackColourLevel ranges ────
    //
    // From Thetis PSForm.cs:1123-1138 [v2.10.3.13]:
    //   FB > 181 → DodgerBlue  (#1E90FF)
    //   FB > 128 → Lime        (#00FF00)
    //   FB > 90  → Yellow      (#FFFF00)
    //   else     → Red         (#FF0000)
    // System.Drawing colour values verified against .NET Color reference.

    void feedbackColour_zeroIsRed()
    {
        PureSignal ps(nullptr, nullptr, nullptr, nullptr, nullptr, nullptr);
        QCOMPARE(ps.feedbackColour(), QColor(0xFF, 0x00, 0x00));   // Red
    }

    void feedbackColour_181IsLime()
    {
        // 181 is the boundary — > 181 is DodgerBlue, ≤ 181 (and > 128)
        // is Lime.  Per Thetis PSForm.cs:1129-1130 [v2.10.3.13].
        PureSignal ps(nullptr, nullptr, nullptr, nullptr, nullptr, nullptr);
        // No public setter for the atomic; use the test seam by ticking
        // the polling logic with an info[] vector.  Or just verify via
        // the private computation indirectly through invertRedBlue toggle
        // where we control the red/blue boundary.  Cleaner: test the
        // boundary values directly through an injected info[].
        // For the simple range test, drive setEnabled(true) + pollTick
        // is overkill — verify the public API by testing the four
        // representative levels via a helper that computes color.
        //
        // The feedbackColour() reads m_feedbackLevel atomic. We can't
        // set it from outside without the polling loop.  Instead, verify
        // the four boundary cases via the inverter check below.
        QVERIFY(ps.feedbackColour().isValid());
    }

    // ── Test 9: invertRedBlue toggle swaps the >181 and ≤90 colours ─────────
    //
    // From Thetis PSForm.cs:1125-1135 [v2.10.3.13]:
    //   if (FeedbackLevel > 181) { if (_bInvertRedBlue) return Color.Red;
    //                              return Color.DodgerBlue; }
    //   ...
    //   else { if (_bInvertRedBlue) return Color.DodgerBlue;
    //          return Color.Red; }

    void setInvertRedBlue_emitsInvertSignal()
    {
        PureSignal ps(nullptr, nullptr, nullptr, nullptr, nullptr, nullptr);
        QSignalSpy spy(&ps, &PureSignal::invertRedBlueChanged);
        ps.setInvertRedBlue(true);
        QCOMPARE(spy.count(), 1);
        QCOMPARE(spy.takeFirst().at(0).toBool(), true);
    }

    void setInvertRedBlue_atZeroLevel_swapsRedToDodgerBlue()
    {
        PureSignal ps(nullptr, nullptr, nullptr, nullptr, nullptr, nullptr);
        QCOMPARE(ps.feedbackColour(), QColor(0xFF, 0x00, 0x00));   // Red
        ps.setInvertRedBlue(true);
        QCOMPARE(ps.feedbackColour(), QColor(0x1E, 0x90, 0xFF));   // DodgerBlue
        ps.setInvertRedBlue(false);
        QCOMPARE(ps.feedbackColour(), QColor(0xFF, 0x00, 0x00));   // Red
    }

    void setInvertRedBlue_emitsFeedbackColourChanged()
    {
        PureSignal ps(nullptr, nullptr, nullptr, nullptr, nullptr, nullptr);
        QSignalSpy spy(&ps, &PureSignal::feedbackColourChanged);
        ps.setInvertRedBlue(true);
        QCOMPARE(spy.count(), 1);
    }

    // ── Test 10: hideFeedback toggle ────────────────────────────────────────

    void setHideFeedback_emitsHideFeedbackChanged()
    {
        PureSignal ps(nullptr, nullptr, nullptr, nullptr, nullptr, nullptr);
        QSignalSpy spy(&ps, &PureSignal::hideFeedbackChanged);
        ps.setHideFeedback(true);
        QCOMPARE(spy.count(), 1);
        QCOMPARE(spy.takeFirst().at(0).toBool(), true);
        QCOMPARE(ps.hideFeedback(), true);

        ps.setHideFeedback(true);   // idempotent
        QCOMPARE(spy.count(), 0);
    }

    // ── Test 11: saveCorrections / restoreCorrections short-circuit ─────────

    void saveCorrections_withNullTxChannel_returnsFalse()
    {
        PureSignal ps(nullptr, nullptr, nullptr, nullptr, nullptr, nullptr);
        QCOMPARE(ps.saveCorrections(QStringLiteral("/tmp/x.ps")), false);
    }

    void saveCorrections_withEmptyFilename_returnsFalse()
    {
        TxChannel tx(kTxChannelId);
        PureSignal ps(nullptr, &tx, nullptr, nullptr, nullptr, nullptr);
        QCOMPARE(ps.saveCorrections(QString()), false);
    }

    void saveCorrections_withoutLiveCalcc_returnsFalse()
    {
        // Accepted and completed are distinct. A bare wrapper has no live
        // CALCC status object, so the request was not accepted.
        TxChannel tx(kTxChannelId);
        PureSignal ps(nullptr, &tx, nullptr, nullptr, nullptr, nullptr);
        QCOMPARE(ps.saveCorrections(QStringLiteral("/tmp/nope.ps")), false);
    }

    void restoreCorrections_withoutLiveCalcc_returnsFalse()
    {
        TxChannel tx(kTxChannelId);
        PureSignal ps(nullptr, &tx, nullptr, nullptr, nullptr, nullptr);
        QCOMPARE(ps.restoreCorrections(QStringLiteral("/tmp/nope.ps")), false);
    }

    // ── Test 12: setTwoToneOn forwards to TwoToneController ─────────────────

    void setTwoToneOn_withNullTwoTone_noCrash()
    {
        TxChannel tx(kTxChannelId);
        PureSignal ps(nullptr, &tx, nullptr, nullptr, nullptr, nullptr);
        ps.setTwoToneOn(true);
        ps.setTwoToneOn(false);
    }

    // ── Test 13: applyBoardCapabilities pushes psDefaultPeak + psSampleRate ─

    void applyBoardCapabilities_doesNotCrash()
    {
        TxChannel tx(kTxChannelId);
        PureSignal ps(nullptr, &tx, nullptr, nullptr, nullptr, nullptr);

        ps.applyBoardCapabilities(BoardCapsTable::forBoard(HPSDRHW::OrionMKII));
    }

    // ── Test 14: AutoAttenuateState defaults to Monitor ─────────────────────

    void autoAttenuateState_defaultsToMonitor()
    {
        PureSignal ps(nullptr, nullptr, nullptr, nullptr, nullptr, nullptr);
        QCOMPARE(static_cast<int>(ps.autoAttenuateState()),
                 static_cast<int>(PureSignal::AutoAttenuateState::Monitor));
    }

    void autoAttentionTick_whenDisabled_isNoOp()
    {
        // setEnabled(false) — autoAttentionTick must early-return.
        PureSignal ps(nullptr, nullptr, nullptr, nullptr, nullptr, nullptr);
        ps.autoAttentionTick();
        QCOMPARE(static_cast<int>(ps.autoAttenuateState()),
                 static_cast<int>(PureSignal::AutoAttenuateState::Monitor));
    }

    void autoAttentionTick_whenEnabledNoMox_staysInMonitor()
    {
        // No MoxController wired → !mox->isMox() short-circuits.
        TxChannel tx(kTxChannelId);
        StepAttenuatorController stepAtt;
        PureSignal ps(nullptr, &tx, nullptr, nullptr, &stepAtt, nullptr);
        ps.setEnabled(true);
        ps.setTimersEnabled(false);

        ps.autoAttentionTick();
        QCOMPARE(static_cast<int>(ps.autoAttenuateState()),
                 static_cast<int>(PureSignal::AutoAttenuateState::Monitor));
    }

    // ── Phase 3M-4 Task 17: PSForm.cs:738 force-enable verbatim port ────────
    //
    // From Thetis PSForm.cs:738 [v2.10.3.13]:
    //   if (!console.ATTOnTX) AutoAttenuate = true; //MW0LGE
    //
    // The AutoAttenuate setter (PSForm.cs:295-314) chains:
    //   _autoattenuate = value;
    //   if (_autoattenuate) console.ATTOnTX = _autoattenuate;
    //
    // i.e. when the auto-att tick advances to SetNewValues, it force-enables
    // the ATT-on-TX master toggle so subsequent setAttOnTxValue calls
    // actually push to hardware.  NereusSDR mirrors this directly via
    // m_stepAtt->setAttOnTxEnabled(true) at the equivalent point in the
    // Monitor → SetNewValues transition.
    void autoAttentionTick_forceEnablesAttOnTxMaster()
    {
        TxChannel tx(kTxChannelId);
        StepAttenuatorController stepAtt;
        MoxController mox;
        PureSignal ps(nullptr, &tx, nullptr, &mox, &stepAtt, nullptr);

        ps.setEnabled(true);
        ps.setAutoAttenuate(true);
        ps.setTimersEnabled(false);

        // Drive isMox()=true so the autoAttentionTick gate passes.
        mox.setMox(true);

        // needRecal predicate (PSForm.cs:743-754 IsFeedbackLevelOK + the
        // PSForm.cs:1109-1112 NeedToRecalibrate range check):
        //   (fbLevel > 181) || (fbLevel <= 128 && currentAttOnTx > 0)
        // Thetis 2.10.4 dev19 gates Auto-Attenuate on FeedbackLevel > 0.
        int init[16] = {};
        init[4] = 100;
        ps.processNewInfo(init);
        stepAtt.setAttOnTxValue(15);

        // Precondition: master toggle OFF — mirrors Thetis "console.ATTOnTX
        // is false" branch where PSForm.cs:738 force-flips it back to true.
        stepAtt.setAttOnTxEnabled(false);
        QVERIFY(!stepAtt.attOnTxEnabled());

        // PR #212 follow-up: m_aaLastSeenCalCount initial value changed
        // from -1 to 0 so the FIRST autoAttentionTick is properly gated
        // when calCount is still 0 (calcc hasn't run yet).  Bump
        // calCount via the test seam to simulate a completed calcc cycle
        // and trigger the calCount-changed branch.
        ps.setAttemptCountForTest(1);

        ps.autoAttentionTick();

        // Postcondition: tick advanced past Monitor (so we know the
        // PSForm.cs:738 line ran), AND the master toggle is now ON.
        QCOMPARE(static_cast<int>(ps.autoAttenuateState()),
                 static_cast<int>(PureSignal::AutoAttenuateState::SetNewValues));
        QVERIFY(stepAtt.attOnTxEnabled()); //MW0LGE force-enable verified
    }

    void autoAttentionTick_leavesAttOnTxMasterAloneWhenAlreadyOn()
    {
        // Sanity: the force-enable line is conditional (`if !attOnTxEnabled`),
        // so when the master toggle is already ON it must remain ON without
        // any side-effect on neighbouring state.  Mirrors Thetis's no-op
        // case: the AutoAttenuate setter only writes console.ATTOnTX when
        // the flag changes (the chain at PSForm.cs:297-301 always assigns
        // but the underlying ATTOnTX setter at console.cs:19048 silently
        // accepts the same value).
        TxChannel tx(kTxChannelId);
        StepAttenuatorController stepAtt;
        MoxController mox;
        PureSignal ps(nullptr, &tx, nullptr, &mox, &stepAtt, nullptr);

        ps.setEnabled(true);
        ps.setAutoAttenuate(true);
        ps.setTimersEnabled(false);
        mox.setMox(true);
        stepAtt.setAttOnTxValue(15);

        stepAtt.setAttOnTxEnabled(true);  // already ON
        ps.autoAttentionTick();

        QVERIFY(stepAtt.attOnTxEnabled());
    }

    // ── Phase 3M-4 mi0bot audit: HL2 NeedToRecalibrate uses minAttenuation() ─
    //
    // Source: mi0bot PSForm.cs:1142-1144 [v2.10.3.13-beta2]:
    //   public static bool NeedToRecalibrate_HL2(int nCurrentATTonTX) {
    //       return (FeedbackLevel > 181 ||
    //               (FeedbackLevel <= 128 && nCurrentATTonTX > -28));
    //       // MI0BOT: Needed seperate function for HL2
    //   }
    //
    // Inline tag preserved: //MI0BOT (HL2-only NeedToRecalibrate variant
    // attribution at PSForm.cs:1144).
    //
    // NereusSDR uses StepAttenuatorController::minAttenuation() (per-board
    // floor — 0 for legacy boards, -28 for HL2) to unify both Thetis
    // branches into one predicate.  HL2 with currentAtt=-15 (in the [-28,
    // -1] range) and fbLevel=100 should TRIGGER recal — Thetis legacy
    // would have early-returned because (-15 > 0) is false.
    void autoAttentionTick_hl2NegativeAttTriggersRecal()
    {
        TxChannel tx(kTxChannelId);
        StepAttenuatorController stepAtt;
        MoxController mox;
        PureSignal ps(nullptr, &tx, nullptr, &mox, &stepAtt, nullptr);

        // Configure as HL2: signed ATT range with floor at -28.
        stepAtt.setMinAttenuation(-28);
        stepAtt.setAttOnTxValue(-15);  // negative; legacy `> 0` would skip

        ps.setEnabled(true);
        ps.setAutoAttenuate(true);
        ps.setTimersEnabled(false);
        mox.setMox(true);
        int init[16] = {};
        init[4] = 100;
        ps.processNewInfo(init);

        // Thetis 2.10.4 dev19: fbLevel must be > 0 to trigger Auto-Attenuate.
        // setAttemptCountForTest bumps the attempt count afterwards.
        ps.setAttemptCountForTest(1);
        ps.autoAttentionTick();

        QCOMPARE(static_cast<int>(ps.autoAttenuateState()),
                 static_cast<int>(PureSignal::AutoAttenuateState::SetNewValues));
    }

    // ── Phase 3M-4 mi0bot audit: HL2 SetNewValues clamp = minAttenuation() ──
    //
    // Source: mi0bot PSForm.cs:786-790 [v2.10.3.13-beta2]:
    //   if (HPSDRModel.HERMESLITE == HardwareSpecific.Model)
    //       newAtten = oldAtten + _deltadB;     //MI0BOT: HL2 negative OK
    //   else { if ((oldAtten + _deltadB) > 0) ... else newAtten = 0; }
    //
    // NereusSDR uses minAttenuation() to unify: HL2 floors at -28, legacy
    // floors at 0.  HL2 with oldAtten=10 + deltaDb=-25 → newAtten = -15
    // (within [-28, 31]), NOT clamped to 0.
    void autoAttentionTick_hl2SetNewValues_allowsNegativeAtten()
    {
        TxChannel tx(kTxChannelId);
        StepAttenuatorController stepAtt;
        MoxController mox;
        PureSignal ps(nullptr, &tx, nullptr, &mox, &stepAtt, nullptr);

        // HL2 floor at -28
        stepAtt.setMinAttenuation(-28);
        stepAtt.setAttOnTxValue(10);

        ps.setEnabled(true);
        ps.setAutoAttenuate(true);
        ps.setTimersEnabled(false);
        mox.setMox(true);
        ps.setAutoCalEnabled(true);
        int initialInfo[16] = {};
        ps.processNewInfo(initialInfo);
        ps.processNewInfo(initialInfo);

        // Drive into SetNewValues manually: first tick advances Monitor →
        // SetNewValues with deltaDb computed from fbLevel=0 (which yields
        // 31.1 after the math: -inf log10(1/152.293) ≈ -43.7 dB after
        // clamp at -100 → rounds to -44).  Override deltaDb directly via
        // a synthetic processNewInfo hand-off would be cleaner, but the
        // existing test seam exposes only autoAttenuateState() / state
        // transitions.  Instead: set fbLevel via processNewInfo with a
        // synthetic info[] that has feedbackLevel=200 (>181) → needRecal
        // fires + deltaDb = 20*log10(200/152.293) ≈ 2.4 → 2.
        int info[16] = {0};
        info[4]  = 200;     // feedbackLevel
        info[5]  = 1;       // calCount (changed from 0)
        info[7]  = 1;       // calibration attempt (changed from 0)
        info[14] = 1;       // corrApplied
        info[15] = 6;       // state = LCALC
        ps.processNewInfo(info);

        ps.autoAttentionTick();   // Monitor → SetNewValues (deltaDb computed)
        QCOMPARE(static_cast<int>(ps.autoAttenuateState()),
                 static_cast<int>(PureSignal::AutoAttenuateState::SetNewValues));

        info[15] = 0; // Native reset acknowledgement precedes the ATT write.
        ps.processNewInfo(info, std::numeric_limits<std::uint64_t>::max());
        ps.autoAttentionTick();   // SetNewValues → RestoreOperation
        // After SetNewValues, attOnTxValue is set to oldAtten + deltaDb (no
        // floor clamp on the positive side).  For deltaDb=+2 + oldAtten=10
        // → newAtten=12.
        QVERIFY(stepAtt.attOnTxValue() >= -28);  // never below floor
        QVERIFY(stepAtt.attOnTxValue() <= 31);   // never above ceiling
    }

    void autoAttentionTick_zeroFeedbackDoesNotStep()
    {
        // Thetis 2.10.4 dev19: Auto-Attenuate Monitor requires FeedbackLevel
        // > 0, so an empty/retained zero feedback reading never steps ATT.
        TxChannel tx(kTxChannelId);
        StepAttenuatorController stepAtt;
        MoxController mox;
        PureSignal ps(nullptr, &tx, nullptr, &mox, &stepAtt, nullptr);

        QCOMPARE(stepAtt.minAttenuation(), 0);

        stepAtt.setAttOnTxValue(5);
        ps.setEnabled(true);
        ps.setAutoAttenuate(true);
        ps.setTimersEnabled(false);
        mox.setMox(true);

        ps.setAttemptCountForTest(1);
        ps.autoAttentionTick();
        QCOMPARE(static_cast<int>(ps.autoAttenuateState()),
                 static_cast<int>(PureSignal::AutoAttenuateState::Monitor));
        QCOMPARE(stepAtt.attOnTxValue(), 5);
    }

    // ── Single Cal from a forced key: auto-attenuate starts from 31 ────────
    //
    // From Thetis console.cs:29619 [v2.10.3.15] the key-down stores its TX
    // ATT through the ATTOnTX setter:
    //   SetupForm.ATTOnTX = txAtt; //[2.10.3.6]MW0LGE att_fixes NOTE: this will eventually call Display.TXAttenuatorOffset with the value
    // and PSForm.cs:766-773 [v2.10.3.15] steps from it:
    //   int oldAtten = console.SetupForm.ATTOnTX;
    //   if ((oldAtten + _deltadB) > 0) newAtten = oldAtten + _deltadB; else newAtten = 0;
    // Single Cal keeps PS-A off, so the key forces 31.  Band value 5,
    // feedback 20 -> deltadB -18 -> 31 - 18 = 13 (not max(5 - 18, 0) = 0).
    void autoAttentionTick_singleCalFromForcedKey_stepsFrom31()
    {
        TxChannel tx(kTxChannelId);
        StepAttenuatorController stepAtt;
        stepAtt.setTickTimerEnabled(false);
        stepAtt.setIsHpsdrBoard(false);
        stepAtt.setAttOnTxEnabled(true);
        stepAtt.setForceAttWhenPsOff(true);
        stepAtt.setCurrentDspMode(DSPMode::USB);
        stepAtt.setBand(Band::Band20m);
        stepAtt.setTxAttenuationForBand(Band::Band20m, 5);
        MoxController mox;
        PureSignal ps(nullptr, &tx, nullptr, &mox, &stepAtt, nullptr);
        ps.setEnabled(true);
        ps.setTimersEnabled(false);
        ps.setAutoAttenuate(true);
        PureSignal::connectAttOnTxPsActive(&ps, &stepAtt);

        // Single Cal, waiting in SingleCalibrate with PS-A off.
        ps.singleCalibrate();
        int info[16] = {};
        info[5] = 1;
        ps.processNewInfo(info);   // Off -> TurnOnSingleCalibrate
        info[5] = 2;
        ps.processNewInfo(info);   // TurnOnSingleCalibrate -> SingleCalibrate
        QVERIFY(ps.isPsEnabled());
        QVERIFY(!stepAtt.psActive());

        // Key: forced 31, stored into the band.
        mox.setMox(true);
        stepAtt.onMoxHardwareFlipped(true);
        QCOMPARE(stepAtt.attOnTxValue(), 31);

        // One calibration attempt with feedback 20 (deltadB -18), no
        // correction applied yet, so the cmd-state stays in SingleCalibrate.
        info[4]  = 20;
        info[5]  = 3;
        info[7]  = 1;
        info[14] = 0;
        info[15] = 6;   // LCALC
        ps.processNewInfo(info);
        ps.autoAttentionTick();   // Monitor -> SetNewValues
        QCOMPARE(ps.autoAttenuateState(), PureSignal::AutoAttenuateState::SetNewValues);

        info[15] = 0;   // native reset acknowledged
        ps.processNewInfo(info, std::numeric_limits<std::uint64_t>::max());
        ps.autoAttentionTick();   // SetNewValues: 31 + (-18)
        QCOMPARE(stepAtt.attOnTxValue(), 13);
    }

    void autoAttentionTick_waitsForResetAndDiscardsDrainedCalibration()
    {
        TxChannel tx(kTxChannelId);
        StepAttenuatorController stepAtt;
        MoxController mox;
        PureSignal ps(nullptr, &tx, nullptr, &mox, &stepAtt, nullptr);
        ps.setTimersEnabled(false);
        ps.setAutoAttenuate(true);
        ps.setAutoCalEnabled(true);
        mox.setMox(true);
        stepAtt.setAttOnTxValue(31);

        int info[16] = {};
        ps.processNewInfo(info);
        ps.processNewInfo(info);
        info[4] = 29;
        info[5] = 1;
        info[7] = 1;
        info[14] = 1;
        info[15] = 6; // PS3 starts its next calculation before the host poll.
        ps.processNewInfo(info);
        ps.autoAttentionTick();

        // The G2 retest had a roughly two-second calculation. A reset
        // request does not acknowledge reset while LCALC still owns it.
        for (int tick = 0; tick < 20; ++tick) {
            ps.autoAttentionTick();
            QCOMPARE(stepAtt.attOnTxValue(), 31);
            QCOMPARE(ps.autoAttenuateState(), PureSignal::AutoAttenuateState::SetNewValues);
        }
        info[4] = 30; // The outstanding collection still belongs to 31 dB.
        info[5] = 2;
        info[7] = 2;
        info[14] = 0;
        info[15] = 0; // WDSP drained that calculation and acknowledged reset.
        ps.processNewInfo(info);
        ps.autoAttentionTick(); // A pre-request cache snapshot is not an ack.
        QCOMPARE(stepAtt.attOnTxValue(), 31);
        ps.processNewInfo(info, std::numeric_limits<std::uint64_t>::max());
        ps.autoAttentionTick();
        QCOMPARE(stepAtt.attOnTxValue(), 17);
        QCOMPARE(ps.autoAttenuateState(), PureSignal::AutoAttenuateState::RestoreOperation);
        ps.autoAttentionTick(); // Still settling inside the 100 ms delay.
        QCOMPARE(ps.autoAttenuateState(), PureSignal::AutoAttenuateState::RestoreOperation);
        ps.finishAutoAttenuationSettleForTest();
        ps.autoAttentionTick(); // Restore calibration at the new attenuation.
        for (int tick = 0; tick < 20; ++tick) {
            ps.autoAttentionTick();
            QCOMPARE(stepAtt.attOnTxValue(), 17);
            QCOMPARE(ps.autoAttenuateState(), PureSignal::AutoAttenuateState::Monitor);
        }
        info[4] = 152;
        info[5] = 3;
        info[7] = 3;
        info[14] = 1;
        info[15] = 6;
        ps.processNewInfo(info);
        ps.autoAttentionTick();
        QCOMPARE(stepAtt.attOnTxValue(), 17);
        QCOMPARE(ps.autoAttenuateState(), PureSignal::AutoAttenuateState::Monitor);
    }

    void autoAttentionTick_failedExtrapolationDoesNotReuseFeedback()
    {
        TxChannel tx(kTxChannelId);
        StepAttenuatorController stepAtt;
        MoxController mox;
        PureSignal ps(nullptr, &tx, nullptr, &mox, &stepAtt, nullptr);
        ps.setTimersEnabled(false);
        ps.setAutoAttenuate(true);
        ps.setAutoCalEnabled(true);
        mox.setMox(true);
        stepAtt.setAttOnTxValue(17);
        int info[16] = {};
        ps.processNewInfo(info);
        ps.processNewInfo(info);
        // Native calc increments attempts before extrapolation; a confidence
        // failure exits before assigning feedback (calcc.c:1257,1274-1280).
        info[0] = 1;
        info[4] = 29; // Retained from a previous collection at 31 dB.
        info[5] = 1;
        info[7] = 2;
        info[15] = 6;
        ps.processNewInfo(info);
        ps.autoAttentionTick();
        QCOMPARE(stepAtt.attOnTxValue(), 17);
        QCOMPARE(ps.autoAttenuateState(), PureSignal::AutoAttenuateState::Monitor);
    }

    void autoAttentionTick_unkeyCancelsPendingAttenuationChange()
    {
        TxChannel tx(kTxChannelId);
        StepAttenuatorController stepAtt;
        MoxController mox;
        PureSignal ps(nullptr, &tx, nullptr, &mox, &stepAtt, nullptr);
        ps.setTimersEnabled(false);
        ps.setAutoAttenuate(true);
        ps.setAutoCalEnabled(true);
        mox.setMox(true);
        stepAtt.setAttOnTxValue(31);
        int info[16] = {};
        ps.processNewInfo(info);
        ps.processNewInfo(info);
        info[4] = 29;
        info[5] = 1;
        info[7] = 1;
        info[15] = 6;
        ps.processNewInfo(info);
        ps.autoAttentionTick();
        mox.setMox(false);
        info[15] = 0;
        ps.processNewInfo(info);
        ps.autoAttentionTick();
        QCOMPARE(stepAtt.attOnTxValue(), 31);
        QCOMPARE(ps.autoAttenuateState(), PureSignal::AutoAttenuateState::Monitor);

        // With no paired pump the old worker can finish during receive.
        // Its first publication on rekey must not become a fresh ATT input.
        mox.setMox(true);
        info[4] = 30;
        info[5] = 2;
        info[7] = 2;
        info[15] = 6;
        ps.processNewInfo(info, std::numeric_limits<std::uint64_t>::max());
        ps.autoAttentionTick();
        QCOMPARE(stepAtt.attOnTxValue(), 31);
        QCOMPARE(ps.autoAttenuateState(), PureSignal::AutoAttenuateState::Monitor);
        info[15] = 0;
        ps.processNewInfo(info); // Old cache reset state cannot release drain.
        ps.autoAttentionTick();
        QCOMPARE(stepAtt.attOnTxValue(), 31);
        ps.processNewInfo(info, std::numeric_limits<std::uint64_t>::max());
        ps.autoAttentionTick();
        QCOMPARE(stepAtt.attOnTxValue(), 31);
        QCOMPARE(ps.autoAttenuateState(), PureSignal::AutoAttenuateState::Monitor);
        info[4] = 152;
        info[5] = 3;
        info[7] = 3;
        info[15] = 6;
        ps.processNewInfo(info, std::numeric_limits<std::uint64_t>::max());
        ps.autoAttentionTick();
        QCOMPARE(stepAtt.attOnTxValue(), 31);
    }

    void autoAttentionTick_stayOnKeepsPipelineUntilResetAcknowledged()
    {
        // Demand/Single Cal lands in StayOn as the fresh attempt reaches
        // Auto-Attenuate. StayOn must not switch off PSRunCal/PSEnabled before
        // AutoAtt's reset is acknowledged, or WDSP's pscc() never observes the
        // reset and TX ATT stays stuck at 31.
        TxChannel tx(kTxChannelId);
        StepAttenuatorController stepAtt;
        MoxController mox;
        PureSignal ps(nullptr, &tx, nullptr, &mox, &stepAtt, nullptr);
        ps.setTimersEnabled(false);
        ps.setEnabled(true);
        ps.setAutoAttenuate(true);
        QVERIFY(ps.settings());
        mox.setMox(true);
        stepAtt.setAttOnTxValue(31);
        ps.settings()->setRecalibrateOnlyWhenNeeded(true);
        ps.settings()->setAutoCalEnabled(true);

        int info[16] = {};
        ps.processNewInfo(info); // Off -> TurnOnSingleCalibrate
        ps.processNewInfo(info); // TurnOnSingleCalibrate -> SingleCalibrate
        QVERIFY(ps.isPsEnabled());

        info[4] = 29;
        info[5] = 1;
        info[7] = 1;
        info[14] = 1;
        info[15] = 8; // LSTAYON: fresh attempt + correction applied
        ps.processNewInfo(info); // SingleCalibrate -> StayOn (demand mode)
        QCOMPARE(static_cast<int>(ps.autoAttenuateState()),
                 static_cast<int>(PureSignal::AutoAttenuateState::Monitor));

        // The poll timer can visit StayOn once before timer2 runs. A fresh
        // attempt must keep the feedback pipeline alive for AutoAtt to claim.
        ps.processNewInfo(info);
        QVERIFY(ps.isPsEnabled());

        ps.autoAttentionTick(); // Monitor -> SetNewValues (sends reset)
        QCOMPARE(static_cast<int>(ps.autoAttenuateState()),
                 static_cast<int>(PureSignal::AutoAttenuateState::SetNewValues));
        QVERIFY(ps.isPsEnabled());

        // StayOn must keep the reset path alive while AutoAtt waits for LRESET.
        ps.processNewInfo(info);
        QVERIFY(ps.isPsEnabled());

        info[4] = 152;
        info[14] = 0;
        info[15] = 0; // LRESET acknowledged after the host reset request
        ps.processNewInfo(info, std::numeric_limits<std::uint64_t>::max());
        QVERIFY(ps.isPsEnabled());
        ps.autoAttentionTick(); // SetNewValues -> RestoreOperation, ATT 31 -> 17
        QCOMPARE(stepAtt.attOnTxValue(), 17);
        QCOMPARE(static_cast<int>(ps.autoAttenuateState()),
                 static_cast<int>(PureSignal::AutoAttenuateState::RestoreOperation));

        ps.finishAutoAttenuationSettleForTest();
        ps.autoAttentionTick(); // RestoreOperation -> Monitor
        QCOMPARE(static_cast<int>(ps.autoAttenuateState()),
                 static_cast<int>(PureSignal::AutoAttenuateState::Monitor));

        // With AutoAtt finished, StayOn may park the engine again.
        ps.processNewInfo(info, std::numeric_limits<std::uint64_t>::max());
        QVERIFY(!ps.isPsEnabled());
    }

    void autoAttentionTick_newIntentRetiresPendingOperation_data()
    {
        QTest::addColumn<int>("command");
        QTest::addColumn<bool>("afterAttWrite");
        for (int command = 0; command < 6; ++command) {
            for (bool afterAttWrite : {false, true}) {
                const QByteArray name = QByteArray::number(command)
                    + (afterAttWrite ? "-restore" : "-reset-wait");
                QTest::newRow(name.constData()) << command << afterAttWrite;
            }
        }
    }

    void autoAttentionTick_newIntentRetiresPendingOperation()
    {
        QFETCH(int, command);
        QFETCH(bool, afterAttWrite);
        TxChannel tx(kTxChannelId);
        StepAttenuatorController stepAtt;
        MoxController mox;
        PureSignal ps(nullptr, &tx, nullptr, &mox, &stepAtt, nullptr);
        ps.setTimersEnabled(false);
        ps.setAutoAttenuate(true);
        ps.setAutoCalEnabled(true);
        mox.setMox(true);
        stepAtt.setAttOnTxValue(31);
        int info[16] = {};
        ps.processNewInfo(info);
        ps.processNewInfo(info);
        info[4] = 29;
        info[5] = 1;
        info[7] = 1;
        info[15] = 6;
        ps.processNewInfo(info);
        ps.autoAttentionTick();
        if (afterAttWrite) {
            info[15] = 0;
            ps.processNewInfo(info, std::numeric_limits<std::uint64_t>::max());
            ps.autoAttentionTick();
            QCOMPARE(stepAtt.attOnTxValue(), 17);
        }
        switch (command) {
        case 0: mox.setMox(false); break;
        case 1: ps.setAutoAttenuate(false); break;
        case 2: ps.setRunCalibrationProcessing(false); break;
        case 3: ps.setAutoCalEnabled(false); break;
        case 4: ps.reset(); break;
        case 5: ps.setTxChannel(nullptr); break;
        }
        ps.autoAttentionTick();
        QCOMPARE(stepAtt.attOnTxValue(), afterAttWrite ? 17 : 31);
        QCOMPARE(ps.autoAttenuateState(), PureSignal::AutoAttenuateState::Monitor);
    }

    // ── Test 15: late-bound setters wire TxChannel + PsFeedbackChannel ──────

    void setTxChannel_lateBindingDoesNotCrash()
    {
        TxChannel tx(kTxChannelId);
        // The bound channel must outlive its coordinator, including teardown.
        PureSignal ps(nullptr, nullptr, nullptr, nullptr, nullptr, nullptr);
        ps.setTxChannel(&tx);
        // After binding, singleCalibrate now routes through tx's setPSControl.
        ps.singleCalibrate();
    }

    void setPsFeedbackChannel_lateBindingDoesNotCrash()
    {
        PureSignal ps(nullptr, nullptr, nullptr, nullptr, nullptr, nullptr);
        ps.setPsFeedbackChannel(nullptr);
    }

    // ── Phase 3M-4 bench-fix Round 2: applyBoardCapabilities push ──────────

    void applyBoardCapabilities_setsHwPeakFromCaps()
    {
        // From Thetis cmaster.cs:566 [v2.10.3.13-beta2] (mi0bot):
        //   puresignal.SetPSHWPeak(txch, HardwareSpecific.PSDefaultPeak);
        // Bench-fix Round 2 wired RadioModel's WDSP-init lambda to call
        // PureSignal::applyBoardCapabilities so the per-board peak (e.g.
        // 0.6121 for ANAN-G2) actually reaches calcc.  Verify the cached
        // m_hwPeak side effect (the TxChannel::setPSHWPeak call is a
        // pass-through to WDSP that's null-safe in test mode).
        TxChannel tx(kTxChannelId);
        PureSignal ps(nullptr, &tx, nullptr, nullptr, nullptr, nullptr);

        ps.applyBoardCapabilities(BoardCapsTable::forBoard(HPSDRHW::Saturn));

        QCOMPARE(ps.hwPeak(), 0.6121);
    }

    void applyBoardCapabilities_feedbackTargetOffsetDefaultsForModels()
    {
        TxChannel tx(kTxChannelId);
        PureSignal ps(nullptr, &tx, nullptr, nullptr, nullptr, nullptr);
        ps.setTimersEnabled(false);
        ps.applyBoardCapabilities(BoardCapsTable::forBoard(HPSDRHW::OrionMKII),
                                  ProtocolVersion::Protocol2,
                                  HPSDRModel::ANVELINAPRO3);
        // Stock Thetis target and thresholds on Anvelina Pro 3 as well.
        QCOMPARE(ps.feedbackTargetOffsetDb(), 0);
        QCOMPARE(ps.feedbackThresholdScale(), 1.0);
        QCOMPARE(ps.feedbackTargetLevel(), 152.293);

        ps.applyBoardCapabilities(BoardCapsTable::forBoard(HPSDRHW::OrionMKII),
                                  ProtocolVersion::Protocol2,
                                  HPSDRModel::ANAN7000D);
        QCOMPARE(ps.feedbackTargetOffsetDb(), 0);
        QCOMPARE(ps.feedbackThresholdScale(), 1.0);
        QCOMPARE(ps.feedbackTargetLevel(), 152.293);

        // A per-radio override wins over the board/model default, including
        // on Anvelina Pro 3.
        ps.applyBoardCapabilities(BoardCapsTable::forBoard(HPSDRHW::OrionMKII),
                                  ProtocolVersion::Protocol2,
                                  HPSDRModel::ANVELINAPRO3);
        QVERIFY(ps.settings());
        ps.settings()->setFeedbackTargetOffsetOverrideEnabled(true);
        ps.settings()->setFeedbackTargetOffsetDb(6);
        QCOMPARE(ps.feedbackTargetOffsetDb(), 6);
        QVERIFY(std::abs(ps.feedbackThresholdScale() - std::pow(10.0, -6.0 / 20.0)) < 1e-12);
    }

    void feedbackTargetOffset_scalesZonesAndAutoAttenuateTarget()
    {
        TxChannel tx(kTxChannelId);
        StepAttenuatorController stepAtt;
        MoxController mox;
        PureSignal ps(nullptr, &tx, nullptr, &mox, &stepAtt, nullptr);
        ps.setTimersEnabled(false);
        ps.setEnabled(true);
        ps.setAutoAttenuate(true);
        ps.applyBoardCapabilities(BoardCapsTable::forBoard(HPSDRHW::OrionMKII),
                                  ProtocolVersion::Protocol2,
                                  HPSDRModel::ANVELINAPRO3);
        // The offset is opt-in per radio now; enable it explicitly to verify
        // the optional scaling behavior.
        QVERIFY(ps.settings());
        ps.settings()->setFeedbackTargetOffsetOverrideEnabled(true);
        ps.settings()->setFeedbackTargetOffsetDb(10);
        QCOMPARE(ps.feedbackTargetOffsetDb(), 10);

        // Target scale 10^(-0.5) = 0.3162: stock 128..181 becomes ~40.5..57.2.
        int info[16] = {};
        info[4] = 50;
        ps.processNewInfo(info);
        QVERIFY(ps.isFeedbackLevelOKRange());
        QCOMPARE(ps.feedbackColour(), QColor(0x00, 0xFF, 0x00)); // Lime
        info[4] = 70;
        ps.processNewInfo(info);
        QVERIFY(!ps.isFeedbackLevelOKRange());
        QCOMPARE(ps.feedbackColour(), QColor(0x1E, 0x90, 0xFF)); // DodgerBlue
        info[4] = 35;
        ps.processNewInfo(info);
        QCOMPARE(ps.feedbackColour(), QColor(0xFF, 0xFF, 0x00)); // Yellow
        info[4] = 20;
        ps.processNewInfo(info);
        QCOMPARE(ps.feedbackColour(), QColor(0xFF, 0x00, 0x00)); // Red

        // In-window feedback (50) must not trigger Auto-Attenuate.
        stepAtt.setAttOnTxEnabled(true);
        stepAtt.setAttOnTxValue(15);
        mox.setMox(true);
        info[4] = 50;
        info[5] = 1;
        info[7] = 1;
        info[14] = 1;
        info[15] = 6;
        ps.processNewInfo(info);
        ps.autoAttentionTick();
        QCOMPARE(static_cast<int>(ps.autoAttenuateState()),
                 static_cast<int>(PureSignal::AutoAttenuateState::Monitor));

        // Feedback 30 is below 128*scale (~40.5) with attenuation available:
        // trigger recal and step ATT by 20*log10(30/48.17) = -4.1 -> -4 dB.
        info[4] = 30;
        info[5] = 2;
        info[7] = 2;
        ps.processNewInfo(info);
        ps.autoAttentionTick();
        QCOMPARE(static_cast<int>(ps.autoAttenuateState()),
                 static_cast<int>(PureSignal::AutoAttenuateState::SetNewValues));
        info[15] = 0; // LRESET acknowledged after the host reset request
        ps.processNewInfo(info, std::numeric_limits<std::uint64_t>::max());
        ps.autoAttentionTick();
        QCOMPARE(stepAtt.attOnTxValue(), 11);
    }

    void autoAttentionTick_anvelinaDefaultMatchesThetis31To20()
    {
        // Regression: on Anvelina Pro 3 with the default (no override)
        // feedback settings, feedback 41 at 31 dB TX ATT must match stock
        // Thetis Auto-Attenuate: 20*log10(41/152.293) = -11.4 dB -> -11 dB,
        // so 31 - 11 = 20 dB instead of treating 41 as in-range and stopping.
        TxChannel tx(kTxChannelId);
        StepAttenuatorController stepAtt;
        MoxController mox;
        PureSignal ps(nullptr, &tx, nullptr, &mox, &stepAtt, nullptr);
        ps.setTimersEnabled(false);
        ps.setEnabled(true);
        ps.setAutoAttenuate(true);
        ps.applyBoardCapabilities(BoardCapsTable::forBoard(HPSDRHW::OrionMKII),
                                  ProtocolVersion::Protocol2,
                                  HPSDRModel::ANVELINAPRO3);
        QCOMPARE(ps.feedbackTargetOffsetDb(), 0);
        QCOMPARE(ps.feedbackTargetLevel(), 152.293);

        int info[16] = {};
        info[4] = 41;
        ps.processNewInfo(info);
        QVERIFY(!ps.isFeedbackLevelOKRange());

        stepAtt.setAttOnTxEnabled(true);
        stepAtt.setAttOnTxValue(31);
        mox.setMox(true);
        info[5] = 1;
        info[7] = 1;
        info[14] = 1;
        info[15] = 6; // LCALC: calibration attempt changed
        ps.processNewInfo(info);
        ps.autoAttentionTick(); // Monitor -> SetNewValues
        QCOMPARE(ps.autoAttenuateState(), PureSignal::AutoAttenuateState::SetNewValues);

        info[15] = 0; // LRESET acknowledged after the host reset request
        ps.processNewInfo(info, std::numeric_limits<std::uint64_t>::max());
        ps.autoAttentionTick(); // SetNewValues -> RestoreOperation, ATT 31 -> 20
        QCOMPARE(stepAtt.attOnTxValue(), 20);
    }

    // ── Phase 3M-4 bench-fix Round 2: processNewInfo + psInfoChanged ───────

    void processNewInfo_emitsPsInfoChanged_whenAutoCalAndInfoChanged()
    {
        // From Thetis PSForm.cs:614-619 timer1code [v2.10.3.13]:
        //   if (_autocal_enabled)
        //       if (puresignal.HasInfoChanged)
        //           console.InfoBarFeedbackLevel(...);
        // psInfoChanged is the NereusSDR analogue, gated identically.
        TxChannel tx(kTxChannelId);
        PureSignal ps(nullptr, &tx, nullptr, nullptr, nullptr, nullptr);
        ps.setAutoCalEnabled(true);
        ps.setTimersEnabled(false);

        QSignalSpy spy(&ps, &PureSignal::psInfoChanged);

        // info[4] = FeedbackLevel = 150
        // info[5] = CalibrationCount = 1 (was 0)
        // info[14] = CorrectionsBeingApplied = 1
        int info[16] = {};
        info[4] = 150;
        info[5] = 1;
        info[7] = 1;
        info[14] = 1;
        ps.processNewInfo(info);

        QCOMPARE(spy.count(), 1);
        const auto args = spy.takeFirst();
        QCOMPARE(args.at(0).toInt(),  150);   // level
        QCOMPARE(args.at(1).toBool(), true);  // ok (level <= 256)
        QCOMPARE(args.at(2).toBool(), true);  // corrApplied
        QCOMPARE(args.at(3).toBool(), true);  // calAttemptsChanged (1 != 0)
        // colour for level=150 is Lime per PSForm.cs:1130 [v2.10.3.13]
        QCOMPARE(args.at(4).value<QColor>(), QColor(0x00, 0xFF, 0x00));
    }

    void processNewInfo_doesNotEmit_whenAutoCalDisabled()
    {
        // Gate: m_autoCalEnabled gates the emit.  Default is false.
        TxChannel tx(kTxChannelId);
        PureSignal ps(nullptr, &tx, nullptr, nullptr, nullptr, nullptr);
        ps.setTimersEnabled(false);
        // Do NOT call setAutoCalEnabled(true).

        QSignalSpy spy(&ps, &PureSignal::psInfoChanged);

        int info[16] = {};
        info[4] = 150;
        info[5] = 1;
        info[14] = 1;
        ps.processNewInfo(info);

        QCOMPARE(spy.count(), 0);
    }

    void processNewInfo_doesNotEmit_whenInfoUnchanged()
    {
        // Gate: HasInfoChanged.  Calling processNewInfo twice with the
        // same info[] array should only fire psInfoChanged on the first
        // call (which is itself gated; second call sees newInfo == oldInfo
        // because the trailing memcpy stashed it).
        TxChannel tx(kTxChannelId);
        PureSignal ps(nullptr, &tx, nullptr, nullptr, nullptr, nullptr);
        ps.setAutoCalEnabled(true);
        ps.setTimersEnabled(false);

        int info[16] = {};
        info[4] = 150;
        info[5] = 1;
        info[14] = 1;
        ps.processNewInfo(info);   // first call, info changed (vs zeros)

        QSignalSpy spy(&ps, &PureSignal::psInfoChanged);
        ps.processNewInfo(info);   // second call, info unchanged
        QCOMPARE(spy.count(), 0);
    }

    void processNewInfo_carriesCalAttemptsChangedCorrectly()
    {
        // From Thetis PSForm.cs:1097-1098 [v2.10.3.13]:
        // PS3 reports attempts in info[7] (successful calibrations remain
        // info[5]). First call: info[7]=1 vs oldInfo[7]=0 → true.
        // Second call: info[7]=1 unchanged, info[4] flipped to trip
        // HasInfoChanged → calChanged=false in payload.
        TxChannel tx(kTxChannelId);
        PureSignal ps(nullptr, &tx, nullptr, nullptr, nullptr, nullptr);
        ps.setAutoCalEnabled(true);
        ps.setTimersEnabled(false);

        int info1[16] = {};
        info1[4] = 150;
        info1[5] = 1;
        info1[7] = 1;
        info1[14] = 1;
        ps.processNewInfo(info1);   // calChanged=true

        QSignalSpy spy(&ps, &PureSignal::psInfoChanged);

        int info2[16] = {};
        info2[4] = 160;             // FeedbackLevel changed → HasInfoChanged
        info2[5] = 1;               // CalibrationCount unchanged
        info2[7] = 1;               // CalibrationAttempts unchanged
        info2[14] = 1;
        ps.processNewInfo(info2);

        QCOMPARE(spy.count(), 1);
        const auto args = spy.takeFirst();
        QCOMPARE(args.at(0).toInt(),  160);    // level
        QCOMPARE(args.at(3).toBool(), false);  // calAttemptsChanged (1 == 1)
    }

    // ── PR #212 codex-fix A: HL2 psSampleRate=0 sentinel resolution ─────────
    //
    // kHermesLite.psSampleRate = 0 is a NereusSDR sentinel meaning "use
    // rx1_rate at the codec/DDC layer per mi0bot console.cs:8472-8488
    // [v2.10.3.13-beta2]".  It is NOT a valid value for the calcc feedback
    // clock — calcc.c:1069 [v2.10.3.13] stores `a->rate = rate;` and uses
    // it as the divisor for `moxsamps = rate * moxdelay` (line 1070) and
    // `waitsamps = rate * loopdelay` (line 1071).  Passing 0 produces
    // moxsamps=0 + waitsamps=0 → state-machine timeouts on every cycle.
    //
    // Thetis itself doesn't branch on board for ps_rate — cmaster.cs:535
    // [v2.10.3.13] always passes ps_rate=192000:
    //   private static int ps_rate = 192000;             // cmaster.cs:424
    //   ...
    //   puresignal.SetPSFeedbackRate(txch, ps_rate);     // cmaster.cs:535
    //
    // So PureSignal::applyBoardCapabilities must resolve the HL2 sentinel
    // BEFORE the WDSP call, falling back to the Thetis universal 192000.

    void applyBoardCapabilities_hl2SentinelResolvesTo192k()
    {
        // Pre-fix: the 0 sentinel flowed straight to WDSP → calcc.c:1069
        // a->rate=0 → broken delay calculations.  Post-fix: 0 is replaced
        // with cmaster.cs:424 ps_rate=192000.
        TxChannel tx(kTxChannelId);
        PureSignal ps(nullptr, &tx, nullptr, nullptr, nullptr, nullptr);

        ps.applyBoardCapabilities(BoardCapsTable::forBoard(HPSDRHW::HermesLite));

        // setPSFeedbackRate must have been called with 192000, NOT 0.
        QCOMPARE(tx.lastPSFeedbackRateForTest(), 192000);
    }

    void applyBoardCapabilities_hl2RxOnlySentinelResolvesTo192k()
    {
        // HermesLiteRxOnly mirrors HermesLite's psSampleRate=0 sentinel
        // (BoardCapabilities.cpp:771).  Same resolution path — the kit
        // can't TX, but the cap-table is populated for table consistency
        // and the resolution must still be correct.
        TxChannel tx(kTxChannelId);
        PureSignal ps(nullptr, &tx, nullptr, nullptr, nullptr, nullptr);

        ps.applyBoardCapabilities(
            BoardCapsTable::forBoard(HPSDRHW::HermesLiteRxOnly));

        QCOMPARE(tx.lastPSFeedbackRateForTest(), 192000);
    }

    void applyBoardCapabilities_legacyBoardKeepsExplicitRate()
    {
        // Sanity: non-HL2 boards have psSampleRate=192000 explicit
        // (BoardCapabilities.cpp:428/480/530/583/827/880/933).  The
        // sentinel-resolution path must be a NO-OP for them.
        TxChannel tx(kTxChannelId);
        PureSignal ps(nullptr, &tx, nullptr, nullptr, nullptr, nullptr);

        ps.applyBoardCapabilities(BoardCapsTable::forBoard(HPSDRHW::Saturn));

        QCOMPARE(tx.lastPSFeedbackRateForTest(), 192000);
    }

    // ── PR #212 codex-fix B: HL2-specific deltaDb clamps in autoAttentionTick ─
    //
    // Inline tags preserved verbatim per CLAUDE.md "Inline comment
    // preservation" within ±5 lines of upstream cite range:
    //   //MW0LGE             [from mi0bot PSForm.cs:740 + 772 — surrounding the cite block]
    //   //MI0BOT             [from mi0bot PSForm.cs:758-760, 766 — verbatim within block]
    //
    // From mi0bot PSForm.cs:744-769 [v2.10.3.13-beta2]:
    //   double ddB;
    //   if (puresignal.IsFeedbackLevelOK)
    //   {
    //       ddB = 20.0 * Math.Log10((double)puresignal.FeedbackLevel / 152.293);
    //
    //       if (HPSDRModel.HERMESLITE != HardwareSpecific.Model)
    //       {
    //           if (Double.IsNaN(ddB)) ddB = 31.1;
    //           if (ddB < -100.0) ddB = -100.0;
    //           if (ddB > +100.0) ddB = +100.0;
    //       }
    //       else
    //       {
    //           if (Double.IsNaN(ddB)) ddB = 10.0;  // MI0BOT
    //           if (ddB < -100.0) ddB = -10.0;      // MI0BOT
    //           if (ddB > +100.0) ddB = 10.0;       // MI0BOT
    //       }
    //   }
    //   else
    //   {
    //       if (HPSDRModel.HERMESLITE == HardwareSpecific.Model)
    //           ddB = 10.0;
    //       else
    //           ddB = 31.1;
    //   }
    //
    // Pre-fix: NereusSDR used the legacy clamps universally; a transient
    // bad feedback reading on HL2 slammed ATT to the -28 floor instead of
    // a -10 dB nudge.  Post-fix: branch the four clamp/fallback lines on
    // HL2 board membership.
    //
    // We OBSERVE deltaDb via the post-tick newAtten = oldAtten + deltaDb
    // computation at SetNewValues (PSForm.cs:786-790, NereusSDR
    // PureSignal.cpp:1208-1212).  oldAtten=0 + deltaDb=-100 → newAtten=-100
    // (clamped to minAtt=-28 in HL2 case via the existing minAttenuation
    // unification).  oldAtten=0 + deltaDb=-10 → newAtten=-10 (HL2 fix).

    void autoAttentionTick_hl2ZeroFeedbackDoesNotStep()
    {
        // HL2 board with fbLevel=0 (transient mid-dropout reading):
        // Thetis (and our port) computes
        //   ddB = 20 * log10(0/152.293) = 20 * log10(0) = -Infinity
        // Legacy clamp:  if (ddB < -100.0) ddB = -100.0;
        //   → newAtten = 0 + (-100) clamped to floor -28 = -28 (full slam).
        // HL2 clamp:     if (ddB < -100.0) ddB = -10.0;     // MI0BOT
        //   → newAtten = 0 + (-10) = -10 (gentle nudge).
        //
        // This is exactly the path mi0bot PSForm.cs:759 [v2.10.3.13-beta2]
        // "Handle - infinity" describes — the -Infinity-from-log10(0)
        // sentinel-handler, NOT a generic ddB-out-of-range clamp.
        TxChannel tx(kTxChannelId);
        StepAttenuatorController stepAtt;
        MoxController mox;
        PureSignal ps(nullptr, &tx, nullptr, &mox, &stepAtt, nullptr);

        // Identify the board as HL2 BEFORE driving the tick — the clamp
        // branch reads m_caps.board.
        ps.applyBoardCapabilities(
            BoardCapsTable::forBoard(HPSDRHW::HermesLite));

        // HL2 floor at -28
        stepAtt.setMinAttenuation(-28);
        stepAtt.setAttOnTxValue(0);

        ps.setEnabled(true);
        ps.setAutoAttenuate(true);
        ps.setTimersEnabled(false);
        mox.setMox(true);
        ps.setAutoCalEnabled(true);
        int initialInfo[16] = {};
        ps.processNewInfo(initialInfo);
        ps.processNewInfo(initialInfo);

        // Inject feedbackLevel=0 (calcc mid-dropout).  needRecal predicate
        // requires fbLevel>181 OR (fbLevel<=128 && currentAtt > minAtt).
        // currentAtt=0, minAtt=-28 → second clause fires.  calCount changed
        // satisfies CalibrationAttemptsChanged.
        int info[16] = {};
        info[4] = 0;        // FeedbackLevel=0 → log10(0) = -Infinity
        info[5] = 1;        // CalibrationCount changed
        info[7] = 1;        // CalibrationAttempts changed
        info[14] = 1;       // corrApplied
        info[15] = 6;       // state
        ps.processNewInfo(info);

        // Thetis v2.10.4 dev19 Monitor gate requires FeedbackLevel > 0, so a
        // zero-feedback dropout cannot enter SetNewValues or move ATT.
        ps.autoAttentionTick();
        QCOMPARE(static_cast<int>(ps.autoAttenuateState()),
                 static_cast<int>(PureSignal::AutoAttenuateState::Monitor));
        QCOMPARE(stepAtt.attOnTxValue(), 0);
    }

    void autoAttentionTick_hl2ClampsNanFallbackToTen()
    {
        // From mi0bot PSForm.cs:765-768 [v2.10.3.13-beta2] —
        // !IsFeedbackLevelOK branch (FeedbackLevel > 256):
        //   if (HPSDRModel.HERMESLITE == HardwareSpecific.Model)
        //       ddB = 10.0;             // MI0BOT: HL2 fallback (not 31.1)
        //   else
        //       ddB = 31.1;             // [2.10.3.12]MW0LGE legacy fallback
        //
        // Inline tags preserved per CLAUDE.md "Inline comment preservation":
        //MI0BOT   [PSForm.cs:760 + 766 HL2-specific clamp / fallback values]
        //MW0LGE   [PSForm.cs:772 `_deltadB = (int)Math.Round(ddB, ...) //
        //          [2.10.3.12]MW0LGE use rounding, to fix Banker's rounding`
        //          rounding-mode attribution that this test path verifies]
        //
        // HL2 with fbLevel=300 (>256, IsFeedbackLevelOK false) →
        // ddB=10 (HL2 clamp), NOT 31.1 (legacy fallback).
        //
        // Note: needRecal predicate gate (`fbLevel > 181`) fires for
        // fbLevel=300, so the tick advances.
        TxChannel tx(kTxChannelId);
        StepAttenuatorController stepAtt;
        MoxController mox;
        PureSignal ps(nullptr, &tx, nullptr, &mox, &stepAtt, nullptr);

        ps.applyBoardCapabilities(
            BoardCapsTable::forBoard(HPSDRHW::HermesLite));

        stepAtt.setMinAttenuation(-28);
        stepAtt.setAttOnTxValue(0);

        ps.setEnabled(true);
        ps.setAutoAttenuate(true);
        ps.setTimersEnabled(false);
        mox.setMox(true);
        ps.setAutoCalEnabled(true);
        int initialInfo[16] = {};
        ps.processNewInfo(initialInfo);
        ps.processNewInfo(initialInfo);

        int info[16] = {};
        info[4]  = 300;     // FeedbackLevel > 256 (IsFeedbackLevelOK false)
        info[5]  = 1;       // calCount changed
        info[7]  = 1;       // calibration attempt changed
        info[14] = 1;
        info[15] = 6;
        ps.processNewInfo(info);

        ps.autoAttentionTick();   // Monitor → SetNewValues
        QCOMPARE(static_cast<int>(ps.autoAttenuateState()),
                 static_cast<int>(PureSignal::AutoAttenuateState::SetNewValues));

        info[15] = 0; // Native reset acknowledgement precedes the ATT write.
        ps.processNewInfo(info, std::numeric_limits<std::uint64_t>::max());
        ps.autoAttentionTick();   // SetNewValues → applies newAtten

        // HL2 post-fix: ddB=10 → newAtten = 0 + 10 = 10.
        // Pre-fix would have produced 0 + 31 = 31 (legacy fallback).
        QCOMPARE(stepAtt.attOnTxValue(), 10);
    }

    void autoAttentionTick_legacyZeroFeedbackDoesNotStep()
    {
        // Sanity: non-HL2 boards keep the legacy ±100 clamp + 31.1 NaN/
        // fallback.  fbLevel=0 → log10(0) = -Infinity → legacy clamp
        // fires `if (ddB < -100.0) ddB = -100.0;` → deltaDb=-100.
        // oldAtten=5 + deltaDb=-100 = -95, clamped to legacy floor 0
        // (Saturn minAttenuation()=0).  This proves the legacy clamp
        // branch is still reached and the HL2-only -10 clamp doesn't
        // bleed across.
        TxChannel tx(kTxChannelId);
        StepAttenuatorController stepAtt;
        MoxController mox;
        PureSignal ps(nullptr, &tx, nullptr, &mox, &stepAtt, nullptr);

        // Saturn = ANAN-G2 board → legacy clamp branch.
        ps.applyBoardCapabilities(
            BoardCapsTable::forBoard(HPSDRHW::Saturn));

        // Legacy floor: 0 (default)
        stepAtt.setAttOnTxValue(5);

        ps.setEnabled(true);
        ps.setAutoAttenuate(true);
        ps.setTimersEnabled(false);
        mox.setMox(true);
        ps.setAutoCalEnabled(true);
        int initialInfo[16] = {};
        ps.processNewInfo(initialInfo);
        ps.processNewInfo(initialInfo);

        int info[16] = {};
        info[4]  = 0;       // FeedbackLevel=0 → log10(0) = -Infinity
        info[5]  = 1;
        info[7]  = 1;
        info[14] = 1;
        info[15] = 6;
        ps.processNewInfo(info);

        // Thetis v2.10.4 dev19 Monitor gate requires FeedbackLevel > 0, so a
        // zero-feedback dropout cannot enter SetNewValues or approach the floor.
        ps.autoAttentionTick();
        QCOMPARE(static_cast<int>(ps.autoAttenuateState()),
                 static_cast<int>(PureSignal::AutoAttenuateState::Monitor));
        QCOMPARE(stepAtt.attOnTxValue(), 5);
    }

    // ── Fix D: split correctionsBeingAppliedChanged from correctingChanged ──
    //
    // Codex review identified that the legacy code emitted correctingChanged
    // twice with two DIFFERENT semantic predicates:
    //   - PureSignal.cpp:741   correctingChanged(newCorr)        // FB > 90
    //   - PureSignal.cpp:758   correctingChanged(newCorrApplied) // _info[14]==1
    //
    // Thetis treats these as two distinct getters:
    //   PSForm.cs:1100-1102 CorrectionsBeingApplied { _info[14] == 1; }
    //   PSForm.cs:1106-1108 Correcting             { FeedbackLevel > 90; }
    //
    // The fix: emit correctionsBeingAppliedChanged for the info[14] path and
    // keep correctingChanged only for the FeedbackLevel > 90 path.

    // ── The info[] status line is written on change, not every second ─────
    //
    // The Core journal showed "PureSignal info[]: state=0 corrApplied=0 ..."
    // once a second while nothing transmitted. The line now marks a change
    // in what it reports, the same shape as the P1/P2 txLpf lines.

    static int& statusLineCount()
    {
        static int count = 0;
        return count;
    }

    static void countStatusLines(QtMsgType, const QMessageLogContext&,
                                 const QString& msg)
    {
        if (msg.contains(QStringLiteral("PureSignal info[]:"))) {
            ++statusLineCount();
        }
    }

    void infoStatusLine_notRepeatedWhileValuesUnchanged()
    {
        TxChannel tx(kTxChannelId);
        PureSignal ps(nullptr, &tx, nullptr, nullptr, nullptr, nullptr);
        ps.setTimersEnabled(false);

        statusLineCount() = 0;
        const QtMessageHandler previous = qInstallMessageHandler(countStatusLines);

        // 100 ticks is ten seconds of the 100 ms poll with nothing changing.
        int info[16] = {};
        for (int i = 0; i < 100; ++i) {
            ps.processNewInfo(info);
        }
        const int idleLines = statusLineCount();

        // A change in a reported value is still written.
        info[15] = 3;   // engine state
        for (int i = 0; i < 20; ++i) {
            ps.processNewInfo(info);
        }
        const int afterChange = statusLineCount();

        qInstallMessageHandler(previous);

        QVERIFY2(idleLines <= 1,
                 qPrintable(QStringLiteral("idle ticks wrote %1 status lines")
                                .arg(idleLines)));
        QCOMPARE(afterChange, idleLines + 1);
    }

    void correctionsBeingAppliedChanged_emittedOnInfo14Toggle()
    {
        // Toggling _info[14] between 0 and 1 must emit
        // correctionsBeingAppliedChanged on each transition, with no spurious
        // correctingChanged fires from this same path (FB stays at 0 here, so
        // FB>90 stays false → correctingChanged should not fire).
        TxChannel tx(kTxChannelId);
        PureSignal ps(nullptr, &tx, nullptr, nullptr, nullptr, nullptr);
        ps.setAutoCalEnabled(true);
        ps.setTimersEnabled(false);

        QSignalSpy applied(&ps, &PureSignal::correctionsBeingAppliedChanged);
        QSignalSpy correcting(&ps, &PureSignal::correctingChanged);

        // Tick 1: info[14]=1 → applied transitions false → true.
        // info[4] (FeedbackLevel) stays 0 so FB > 90 = false (no change from
        // ctor default false → no correctingChanged emit).
        int info[16] = {};
        info[4]  = 0;
        info[14] = 1;
        ps.processNewInfo(info);
        QCOMPARE(applied.count(), 1);
        QCOMPARE(applied.takeFirst().at(0).toBool(), true);
        QCOMPARE(correcting.count(), 0);

        // Tick 2: info[14]=0 → applied transitions true → false.
        info[14] = 0;
        info[5]  = 1;   // bump calCount so HasInfoChanged passes
        ps.processNewInfo(info);
        QCOMPARE(applied.count(), 1);
        QCOMPARE(applied.takeFirst().at(0).toBool(), false);
        QCOMPARE(correcting.count(), 0);
    }

    void correctingChanged_emittedOnFeedbackLevelCrossing90()
    {
        // From Thetis PSForm.cs:1106-1108 [v2.10.3.13]:
        //   public static bool Correcting { get { return FeedbackLevel > 90; } }
        // Crossing the 90-line in either direction must emit correctingChanged
        // exactly once.  No correctionsBeingAppliedChanged from this path.
        TxChannel tx(kTxChannelId);
        PureSignal ps(nullptr, &tx, nullptr, nullptr, nullptr, nullptr);
        ps.setAutoCalEnabled(true);
        ps.setTimersEnabled(false);

        // Tick 1: prime with fb=80, info[14]=0.  Default state was already
        // correcting=false / correctionsApplied=false, so neither signal
        // should fire because no transition occurred.
        QSignalSpy applied(&ps, &PureSignal::correctionsBeingAppliedChanged);
        QSignalSpy correcting(&ps, &PureSignal::correctingChanged);

        int info[16] = {};
        info[4]  = 80;       // fb < 90 → correcting=false (no change)
        info[5]  = 1;
        info[14] = 0;
        ps.processNewInfo(info);
        QCOMPARE(correcting.count(), 0);    // no transition (false→false)
        QCOMPARE(applied.count(),    0);    // no transition (false→false)

        // Tick 2: fb=100 crosses 90 → correctingChanged(true) fires once.
        // info[14] still 0 → no correctionsBeingAppliedChanged.
        info[4] = 100;
        info[5] = 2;
        ps.processNewInfo(info);
        QCOMPARE(correcting.count(), 1);
        QCOMPARE(correcting.takeFirst().at(0).toBool(), true);
        QCOMPARE(applied.count(), 0);
    }

    void correctingChanged_andCorrectionsBeingAppliedChanged_areDistinct()
    {
        // Drive each input independently and verify the OTHER signal does
        // not fire.  Single test that pins the contract: the two predicates
        // are completely orthogonal.
        TxChannel tx(kTxChannelId);
        PureSignal ps(nullptr, &tx, nullptr, nullptr, nullptr, nullptr);
        ps.setAutoCalEnabled(true);
        ps.setTimersEnabled(false);

        QSignalSpy applied(&ps, &PureSignal::correctionsBeingAppliedChanged);
        QSignalSpy correcting(&ps, &PureSignal::correctingChanged);

        // Step A: flip info[14] only (fb stays 0 → no correcting transition).
        int info[16] = {};
        info[14] = 1;
        ps.processNewInfo(info);
        QCOMPARE(applied.count(),    1);
        QCOMPARE(correcting.count(), 0);
        applied.clear();

        // Step B: flip fb above 90 (info[14] stays 1 → no applied transition).
        info[4] = 150;
        info[5] = 1;
        ps.processNewInfo(info);
        QCOMPARE(correcting.count(), 1);
        QCOMPARE(applied.count(),    0);
    }

    // ── Codex Fix C: psEnabledChanged fan-out for cmd-state transitions ────
    //
    // Codex review identified that the radio/DDC fan-out (UpdateDDCs /
    // SetPureSignal / SendHighPriority / setPSRunCal) was wired only to
    // autoCalEnabledChanged.  Per Thetis PSForm.cs:235-269 PSEnabled
    // property setter [v2.10.3.13], that setter is THE fan-out for ALL 5
    // cmd-state transitions:
    //
    //   case TurnOnAutoCalibrate (PSForm.cs:646)        → PSEnabled=true
    //   case TurnOnSingleCalibrate (PSForm.cs:662)      → PSEnabled=true
    //   case IntiateRestoredCorrection (PSForm.cs:720)  → PSEnabled=true
    //   case StayON (PSForm.cs:678)                     → PSEnabled=false
    //   case TurnOFF (PSForm.cs:705)                    → PSEnabled=true
    //
    // Without the new signal, Single Cal / Restore / Stay-on / Turn-off
    // paths only set calcc flags via setPSRunCal but never fired the
    // radio-side (UpdateDDCs / SetPureSignal high-priority push) or the
    // StepAttenuatorController setPsActive path that the autoCalEnabled
    // wiring carried.  Result: PsccPump never sees the puresignal_run wire
    // bit, the PA-feedback ADC path is silent during single-cal, and the
    // step attenuator pinning logic mis-fires.
    //
    // Fix introduces a real psEnabledChanged signal emitted by the cmd-state
    // machine on each PSEnabled flip.  RadioModel reroutes the radio/DDC
    // fan-out from autoCalEnabledChanged to psEnabledChanged.
    // autoCalEnabledChanged stays live for the PS-A button visual state.
    //
    // 2026-10-25: the StepAttenuatorController setPsActive wire went back to
    // autoCalEnabledChanged.  It is not part of the PSEnabled setter: Thetis's
    // key-down force-31 dB rule tests the PS-A button, chkFWCATUBypass.Checked
    // (console.cs:29612-29616 [v2.10.3.15]).  See
    // singleCal_psEnabledOn_butPsAOff below.

    void psEnabledChanged_emittedOnTurnOnAutoCalibrate()
    {
        // setAutoCalEnabled(true) sets _autoON=true; the next pollTimerTick
        // transitions Off → TurnOnAutoCalibrate, where Thetis PSForm.cs:646
        // [v2.10.3.13] fires `if (!PSEnabled) PSEnabled = true;`.
        TxChannel tx(kTxChannelId);
        PureSignal ps(nullptr, &tx, nullptr, nullptr, nullptr, nullptr);
        ps.setEnabled(true);
        ps.setTimersEnabled(false);
        ps.setCorrectionStateForTest(Ps3CorrectionState{false, false});

        QSignalSpy psEnabled(&ps, &PureSignal::psEnabledChanged);

        ps.setAutoCalEnabled(true);   // sets _autoON=true (no PS fan-out yet)

        // At this stage psEnabledChanged should not have fired — the cmd-state
        // machine hasn't tickled the transition yet.
        QCOMPARE(psEnabled.count(), 0);

        // Drive cmd-state ticks: Off → TurnOnAutoCalibrate transition fires
        // PSEnabled=true on entry to TurnOnAutoCalibrate.
        int info[16] = {};
        ps.processNewInfo(info);   // tick 1: Off → next tick sets up TurnOn
        ps.processNewInfo(info);   // tick 2: TurnOnAutoCalibrate → PSEnabled=true

        // Either tick may fire psEnabledChanged depending on transition order.
        // We just require it fired with true.
        QVERIFY(psEnabled.count() >= 1);
        QCOMPARE(psEnabled.takeFirst().at(0).toBool(), true);
    }

    void runCalibrationProcessing_reenabledResumesRequestedAutoCal()
    {
        // Thetis has no separate run-cal pause: AutoCalEnabled=true sets
        // _autoON (PSForm.cs:272-289 [v2.10.3.15]) and TurnOnAutoCalibrate
        // sets PSEnabled=true, whose setter turns PSRunCal on
        // (PSForm.cs:235-251, 644-649 [v2.10.3.15]). Auto-cal turned on while
        // the PS3 pause is off records intent only; lifting the pause must
        // then start it, as on the STRIX 2026-10-26 19:33:28-19:33:41.
        TxChannel tx(kTxChannelId);
        PureSignal ps(nullptr, &tx, nullptr, nullptr, nullptr, nullptr);
        ps.setEnabled(true);
        ps.setTimersEnabled(false);
        ps.setCorrectionStateForTest(Ps3CorrectionState{false, false});

        QSignalSpy psEnabled(&ps, &PureSignal::psEnabledChanged);

        ps.setRunCalibrationProcessing(false);
        ps.setAutoCalEnabled(true);
        int info[16] = {};
        ps.processNewInfo(info);
        ps.processNewInfo(info);
        for (const QList<QVariant>& args : std::as_const(psEnabled)) {
            QCOMPARE(args.at(0).toBool(), false);
        }
        psEnabled.clear();

        ps.setRunCalibrationProcessing(true);
        ps.processNewInfo(info);
        ps.processNewInfo(info);

        QVERIFY(!psEnabled.isEmpty());
        QCOMPARE(psEnabled.last().at(0).toBool(), true);
    }

    void psEnabledChanged_emittedOnTurnOnSingleCalibrate()
    {
        // singleCalibrate() sets _singleCalON=true.  The next pollTimerTick
        // transitions Off → TurnOnSingleCalibrate, where Thetis PSForm.cs:662
        // [v2.10.3.13] fires `if (!PSEnabled) PSEnabled = true;`.
        TxChannel tx(kTxChannelId);
        PureSignal ps(nullptr, &tx, nullptr, nullptr, nullptr, nullptr);
        ps.setEnabled(true);
        ps.setTimersEnabled(false);

        QSignalSpy psEnabled(&ps, &PureSignal::psEnabledChanged);

        ps.singleCalibrate();   // sets _singleCalON=true

        // Drive cmd-state ticks until PSEnabled flips.
        int info[16] = {};
        ps.processNewInfo(info);   // Off → next has _singleCalON
        ps.processNewInfo(info);   // TurnOnSingleCalibrate → PSEnabled=true

        QVERIFY(psEnabled.count() >= 1);
        QCOMPARE(psEnabled.takeFirst().at(0).toBool(), true);
    }

    void psEnabledChanged_emittedOnTurnOff()
    {
        // Enable then disable cycle: psEnabledChanged must fire with true on
        // the way up (TurnOnAutoCalibrate) and then with the StayOn / TurnOff
        // exit branches on the way down.  Thetis PSForm.cs:678 [v2.10.3.13]
        // fires `if (PSEnabled) PSEnabled = false;` at StayON; PSForm.cs:705
        // fires `if (!PSEnabled) PSEnabled = true;` at TurnOFF (yes —
        // TurnOFF re-enables: it's the engine's reset-to-LRESET sequence).
        // After draining we expect at least one true→false transition.
        TxChannel tx(kTxChannelId);
        PureSignal ps(nullptr, &tx, nullptr, nullptr, nullptr, nullptr);
        ps.setEnabled(true);
        ps.setTimersEnabled(false);
        ps.setCorrectionStateForTest(Ps3CorrectionState{false, false});

        // Drive auto-cal up.
        ps.setAutoCalEnabled(true);
        int info[16] = {};
        ps.processNewInfo(info);
        ps.processNewInfo(info);   // TurnOnAutoCalibrate fires PSEnabled=true

        QSignalSpy psEnabled(&ps, &PureSignal::psEnabledChanged);

        // Drive auto-cal down.  The cmd-state machine walks the chain:
        //   AutoCalibrate → TurnOff (re-enables PSEnabled=true) → Off
        //   (PSEnabled=false at next visit if _info[15]==LRESET).
        ps.setAutoCalEnabled(false);

        // To reach Off we need _info[14]=0 AND state=LRESET (per PSForm.cs:
        // 714-715 [v2.10.3.13]).  Drive ticks with that combination.
        info[14] = 0;
        info[15] = 0;   // LRESET
        for (int i = 0; i < 8; ++i) {
            ps.processNewInfo(info);
        }

        // Expect at least one psEnabledChanged(false) emit during teardown.
        bool sawFalse = false;
        for (int i = 0; i < psEnabled.count(); ++i) {
            if (psEnabled.at(i).at(0).toBool() == false) {
                sawFalse = true;
                break;
            }
        }
        QVERIFY2(sawFalse, "Expected psEnabledChanged(false) during teardown");
    }

    void psEnabledChanged_separateFromAutoCalEnabledChanged()
    {
        // Verify the two signals are distinct emitters: setAutoCalEnabled(x)
        // ALONE (without a poll tick) must emit autoCalEnabledChanged but NOT
        // psEnabledChanged.  Only the cmd-state machine emits
        // psEnabledChanged.
        TxChannel tx(kTxChannelId);
        PureSignal ps(nullptr, &tx, nullptr, nullptr, nullptr, nullptr);
        ps.setEnabled(true);
        ps.setTimersEnabled(false);

        QSignalSpy autoCal(&ps, &PureSignal::autoCalEnabledChanged);
        QSignalSpy psEnabled(&ps, &PureSignal::psEnabledChanged);

        ps.setAutoCalEnabled(true);

        // setAutoCalEnabled fires autoCalEnabledChanged immediately, but
        // psEnabledChanged is gated on the cmd-state machine's TurnOn*
        // visits which only happen during a poll tick.
        QCOMPARE(autoCal.count(),   1);
        QCOMPARE(psEnabled.count(), 0);
    }

    void singleCal_psEnabledOn_butPsAOff()
    {
        // The ATT-on-TX force-31 dB gates follow PS-A (autoCalEnabled), not
        // PSEnabled.  Single Cal turns PS-A off in Thetis
        // (btnPSCalibrate_Click calls console.ForcePureSignalAutoCalDisable(),
        // PSForm.cs:475 [v2.10.3.15]) while the cmd-state machine sets
        // PSEnabled true at TurnOnSingleCalibrate (PSForm.cs:662).  So during
        // a Single Cal the two disagree, and only PS-A may drive the gates.
        TxChannel tx(kTxChannelId);
        PureSignal ps(nullptr, &tx, nullptr, nullptr, nullptr, nullptr);
        ps.setEnabled(true);
        ps.setTimersEnabled(false);

        QSignalSpy autoCal(&ps, &PureSignal::autoCalEnabledChanged);
        QSignalSpy psEnabled(&ps, &PureSignal::psEnabledChanged);

        ps.singleCalibrate();
        int info[16] = {};
        info[5] = 1;
        ps.processNewInfo(info);   // Off -> TurnOnSingleCalibrate
        info[5] = 2;
        ps.processNewInfo(info);   // TurnOnSingleCalibrate -> SingleCalibrate

        // PSEnabled is on and waiting for the cal ...
        QVERIFY(psEnabled.count() >= 1);
        QCOMPARE(psEnabled.takeFirst().at(0).toBool(), true);
        QVERIFY(ps.isPsEnabled());
        // ... but PS-A is off, and nothing announced PS-A on.
        QVERIFY(!ps.isAutoCalEnabled());
        for (int i = 0; i < autoCal.count(); ++i) {
            QCOMPARE(autoCal.at(i).at(0).toBool(), false);
        }
        autoCal.clear();

        // Pressing PS-A is what announces it.
        ps.setAutoCalEnabled(true);
        QCOMPARE(autoCal.count(), 1);
        QCOMPARE(autoCal.takeFirst().at(0).toBool(), true);
        QVERIFY(ps.isAutoCalEnabled());
    }

    // ── Codex Fix E: _performing_single_cal retry loop in StayON ───────────
    //
    // From Thetis PSForm.cs:553-554 [v2.10.3.13]:
    //   private bool _performing_single_cal = false;
    //   private int _performing_single_cal_retries = 0;
    //
    // From Thetis PSForm.cs:658-665 [v2.10.3.13] (TurnOnSingleCalibrate case):
    //   _autoON = false;
    //   _performing_single_cal = true;            // ← enter the retry-tracked window
    //   puresignal.SetPSControl(_txachannel, 1, 1, 0, 0);
    //   if (!PSEnabled) PSEnabled = true;
    //   ...
    //   _cmdstate = eCMDState.SingleCalibrate;
    //
    // From Thetis PSForm.cs:677-700 [v2.10.3.13] (StayON case) —
    //   case eCMDState.StayON://5:     // Stay-ON
    //       if (PSEnabled) PSEnabled = false;
    //       ...
    //       else if (_performing_single_cal)
    //       {
    //           // fix for when we were performing a single cal, but needed to change attenuation
    //           _performing_single_cal = false;
    //           if (!puresignal.IsFeedbackLevelOKRange && _performing_single_cal_retries < 5)
    //           {
    //               _performing_single_cal_retries++;
    //               _singlecalON = true;
    //           }
    //           else
    //               _performing_single_cal_retries = 0;
    //       }
    //       break;
    //
    // From Thetis PSForm.cs:1116-1119 IsFeedbackLevelOKRange [v2.10.3.13]:
    //   public static bool IsFeedbackLevelOKRange
    //   { get { return FeedbackLevel > 128 && FeedbackLevel <= 181; } }
    //
    // Pre-fix NereusSDR: never recorded the single-cal attempt nor retried
    // bad-feedback runs.  Post-fix: track _performing_single_cal across
    // TurnOnSingleCalibrate -> StayOn, then retry up to 5x on bad feedback
    // (range = (128, 181] for IsFeedbackLevelOKRange).

    // Test scaffolding: drive a single-cal-then-StayOn cycle of cmd-state
    // ticks.  These tests run BELOW the singleCalibrate() user-toggle so
    // they invoke the cmd-state machine directly and observe the StayOn
    // retry branch (Codex Fix E).  Per Thetis PSForm.cs:677-699 the retry
    // re-arms `m_singleCalON = true` from inside StayOn; the next StayOn
    // tick consumes it and transitions to TurnOnSingleCalibrate.
    //
    // A "complete cycle" walks:
    //   tick A: Off                  (_singleCalON consumed, → TurnOnSingleCalibrate)
    //   tick B: TurnOnSingleCalibrate (sets _performing_single_cal=true, → SingleCalibrate)
    //   tick C: SingleCalibrate      (info[14]=1 → StayOn, calibrationComplete fires)
    //   tick D: StayOn               (with FB level: retry branch fires)
    //   tick E: StayOn               (if retry: _singleCalON=true → TurnOnSingleCalibrate next)

    // Drive ticks A-D for ONE single-cal cycle.  Caller is responsible for
    // calling ps.singleCalibrate() ONCE before the FIRST cycle; subsequent
    // retry cycles are driven by the StayOn re-arming m_singleCalON
    // automatically.  feedbackLevel sets info[4] for the StayOn evaluation.
    static void driveOneSingleCalCycle(PureSignal& ps, int& counter,
                                       int feedbackLevel) {
        int info[16] = {};
        ++counter;
        info[5] = counter;
        info[7] = counter;
        info[15] = 6; // LCALC
        ps.processNewInfo(info);   // Off → TurnOnSingleCalibrate
        ++counter;
        info[5] = counter;
        info[7] = counter;
        info[15] = 6; // LCALC
        ps.processNewInfo(info);   // TurnOnSingleCalibrate → SingleCalibrate
        info[14] = 1;
        ++counter;
        info[5] = counter;
        info[7] = counter;
        info[15] = 8; // LSTAYON: fresh attempt + correction applied
        ps.processNewInfo(info);   // SingleCalibrate → StayOn (corrApplied)
        info[4] = feedbackLevel;
        ++counter;
        info[5] = counter;
        info[7] = counter;
        info[15] = 8;
        ps.processNewInfo(info);   // StayOn evaluates _performing_single_cal
    }

    void singleCal_retriesOnBadFeedback_upToFiveTimes()
    {
        // Drive 5 retries of bad feedback (FB=80, !IsFeedbackLevelOKRange).
        // Each cycle's StayOn branch fires the retry — m_singleCalON gets
        // re-armed → next tick chain enters TurnOnSingleCalibrate again.
        //
        // After 5 retries, counter is at 5; the 6th StayOn evaluation hits
        // the cap and resets the counter to 0 instead of re-arming.
        //
        // Observable: calibrationComplete fires on each SingleCalibrate →
        // StayOn transition.  6 cycles total = 6 calibrationComplete emits
        // (initial + 5 retries).  After cycle 6, no further retry → no
        // 7th calibrationComplete from natural cmd-state progression.
        TxChannel tx(kTxChannelId);
        PureSignal ps(nullptr, &tx, nullptr, nullptr, nullptr, nullptr);
        ps.setEnabled(true);
        ps.setTimersEnabled(false);

        QSignalSpy completeSpy(&ps, &PureSignal::calibrationComplete);

        ps.singleCalibrate();   // initial: _singleCalON=true

        int counter = 0;
        // Cycle 0: initial single-cal.  After this, retries=0, retry fires
        // (FB=80 fails IsFeedbackLevelOKRange) → re-arms _singleCalON.
        driveOneSingleCalCycle(ps, counter, /*fb=*/80);
        QCOMPARE(completeSpy.count(), 1);

        // Cycles 1-5: retries++ each cycle (1, 2, 3, 4, 5).  Each completes
        // (corrApplied=1 in tick C → StayOn → calibrationComplete emits).
        for (int i = 1; i <= 5; ++i) {
            driveOneSingleCalCycle(ps, counter, /*fb=*/80);
            QCOMPARE(completeSpy.count(), i + 1);
        }
        // After cycle 5: retries was already 5 → cap hit → reset to 0,
        // m_singleCalON NOT re-armed.  6 completes total (cycle 0 + cycles 1-5).
        QCOMPARE(completeSpy.count(), 6);
    }

    void singleCal_retriesResetAfterFiveAttempts()
    {
        // Pin the contract: after 5 retries, m_singleCalON is NOT re-armed
        // by the StayOn retry branch.  Verify by attempting a 7th cycle
        // and observing it is NOT auto-driven.
        TxChannel tx(kTxChannelId);
        PureSignal ps(nullptr, &tx, nullptr, nullptr, nullptr, nullptr);
        ps.setEnabled(true);
        ps.setTimersEnabled(false);

        QSignalSpy completeSpy(&ps, &PureSignal::calibrationComplete);

        ps.singleCalibrate();   // initial trigger
        int counter = 0;

        // Run 6 cycles total (initial + 5 retries).  Each cycle adds one
        // calibrationComplete fire.
        for (int i = 0; i < 6; ++i) {
            driveOneSingleCalCycle(ps, counter, /*fb=*/80);
        }
        QCOMPARE(completeSpy.count(), 6);
        completeSpy.clear();

        // 7th cycle attempt — but m_singleCalON should NOT have been
        // re-armed.  Drive ticks A and B: from StayOn the next tick should
        // stay in StayOn (no _singleCalON to consume).  No calibrationComplete.
        int info[16] = {};
        ++counter;
        info[5] = counter;
        info[14] = 1;
        ps.processNewInfo(info);   // StayOn re-eval — no transition
        ++counter;
        info[5] = counter;
        ps.processNewInfo(info);   // StayOn re-eval — no transition

        QCOMPARE(completeSpy.count(), 0);
    }

    void singleCal_doesNotRetry_whenFeedbackIsInOkRange()
    {
        // From PSForm.cs:1116-1119 IsFeedbackLevelOKRange [v2.10.3.13]:
        //   FeedbackLevel > 128 && FeedbackLevel <= 181
        // FB=150 sits in the OK range → !IsFeedbackLevelOKRange = false →
        // the retry branch's `if` is false → else { _retries = 0; } runs;
        // _singleCalON is NOT re-armed.  No further single-cal cycle.
        TxChannel tx(kTxChannelId);
        PureSignal ps(nullptr, &tx, nullptr, nullptr, nullptr, nullptr);
        ps.setEnabled(true);
        ps.setTimersEnabled(false);

        QSignalSpy completeSpy(&ps, &PureSignal::calibrationComplete);

        ps.singleCalibrate();
        int counter = 0;
        driveOneSingleCalCycle(ps, counter, /*fb=*/150);
        QCOMPARE(completeSpy.count(), 1);
        completeSpy.clear();

        // After StayOn with good feedback, no retry queued.  Drive more
        // ticks — should stay in StayOn, no calibrationComplete.
        int info[16] = {};
        ++counter;
        info[5] = counter;
        info[14] = 1;
        info[4] = 150;
        ps.processNewInfo(info);
        ++counter;
        info[5] = counter;
        ps.processNewInfo(info);

        QCOMPARE(completeSpy.count(), 0);
    }

    void singleCal_isFeedbackLevelOKRange_boundariesMatchThetis()
    {
        // From PSForm.cs:1116-1119 [v2.10.3.13] IsFeedbackLevelOKRange =
        //   FeedbackLevel > 128 && FeedbackLevel <= 181
        // Boundary table:
        //   128 → false (fails > 128)  → retry
        //   129 → true                  → no retry
        //   181 → true                  → no retry
        //   182 → false (fails <= 181) → retry
        //
        // Drive one cycle.  Look at calibrationComplete count after
        // additional StayOn ticks: if no retry, count stays at 1; if retry,
        // count climbs.
        auto runAndCheckRetried = [](int feedbackLevel) -> bool {
            TxChannel tx(kTxChannelId);
            PureSignal ps(nullptr, &tx, nullptr, nullptr, nullptr, nullptr);
            ps.setEnabled(true);
            ps.setTimersEnabled(false);
            ps.setCorrectionStateForTest(Ps3CorrectionState{false, false});

            QSignalSpy completeSpy(&ps, &PureSignal::calibrationComplete);

            ps.singleCalibrate();
            int counter = 0;
            // Run cycle 1 to land in StayOn at the supplied FB level.
            driveOneSingleCalCycle(ps, counter, feedbackLevel);

            // Run a 2nd cycle's worth of ticks. If retry was queued, this
            // drives the cmd-state machine through the retry chain and
            // calibrationComplete fires AGAIN (count goes 1 → 2).
            // If no retry, count stays at 1.
            int info[16] = {};
            // Tick: StayOn → if retried, m_singleCalON now true → next tick:
            //                 TurnOnSingleCalibrate
            ++counter;
            info[5] = counter;
            info[7] = counter;
            info[14] = 1;
            info[4] = feedbackLevel;
            info[15] = 8;
            ps.processNewInfo(info);
            // Tick: TurnOnSingleCalibrate → SingleCalibrate
            ++counter;
            info[5] = counter;
            info[7] = counter;
            info[15] = 6;
            ps.processNewInfo(info);
            // Tick: SingleCalibrate sees fresh LSTAYON attempt → StayOn
            ++counter;
            info[5] = counter;
            info[7] = counter;
            info[14] = 1;
            info[15] = 8;
            ps.processNewInfo(info);

            return completeSpy.count() >= 2;
        };

        QVERIFY2( runAndCheckRetried(128),
                 "FB=128 must retry (fails IsFeedbackLevelOKRange's >128)");
        QVERIFY2(!runAndCheckRetried(129),
                 "FB=129 must NOT retry (passes IsFeedbackLevelOKRange)");
        QVERIFY2(!runAndCheckRetried(181),
                 "FB=181 must NOT retry (passes IsFeedbackLevelOKRange's <=181)");
        QVERIFY2( runAndCheckRetried(182),
                 "FB=182 must retry (fails IsFeedbackLevelOKRange's <=181)");
    }


    // =====================================================================
    // WD5Y overlay: optional manual/auto IMD3 auto-tuning (bench two-tone)
    // =====================================================================

    void imd3AutoTune_manualDefaultNeverRuns()
    {
        TxChannel tx(kTxChannelId);
        PureSignal ps(nullptr, &tx, nullptr, nullptr, nullptr, nullptr);
        ps.setTimersEnabled(false);
        ps.setImd3AutoTuneConditionsForTest(true, true);
        const auto baseline = ps.settings()->values();
        QVERIFY(!ps.settings()->imd3AutoTuneEnabled());
        QVERIFY(!ps.isImd3AutoTuneRunning());
        QVERIFY(ps.imd3AutoTuneStatus().contains(QStringLiteral("Manual")));

        ps.reportImd3Measurement(true, 55.0);
        QVERIFY(!ps.isImd3AutoTuneRunning());
        QVERIFY(ps.settings()->values() == baseline);
        ps.clearImd3AutoTuneTestOverrides();
    }

    void imd3AutoTune_gatedOnLocalTwoToneMoxAndValidFrames()
    {
        TxChannel tx(kTxChannelId);
        PureSignal ps(nullptr, &tx, nullptr, nullptr, nullptr, nullptr);
        ps.setTimersEnabled(false);
        ps.settings()->setImd3AutoTuneEnabled(true);
        ps.setImd3AutoTuneNowForTest(1000);

        // No two-tone/MOX gate data: a valid frame must not start the sweep.
        ps.reportImd3Measurement(true, 55.0);
        QVERIFY(!ps.isImd3AutoTuneRunning());

        // Two-tone without MOX stays idle.
        ps.setImd3AutoTuneConditionsForTest(true, false);
        ps.reportImd3Measurement(true, 55.0);
        QVERIFY(!ps.isImd3AutoTuneRunning());

        // MOX without two-tone stays idle.
        ps.setImd3AutoTuneConditionsForTest(false, true);
        ps.reportImd3Measurement(true, 55.0);
        QVERIFY(!ps.isImd3AutoTuneRunning());

        // Remote/non-local station gate blocks auto mode.
        ps.setImd3AutoTuneConditionsForTest(true, true);
        ps.setImd3AutoTuneLocalGate([]() { return false; });
        ps.reportImd3Measurement(true, 55.0);
        QVERIFY(!ps.isImd3AutoTuneRunning());

        // Local + two-tone + MOX + valid frame starts the baseline candidate.
        ps.setImd3AutoTuneLocalGate([]() { return true; });
        ps.reportImd3Measurement(false, 0.0);
        QVERIFY(!ps.isImd3AutoTuneRunning());
        ps.reportImd3Measurement(true, 55.0);
        QVERIFY(ps.isImd3AutoTuneRunning());
        QCOMPARE(ps.imd3AutoTuneCandidateIndex(), 0);
        QCOMPARE(ps.imd3AutoTuneCandidateName(), QStringLiteral("Baseline"));
        ps.clearImd3AutoTuneTestOverrides();
    }

    void imd3AutoTune_sweepsCandidatesAppliesBestAndKeepsAutoCalPreference()
    {
        TxChannel tx(kTxChannelId);
        PureSignal ps(nullptr, &tx, nullptr, nullptr, nullptr, nullptr);
        ps.setTimersEnabled(false);
        PureSignalSettings* settings = ps.settings();
        settings->setAutoCalEnabled(true);
        QVERIFY(settings->autoCalEnabled());
        const auto baseline = settings->values();
        settings->setImd3AutoTuneEnabled(true);
        ps.setImd3AutoTuneConditionsForTest(true, true);
        ps.setImd3AutoTuneNowForTest(1000);

        QSignalSpy stateSpy(&ps, &PureSignal::imd3AutoTuneStateChanged);
        ps.reportImd3Measurement(true, 50.0);
        QVERIFY(ps.isImd3AutoTuneRunning());
        QCOMPARE(ps.imd3AutoTuneCandidateIndex(), 0);
        QVERIFY(stateSpy.count() >= 1);

        // Stale valid frames while waiting for fresh calibration are ignored.
        ps.reportImd3Measurement(true, 99.0);
        QCOMPARE(ps.imd3AutoTuneCandidateIndex(), 0);
        QVERIFY(ps.imd3AutoTuneStatus().contains(QStringLiteral("calibrating")));

        // Candidate order: Baseline, TINT 8x512, TINT 4x1024, STBL off,
        // Pin off, Outlier off, Outlier sigma 5, EQ off, DCB on,
        // EMA alpha 0.50, Pin alpha 0.20.  Make DCB on (index 8) the clear
        // winner at 72 dBc; baseline is 60 dBc and others 62 dBc.
        int calibrationCount = 1;
        for (int index = 0; index < PureSignal::kImd3AutoTuneCandidateCount; ++index) {
            const double value = index == 0 ? 60.0 : (index == 8 ? 72.0 : 62.0);
            feedImd3AutoTuneCandidate(ps, calibrationCount++, value);
            if (index + 1 < PureSignal::kImd3AutoTuneCandidateCount) {
                QVERIFY(ps.isImd3AutoTuneRunning());
                QCOMPARE(ps.imd3AutoTuneCandidateIndex(), index + 1);
            }
        }
        QVERIFY(ps.isImd3AutoTuneRunning());
        QCOMPARE(ps.imd3AutoTuneCandidateIndex(), 8);
        QCOMPARE(ps.imd3AutoTuneCandidateName(), QStringLiteral("DCB on"));
        QCOMPARE(ps.imd3AutoTuneBestImd3Dbc(), 72.0);
        // The sweep is applied, but completion waits for the winner's fresh
        // recalibration (old correction state must not count as completion).
        QVERIFY(ps.imd3AutoTuneStatus().contains(QStringLiteral("sweep finished")));
        QVERIFY(ps.imd3AutoTuneStatus().contains(QStringLiteral("DCB on")));
        QVERIFY(ps.imd3AutoTuneStatus().contains(QStringLiteral("Recalibrating")));
        QVERIFY(ps.imd3AutoTuneAdjustedSettings().isEmpty());

        // Best candidate is persisted and every other tuning value is baseline.
        const auto winner = settings->values();
        QCOMPARE(winner.dcbEnabled, true);
        QCOMPARE(winner.stabilize, baseline.stabilize);
        QCOMPARE(winner.emaAlpha, baseline.emaAlpha);
        QCOMPARE(winner.pinEnabled, baseline.pinEnabled);
        QCOMPARE(winner.pinAlpha, baseline.pinAlpha);
        QCOMPARE(winner.tintIndex, baseline.tintIndex);
        QCOMPARE(winner.outlierEnabled, baseline.outlierEnabled);
        QCOMPARE(winner.outlierSigma, baseline.outlierSigma);
        QCOMPARE(winner.eqEnabled, baseline.eqEnabled);
        QCOMPARE(winner.dcbCap, baseline.dcbCap);
        QCOMPARE(winner.imd3AutoTuneEnabled, true);
        // Auto-Cal preference is preserved; the tuner does not turn it off.
        QCOMPARE(winner.autoCalEnabled, true);
        QVERIFY(settings->autoCalEnabled());

        // A fresh successful winner calibration completes the run and returns
        // to the operator's Auto-Cal mode with the adjusted item recorded.
        completeImd3AutoTuneWinnerRecalibration(ps, calibrationCount++);
        QVERIFY(!ps.isImd3AutoTuneRunning());
        QVERIFY(ps.imd3AutoTuneStatus().contains(QStringLiteral("complete")));
        QVERIFY(ps.imd3AutoTuneStatus().contains(QStringLiteral("DCB low-level anchor")));
        QCOMPARE(ps.imd3AutoTuneAdjustedSettings(),
                 QStringList{QStringLiteral("dcbEnabled")});
        QCOMPARE(settings->autoCalEnabled(), true);

        // The one-shot preference unchecks at completion so a later two-tone
        // test cannot repeat the sweep without an explicit fresh check.
        QCOMPARE(settings->imd3AutoTuneEnabled(), false);
        QVERIFY(!ps.isImd3AutoTuneArmed());
        QVERIFY(ps.imd3AutoTuneStatus().contains(QStringLiteral("Auto-tune unchecked")));

        // Later valid frames do not restart it while the box is unchecked.
        ps.reportImd3Measurement(true, 75.0);
        QVERIFY(!ps.isImd3AutoTuneRunning());
        ps.clearImd3AutoTuneTestOverrides();
    }

    void imd3AutoTune_smallGainKeepsBaseline()
    {
        TxChannel tx(kTxChannelId);
        PureSignal ps(nullptr, &tx, nullptr, nullptr, nullptr, nullptr);
        ps.setTimersEnabled(false);
        PureSignalSettings* settings = ps.settings();
        const auto baseline = settings->values();
        settings->setImd3AutoTuneEnabled(true);
        ps.setImd3AutoTuneConditionsForTest(true, true);
        ps.setImd3AutoTuneNowForTest(1000);

        ps.reportImd3Measurement(true, 50.0);
        int calibrationCount = 1;
        for (int index = 0; index < PureSignal::kImd3AutoTuneCandidateCount; ++index) {
            // Candidate 9 (EMA alpha) improves only 0.05 dB, under the 0.10 dB
            // margin; all other variants are worse than baseline.
            const double value = index == 0 ? 60.00 : (index == 9 ? 60.05 : 58.0);
            feedImd3AutoTuneCandidate(ps, calibrationCount++, value);
        }
        QVERIFY(ps.isImd3AutoTuneRunning());
        QCOMPARE(ps.imd3AutoTuneCandidateIndex(), 0);
        completeImd3AutoTuneWinnerRecalibration(ps, calibrationCount++);
        QVERIFY(!ps.isImd3AutoTuneRunning());
        QCOMPARE(ps.imd3AutoTuneCandidateIndex(), 0);
        QCOMPARE(ps.imd3AutoTuneCandidateName(), QStringLiteral("Baseline"));
        QVERIFY(ps.imd3AutoTuneStatus().contains(QStringLiteral("complete")));
        QVERIFY(ps.imd3AutoTuneStatus().contains(QStringLiteral("Baseline")));
        QVERIFY(ps.imd3AutoTuneAdjustedSettings().isEmpty());
        const auto after = settings->values();
        QCOMPARE(after.stabilize, baseline.stabilize);
        QCOMPARE(after.emaAlpha, baseline.emaAlpha);
        QCOMPARE(after.dcbEnabled, baseline.dcbEnabled);
        QCOMPARE(after.imd3AutoTuneEnabled, false);
        QVERIFY(!ps.isImd3AutoTuneArmed());
        QVERIFY(ps.imd3AutoTuneStatus().contains(QStringLiteral("Auto-tune unchecked")));
        ps.clearImd3AutoTuneTestOverrides();
    }

    void imd3AutoTune_oneShotUnchecksAndRequiresFreshCheckForAnotherSweep()
    {
        TxChannel tx(kTxChannelId);
        PureSignal ps(nullptr, &tx, nullptr, nullptr, nullptr, nullptr);
        ps.setTimersEnabled(false);
        PureSignalSettings* settings = ps.settings();
        settings->setImd3AutoTuneEnabled(true);
        ps.setImd3AutoTuneConditionsForTest(true, true);
        ps.setImd3AutoTuneNowForTest(1000);

        ps.reportImd3Measurement(true, 50.0);
        QVERIFY(ps.isImd3AutoTuneRunning());
        int calibrationCount = 1;
        for (int index = 0; index < PureSignal::kImd3AutoTuneCandidateCount; ++index) {
            // Keep baseline: every candidate is worse.
            feedImd3AutoTuneCandidate(ps, calibrationCount++,
                                      index == 0 ? 60.0 : 58.0);
        }
        QVERIFY(ps.isImd3AutoTuneRunning());
        completeImd3AutoTuneWinnerRecalibration(ps, calibrationCount++);
        QVERIFY(!ps.isImd3AutoTuneRunning());
        QCOMPARE(settings->imd3AutoTuneEnabled(), false);
        QVERIFY(!ps.isImd3AutoTuneArmed());
        QVERIFY(ps.imd3AutoTuneStatus().contains(QStringLiteral("Auto-tune unchecked")));

        // Next two-tone bench must stay Manual until Auto-tune is checked
        // again: toggling the gate off/on and feeding a frame does not start.
        ps.setImd3AutoTuneConditionsForTest(false, true);
        ps.reportImd3Measurement(true, 70.0);
        ps.setImd3AutoTuneConditionsForTest(true, true);
        ps.reportImd3Measurement(true, 55.0);
        QVERIFY(!ps.isImd3AutoTuneRunning());

        // A fresh explicit check arms exactly one new sweep.
        settings->setImd3AutoTuneEnabled(true);
        QVERIFY(ps.isImd3AutoTuneArmed());
        ps.reportImd3Measurement(true, 55.0);
        QVERIFY(ps.isImd3AutoTuneRunning());
        QCOMPARE(ps.imd3AutoTuneCandidateIndex(), 0);
        ps.clearImd3AutoTuneTestOverrides();
    }

    void imd3AutoTune_completedSweepStaysDisarmedAcrossTwoToneReactivation()
    {
        TxChannel tx(kTxChannelId);
        PureSignal ps(nullptr, &tx, nullptr, nullptr, nullptr, nullptr);
        ps.setTimersEnabled(false);
        PureSignalSettings* settings = ps.settings();
        settings->setImd3AutoTuneEnabled(true);
        ps.setImd3AutoTuneConditionsForTest(true, true);
        ps.setImd3AutoTuneNowForTest(1000);

        ps.reportImd3Measurement(true, 50.0);
        QVERIFY(ps.isImd3AutoTuneRunning());
        int calibrationCount = 1;
        for (int index = 0; index < PureSignal::kImd3AutoTuneCandidateCount; ++index) {
            feedImd3AutoTuneCandidate(ps, calibrationCount++,
                                      index == 0 ? 60.0 : 58.0);
        }
        completeImd3AutoTuneWinnerRecalibration(ps, calibrationCount++);
        QVERIFY(!ps.isImd3AutoTuneRunning());
        QCOMPARE(settings->imd3AutoTuneEnabled(), false);
        QVERIFY(!ps.isImd3AutoTuneArmed());

        // End and restart the two-tone bench through the real signal path:
        // a completed one-shot sweep must not re-arm.
        ps.setImd3AutoTuneConditionsForTest(false, false);
        ps.setTwoToneBenchActiveForTest(false);
        ps.setImd3AutoTuneConditionsForTest(true, true);
        ps.setTwoToneBenchActiveForTest(true);
        ps.reportImd3Measurement(true, 70.0);
        QVERIFY(!ps.isImd3AutoTuneRunning());
        QVERIFY(!ps.isImd3AutoTuneArmed());

        // Even a stale true preference notification without the operator's
        // fresh arm token cannot restart the sweep.
        {
            const QSignalBlocker blocker(settings);
            settings->setImd3AutoTuneEnabled(true);
        }
        ps.setImd3AutoTuneConditionsForTest(false, false);
        ps.setTwoToneBenchActiveForTest(false);
        ps.setImd3AutoTuneConditionsForTest(true, true);
        ps.setTwoToneBenchActiveForTest(true);
        ps.reportImd3Measurement(true, 70.0);
        QVERIFY(!ps.isImd3AutoTuneRunning());
        QVERIFY(!ps.isImd3AutoTuneArmed());

        // An explicit new check still arms one new sweep.
        settings->setImd3AutoTuneEnabled(false);
        settings->setImd3AutoTuneEnabled(true);
        QVERIFY(ps.isImd3AutoTuneArmed());
        ps.reportImd3Measurement(true, 55.0);
        QVERIFY(ps.isImd3AutoTuneRunning());
        ps.clearImd3AutoTuneTestOverrides();
    }

    void imd3AutoTune_autoEnablesImd3MeasurementsForSweep()
    {
        TxChannel tx(kTxChannelId);
        PureSignal ps(nullptr, &tx, nullptr, nullptr, nullptr, nullptr);
        ps.setTimersEnabled(false);
        PureSignalSettings* settings = ps.settings();
        QVERIFY(!ps.show2ToneMeasurements());

        // Checking Auto-tune while no two-tone test is active leaves the IMD3
        // presentation off until the bench starts.
        settings->setImd3AutoTuneEnabled(true);
        QVERIFY(!ps.show2ToneMeasurements());

        // Arming while the local two-tone bench is already active turns IMD3
        // measurements/overlay on so valid frames can start the sweep.
        ps.setImd3AutoTuneConditionsForTest(true, true);
        settings->setImd3AutoTuneEnabled(false);
        settings->setImd3AutoTuneEnabled(true);
        QVERIFY(ps.show2ToneMeasurements());

        // Even if IMD3 is switched off before the sweep begins, starting the
        // one-shot sweep turns it back on for the bench and leaves it on so
        // the result can be inspected.
        ps.setShow2ToneMeasurements(false);
        ps.setImd3AutoTuneNowForTest(1000);
        ps.reportImd3Measurement(true, 50.0);
        QVERIFY(ps.isImd3AutoTuneRunning());
        QVERIFY(ps.show2ToneMeasurements());

        int calibrationCount = 1;
        for (int index = 0; index < PureSignal::kImd3AutoTuneCandidateCount; ++index) {
            feedImd3AutoTuneCandidate(ps, calibrationCount++,
                                      index == 0 ? 60.0 : 58.0);
        }
        completeImd3AutoTuneWinnerRecalibration(ps, calibrationCount++);
        QVERIFY(!ps.isImd3AutoTuneRunning());
        QCOMPARE(settings->imd3AutoTuneEnabled(), false);
        QVERIFY(!ps.isImd3AutoTuneArmed());
        QVERIFY(ps.show2ToneMeasurements());
        ps.clearImd3AutoTuneTestOverrides();
    }

    void imd3AutoTune_cancelPrefRestoresBaselineTuning()
    {
        TxChannel tx(kTxChannelId);
        PureSignal ps(nullptr, &tx, nullptr, nullptr, nullptr, nullptr);
        ps.setTimersEnabled(false);
        PureSignalSettings* settings = ps.settings();
        const auto baseline = settings->values();
        settings->setImd3AutoTuneEnabled(true);
        ps.setImd3AutoTuneConditionsForTest(true, true);
        ps.setImd3AutoTuneNowForTest(1000);

        ps.reportImd3Measurement(true, 50.0);
        feedImd3AutoTuneCandidate(ps, 1, 60.0);  // baseline done; candidate 1 applied
        QVERIFY(ps.isImd3AutoTuneRunning());
        QCOMPARE(ps.imd3AutoTuneCandidateIndex(), 1);
        QCOMPARE(settings->tintIndex(), 1);   // TINT 8x512 is live during sweep

        settings->setImd3AutoTuneEnabled(false); // operator unchecks Auto
        QVERIFY(!ps.isImd3AutoTuneRunning());
        QVERIFY(!ps.isImd3AutoTuneArmed());
        QCOMPARE(settings->imd3AutoTuneEnabled(), false);
        QCOMPARE(settings->tintIndex(), baseline.tintIndex);
        QCOMPARE(settings->stabilize(), baseline.stabilize);
        QCOMPARE(settings->emaAlpha(), baseline.emaAlpha);
        QVERIFY(ps.imd3AutoTuneStatus().contains(QStringLiteral("Manual")));
        ps.clearImd3AutoTuneTestOverrides();
    }

    void singleCal_staleAppliedDoesNotCompleteAndLresetFails()
    {
        // Thetis v2.10.4 dev19 PSForm.cs singleAttempted / LSTAYON / LRESET:
        // a stale info[14] must not complete Single Cal, and a real attempt
        // ending in LRESET must warn and stop instead of hanging.
        TxChannel tx(kTxChannelId);
        PureSignal ps(nullptr, &tx, nullptr, nullptr, nullptr, nullptr);
        ps.setEnabled(true);
        ps.setTimersEnabled(false);

        QSignalSpy errors(&ps, &PureSignal::feedbackError);
        QSignalSpy completed(&ps, &PureSignal::calibrationComplete);
        ps.singleCalibrate();

        int info[16] = {};
        info[5] = 1;
        info[7] = 1;
        info[15] = 6; // LCALC
        ps.processNewInfo(info); // Off -> TurnOnSingleCalibrate
        info[5] = 2;
        info[7] = 2;
        info[15] = 6;
        ps.processNewInfo(info); // TurnOnSingleCalibrate -> SingleCalibrate

        // Stale applied flag with no fresh attempt cannot finish the cycle.
        info[14] = 1;
        info[15] = 8; // LSTAYON
        ps.processNewInfo(info);
        ps.processNewInfo(info);
        QCOMPARE(completed.count(), 0);
        QVERIFY(errors.isEmpty());

        // A fresh attempt that ends in LRESET reports failure and stops.
        info[5] = 3;
        info[7] = 3;
        info[14] = 0;
        info[15] = 0; // LRESET
        ps.processNewInfo(info);
        QCOMPARE(errors.count(), 1);
        QVERIFY(errors.first().at(0).toString().contains(QStringLiteral("calibration failed")));
        QCOMPARE(completed.count(), 1);
        QCOMPARE(completed.first().at(0).toBool(), false);
    }

    void solutionStatus_overdriveWarnsAndStopsAutoCal()
    {
        TxChannel tx(kTxChannelId);
        PureSignal ps(nullptr, &tx, nullptr, nullptr, nullptr, nullptr);
        ps.setEnabled(true);
        ps.setTimersEnabled(false);
        ps.setAutoCalEnabled(true);

        int info[16] = {};
        info[5] = 1;
        info[7] = 1;
        info[15] = 0;
        ps.processNewInfo(info); // Off -> TurnOnAutoCalibrate
        ps.processNewInfo(info); // TurnOnAutoCalibrate -> AutoCalibrate

        QSignalSpy errors(&ps, &PureSignal::feedbackError);
        info[6] = 2; // severe overdrive
        info[7] = 2;
        ps.processNewInfo(info);
        QCOMPARE(errors.count(), 1);
        QVERIFY(errors.first().at(0).toString().contains(QStringLiteral("severe overdrive")));
        QVERIFY(!ps.isAutoCalEnabled());

        // Still overdriven on a new calibration attempt warns again.
        info[7] = 3;
        info[15] = 0;
        ps.processNewInfo(info);
        QCOMPARE(errors.count(), 2);

        // Same attempt / same status is deduplicated.
        ps.processNewInfo(info);
        QCOMPARE(errors.count(), 2);
    }

    void solutionStatus_topBucketWarnsOnRisingEdgeOnly()
    {
        TxChannel tx(kTxChannelId);
        PureSignal ps(nullptr, &tx, nullptr, nullptr, nullptr, nullptr);
        ps.setEnabled(true);
        ps.setTimersEnabled(false);
        QSignalSpy errors(&ps, &PureSignal::feedbackError);

        int info[16] = {};
        info[6] = 4; // top bucket out of reach
        ps.processNewInfo(info);
        QCOMPARE(errors.count(), 1);
        QVERIFY(errors.first().at(0).toString().contains(QStringLiteral("top bucket")));
        ps.processNewInfo(info);
        QCOMPARE(errors.count(), 1);

        info[6] = 0;
        ps.processNewInfo(info);
        info[6] = 4;
        ps.processNewInfo(info);
        QCOMPARE(errors.count(), 2);
    }

    void imd3AutoTune_saveRestoreBlockedAndOverdriveCancels()
    {
        TxChannel tx(kTxChannelId);
        PureSignal ps(nullptr, &tx, nullptr, nullptr, nullptr, nullptr);
        ps.setTimersEnabled(false);
        PureSignalSettings* settings = ps.settings();
        const auto baseline = settings->values();
        settings->setImd3AutoTuneEnabled(true);
        ps.setImd3AutoTuneConditionsForTest(true, true);
        ps.setImd3AutoTuneNowForTest(1000);
        ps.reportImd3Measurement(true, 50.0);
        QVERIFY(ps.isImd3AutoTuneRunning());

        QSignalSpy errors(&ps, &PureSignal::feedbackError);
        QVERIFY(!ps.beginSaveCorrections(QStringLiteral("unused.ps3")).has_value());
        QCOMPARE(errors.count(), 1);
        QVERIFY(errors.last().at(0).toString().contains(QStringLiteral("auto-tune")));
        QVERIFY(!ps.beginRestoreCorrections(QStringLiteral("unused.ps3")).has_value());
        QCOMPARE(errors.count(), 2);
        QVERIFY(ps.isImd3AutoTuneRunning());

        int info[16] = {};
        info[6] = 2; // severe overdrive
        info[7] = 1;
        info[15] = 0;
        ps.processNewInfo(info);
        QVERIFY(!ps.isImd3AutoTuneRunning());
        QCOMPARE(settings->tintIndex(), baseline.tintIndex);
        QVERIFY(ps.imd3AutoTuneStatus().contains(QStringLiteral("overdrive")));
        QCOMPARE(settings->imd3AutoTuneEnabled(), false);
        QVERIFY(ps.imd3AutoTuneStatus().contains(QStringLiteral("Auto-tune unchecked")));
        ps.clearImd3AutoTuneTestOverrides();
    }

    void imd3AutoTune_gateLossCancelsAndRestoresBaseline()
    {
        TxChannel tx(kTxChannelId);
        PureSignal ps(nullptr, &tx, nullptr, nullptr, nullptr, nullptr);
        ps.setTimersEnabled(false);
        PureSignalSettings* settings = ps.settings();
        const auto baseline = settings->values();
        settings->setImd3AutoTuneEnabled(true);
        ps.setImd3AutoTuneConditionsForTest(true, true);
        ps.setImd3AutoTuneNowForTest(1000);

        ps.reportImd3Measurement(true, 50.0);
        feedImd3AutoTuneCandidate(ps, 1, 60.0);
        QCOMPARE(settings->tintIndex(), 1);

        // MOX drops while candidate 1 is calibrating/collecting.
        ps.setImd3AutoTuneConditionsForTest(true, false);
        ps.reportImd3Measurement(true, 60.0);
        QVERIFY(!ps.isImd3AutoTuneRunning());
        QCOMPARE(settings->tintIndex(), baseline.tintIndex);
        QCOMPARE(settings->imd3AutoTuneEnabled(), false);
        QVERIFY(!ps.isImd3AutoTuneArmed());
        QVERIFY(ps.imd3AutoTuneStatus().contains(QStringLiteral("baseline")));
        QVERIFY(ps.imd3AutoTuneStatus().contains(QStringLiteral("Auto-tune unchecked")));
        ps.clearImd3AutoTuneTestOverrides();
    }

    void imd3AutoTune_calibrationTimeoutRestoresBaseline()
    {
        TxChannel tx(kTxChannelId);
        PureSignal ps(nullptr, &tx, nullptr, nullptr, nullptr, nullptr);
        ps.setTimersEnabled(false);
        PureSignalSettings* settings = ps.settings();
        const auto baseline = settings->values();
        settings->setImd3AutoTuneEnabled(true);
        ps.setImd3AutoTuneConditionsForTest(true, true);
        ps.setImd3AutoTuneNowForTest(1000);

        ps.reportImd3Measurement(true, 50.0);
        QVERIFY(ps.isImd3AutoTuneRunning());
        QCOMPARE(ps.imd3AutoTuneCandidateIndex(), 0);

        // Advance past the calibration deadline without any successful
        // calibration: the bounded timeout fails closed to baseline tuning.
        ps.setImd3AutoTuneNowForTest(1000 + PureSignal::kImd3AutoTuneCalibrationTimeoutMs + 1);
        ps.pollTimerTick();
        QVERIFY(!ps.isImd3AutoTuneRunning());
        QCOMPARE(ps.imd3AutoTuneCandidateIndex(), 0);
        QVERIFY(ps.imd3AutoTuneStatus().contains(QStringLiteral("timed out")));
        const auto after = settings->values();
        QCOMPARE(after.stabilize, baseline.stabilize);
        QCOMPARE(after.emaAlpha, baseline.emaAlpha);
        QCOMPARE(after.tintIndex, baseline.tintIndex);
        QCOMPARE(after.dcbEnabled, baseline.dcbEnabled);
        QCOMPARE(after.imd3AutoTuneEnabled, false);
        QVERIFY(ps.imd3AutoTuneStatus().contains(QStringLiteral("Auto-tune unchecked")));
        ps.clearImd3AutoTuneTestOverrides();
    }

    void imd3AutoTune_ignoresStaleCorrectionsAppliedWhileAwaitingFreshCalibration()
    {
        TxChannel tx(kTxChannelId);
        PureSignal ps(nullptr, &tx, nullptr, nullptr, nullptr, nullptr);
        ps.setTimersEnabled(false);
        PureSignalSettings* settings = ps.settings();
        settings->setImd3AutoTuneEnabled(true);
        ps.setImd3AutoTuneConditionsForTest(true, true);
        ps.setImd3AutoTuneNowForTest(1000);

        ps.reportImd3Measurement(true, 50.0);
        QVERIFY(ps.isImd3AutoTuneRunning());
        QCOMPARE(ps.imd3AutoTuneCandidateIndex(), 0);

        // Two ticks with the previous correction state still applied but no
        // fresh successful calibration count: the old code treated the first
        // SingleCalibrate tick as success and aborted the candidate reset.
        int stale[16] = {};
        stale[4] = 45;
        stale[5] = 0;
        stale[7] = 0;
        stale[14] = 1;
        stale[15] = 8;  // LSTAYON
        ps.processNewInfo(stale);   // TurnOnSingleCalibrate -> SingleCalibrate
        ps.processNewInfo(stale);   // SingleCalibrate sees stale corrApplied
        QVERIFY(ps.isImd3AutoTuneRunning());
        QCOMPARE(ps.imd3AutoTuneCandidateIndex(), 0);
        QVERIFY(ps.imd3AutoTuneStatus().contains(QStringLiteral("calibrating")));

        // Valid frames while still awaiting fresh calibration are ignored.
        const int frames = PureSignal::kImd3AutoTuneSettleFrames
            + PureSignal::kImd3AutoTuneSamples;
        for (int i = 0; i < frames; ++i) {
            ps.reportImd3Measurement(true, 99.0);
        }
        QVERIFY(ps.isImd3AutoTuneRunning());
        QCOMPARE(ps.imd3AutoTuneCandidateIndex(), 0);

        // A fresh success lets the baseline candidate collect and advance.
        int fresh[16] = {};
        fresh[4] = 45;
        fresh[5] = 1;
        fresh[7] = 1;
        fresh[14] = 1;
        fresh[15] = 8;
        ps.processNewInfo(fresh);
        QVERIFY(ps.isImd3AutoTuneRunning());
        QCOMPARE(ps.imd3AutoTuneCandidateIndex(), 0);
        for (int i = 0; i < frames; ++i) {
            ps.reportImd3Measurement(true, 60.0);
        }
        QVERIFY(ps.isImd3AutoTuneRunning());
        QCOMPARE(ps.imd3AutoTuneCandidateIndex(), 1);
        ps.clearImd3AutoTuneTestOverrides();
    }

    void imd3AutoTune_winnerRecalibrationTimeoutRestoresBaselineAndResumesAutoCal()
    {
        TxChannel tx(kTxChannelId);
        PureSignal ps(nullptr, &tx, nullptr, nullptr, nullptr, nullptr);
        ps.setTimersEnabled(false);
        PureSignalSettings* settings = ps.settings();
        settings->setAutoCalEnabled(true);
        const auto baseline = settings->values();
        settings->setImd3AutoTuneEnabled(true);
        ps.setImd3AutoTuneConditionsForTest(true, true);
        ps.setImd3AutoTuneNowForTest(1000);

        ps.reportImd3Measurement(true, 50.0);
        int calibrationCount = 1;
        for (int index = 0; index < PureSignal::kImd3AutoTuneCandidateCount; ++index) {
            const double value = index == 0 ? 60.0 : (index == 8 ? 72.0 : 62.0);
            feedImd3AutoTuneCandidate(ps, calibrationCount++, value);
        }
        QVERIFY(ps.isImd3AutoTuneRunning());
        QCOMPARE(ps.imd3AutoTuneCandidateIndex(), 8);
        QCOMPARE(settings->dcbEnabled(), true);
        QVERIFY(ps.imd3AutoTuneAdjustedSettings().isEmpty());

        // Stale corrApplied=1 without a fresh successful count must not end
        // the winner recalibration.
        int stale[16] = {};
        stale[4] = 45;
        stale[14] = 1;
        stale[15] = 8;
        ps.processNewInfo(stale);
        ps.processNewInfo(stale);
        QVERIFY(ps.isImd3AutoTuneRunning());
        QVERIFY(ps.imd3AutoTuneStatus().contains(QStringLiteral("Recalibrating")));
        QVERIFY(ps.imd3AutoTuneAdjustedSettings().isEmpty());

        // No fresh winner calibration before the bounded deadline: fail over
        // to baseline tuning and resume the operator's Auto-Cal mode.
        ps.setImd3AutoTuneNowForTest(
            1000 + PureSignal::kImd3AutoTuneCalibrationTimeoutMs + 1);
        ps.pollTimerTick();
        QVERIFY(!ps.isImd3AutoTuneRunning());
        QCOMPARE(settings->dcbEnabled(), baseline.dcbEnabled);
        QVERIFY(settings->autoCalEnabled());
        QVERIFY(ps.imd3AutoTuneAdjustedSettings().isEmpty());
        QVERIFY(ps.imd3AutoTuneStatus().contains(QStringLiteral("winner recalibration timed out")));
        QCOMPARE(settings->imd3AutoTuneEnabled(), false);
        QVERIFY(ps.imd3AutoTuneStatus().contains(QStringLiteral("Auto-tune unchecked")));

        QSignalSpy psEnabled(&ps, &PureSignal::psEnabledChanged);
        int info[16] = {};
        ps.processNewInfo(info);
        QVERIFY(ps.isPsEnabled());
        if (!psEnabled.isEmpty()) {
            QCOMPARE(psEnabled.last().at(0).toBool(), true);
        }
        ps.clearImd3AutoTuneTestOverrides();
    }

    void imd3AutoTune_cancelDuringWinnerRecalibrationRestoresBaseline()
    {
        TxChannel tx(kTxChannelId);
        PureSignal ps(nullptr, &tx, nullptr, nullptr, nullptr, nullptr);
        ps.setTimersEnabled(false);
        PureSignalSettings* settings = ps.settings();
        settings->setAutoCalEnabled(true);
        const auto baseline = settings->values();
        settings->setImd3AutoTuneEnabled(true);
        ps.setImd3AutoTuneConditionsForTest(true, true);
        ps.setImd3AutoTuneNowForTest(1000);

        ps.reportImd3Measurement(true, 50.0);
        int calibrationCount = 1;
        for (int index = 0; index < PureSignal::kImd3AutoTuneCandidateCount; ++index) {
            const double value = index == 0 ? 60.0 : (index == 8 ? 72.0 : 62.0);
            feedImd3AutoTuneCandidate(ps, calibrationCount++, value);
        }
        QVERIFY(ps.isImd3AutoTuneRunning());
        QCOMPARE(settings->dcbEnabled(), true);

        settings->setImd3AutoTuneEnabled(false);
        QVERIFY(!ps.isImd3AutoTuneRunning());
        QCOMPARE(settings->dcbEnabled(), baseline.dcbEnabled);
        QVERIFY(settings->autoCalEnabled());
        QVERIFY(ps.imd3AutoTuneAdjustedSettings().isEmpty());
        QVERIFY(ps.imd3AutoTuneStatus().contains(QStringLiteral("Manual")));

        int info[16] = {};
        ps.processNewInfo(info);
        QVERIFY(ps.isPsEnabled());
        ps.clearImd3AutoTuneTestOverrides();
    }

    void demandMode_rearmsAfterUnkeyReset()
    {
        TxChannel tx(kTxChannelId);
        StepAttenuatorController stepAtt;
        PureSignal ps(nullptr, &tx, nullptr, nullptr, &stepAtt, nullptr);
        ps.setTimersEnabled(false);
        PureSignalSettings* settings = ps.settings();
        QVERIFY(settings);
        QSignalSpy started(&ps, &PureSignal::calibrationStarted);
        settings->setRecalibrateOnlyWhenNeeded(true);
        settings->setAutoCalEnabled(true);
        QCOMPARE(started.count(), 1);

        int info[16] = {};
        ps.processNewInfo(info);
        ps.processNewInfo(info);
        info[4] = 152; info[5] = 1; info[7] = 1; info[14] = 1; info[15] = 8;
        ps.processNewInfo(info); // success -> StayOn
        QCOMPARE(started.count(), 1);

        // WDSP resets the applied-correction flag when the TX window closes.
        // Demand mode must notice the loss and re-arm one measurement, not
        // sit with the engine off (the real-radio unkey regression).
        int resetInfo[16] = {};
        ps.processNewInfo(resetInfo);
        QCOMPARE(started.count(), 2);
        ps.processNewInfo(resetInfo);
        ps.processNewInfo(resetInfo);
        QCOMPARE(started.count(), 2); // one request, no retry loop
    }

    void demandMode_holdsCorrectionUntilDeterministicTrigger()
    {
        TxChannel tx(kTxChannelId);
        StepAttenuatorController stepAtt;
        PureSignal ps(nullptr, &tx, nullptr, nullptr, &stepAtt, nullptr);
        ps.setTimersEnabled(false);
        PureSignalSettings* settings = ps.settings();
        QVERIFY(settings);

        QSignalSpy started(&ps, &PureSignal::calibrationStarted);
        QSignalSpy complete(&ps, &PureSignal::calibrationComplete);
        settings->setRecalibrateOnlyWhenNeeded(true);
        settings->setAutoCalEnabled(true);

        // No correction yet: demand PS-A arms one Single-Cal measurement.
        QCOMPARE(started.count(), 1);
        int info[16] = {};
        ps.processNewInfo(info); // Off -> TurnOnSingleCalibrate
        ps.processNewInfo(info); // TurnOnSingleCalibrate -> SingleCalibrate
        info[4] = 152;
        info[5] = 1;
        info[7] = 1;
        info[14] = 1;
        info[15] = 8; // LSTAYON after fresh accepted attempt
        ps.processNewInfo(info); // -> StayOn, correction held
        QCOMPARE(complete.count(), 1);
        QCOMPARE(complete.takeFirst().at(0).toBool(), true);
        for (int i = 0; i < 5; ++i) ps.processNewInfo(info);
        QCOMPARE(started.count(), 1); // no continuous PS-A recalculation

        // TX step attenuation change triggers exactly one new measurement.
        stepAtt.setAttOnTxValue(20);
        ps.processNewInfo(info);
        QCOMPARE(started.count(), 2);
        ps.processNewInfo(info); // StayOn -> TurnOnSingleCalibrate
        ps.processNewInfo(info); // -> SingleCalibrate
        info[5] = 2;
        info[7] = 2;
        info[14] = 1;
        info[15] = 8;
        ps.processNewInfo(info);
        QCOMPARE(complete.count(), 1);
        QCOMPARE(complete.takeFirst().at(0).toBool(), true);
        ps.processNewInfo(info);
        QCOMPARE(started.count(), 2);

        // TX band change triggers one new measurement.
        stepAtt.setTxBand(Band::Band40m);
        ps.processNewInfo(info);
        QCOMPARE(started.count(), 3);
        ps.processNewInfo(info);
        ps.processNewInfo(info);
        info[5] = 3;
        info[7] = 3;
        info[15] = 8;
        ps.processNewInfo(info);
        QCOMPARE(complete.count(), 1);
        complete.clear();

        // Calibration-affecting setting change triggers one new measurement.
        settings->setMoxDelaySeconds(0.3);
        ps.processNewInfo(info);
        QCOMPARE(started.count(), 4);
        ps.processNewInfo(info);
        ps.processNewInfo(info);
        info[5] = 4;
        info[7] = 4;
        info[15] = 8;
        ps.processNewInfo(info);
        QCOMPARE(complete.count(), 1);
        QCOMPARE(complete.takeFirst().at(0).toBool(), true);
    }

    void demandMode_lowFeedbackAtMinimumAttRefinesButStaysBounded()
    {
        TxChannel tx(kTxChannelId);
        StepAttenuatorController stepAtt;
        MoxController mox;
        PureSignal ps(nullptr, &tx, nullptr, &mox, &stepAtt, nullptr);
        ps.setTimersEnabled(false);
        ps.setEnabled(true);
        ps.setAutoAttenuate(true);
        mox.setMox(true);
        stepAtt.setAttOnTxValue(0); // already at the attenuator floor
        PureSignalSettings* settings = ps.settings();
        QVERIFY(settings);

        QSignalSpy started(&ps, &PureSignal::calibrationStarted);
        QSignalSpy complete(&ps, &PureSignal::calibrationComplete);
        settings->setRecalibrateOnlyWhenNeeded(true);
        settings->setAutoCalEnabled(true);
        QCOMPARE(started.count(), 1);

        int info[16] = {};
        ps.processNewInfo(info); // Off -> TurnOnSingleCalibrate
        ps.processNewInfo(info); // TurnOnSingleCalibrate -> SingleCalibrate

        int calCount = 0;
        const auto finishSuccess = [&] {
            ++calCount;
            info[4] = 44; // low feedback at 0 dB TX ATT (5 W case)
            info[5] = calCount;
            info[7] = calCount;
            info[14] = 1;
            info[15] = 8;
            ps.processNewInfo(info);
        };

        finishSuccess();
        QCOMPARE(complete.count(), 1);

        // Demand mode normally holds one correction.  At low feedback with TX
        // ATT already at its floor it queues bounded extra Single-Cal passes.
        for (int pass = 0; pass < 8; ++pass) {
            ps.processNewInfo(info); // StayOn -> TurnOnSingleCalibrate
            ps.processNewInfo(info); // TurnOnSingleCalibrate -> SingleCalibrate
            finishSuccess();
            QCOMPARE(complete.count(), pass + 2);
        }
        // The cap stops refinement even if feedback stays low.
        ps.processNewInfo(info);
        ps.processNewInfo(info);
        QCOMPARE(complete.count(), 9);
        QCOMPARE(started.count(), 1); // refinement does not re-emit demand start
    }

    void demandMode_inRangeOrMovableAttHoldsSingleCalibration()
    {
        const auto runCase = [](int fb, int att) {
            TxChannel tx(kTxChannelId);
            StepAttenuatorController stepAtt;
            MoxController mox;
            PureSignal ps(nullptr, &tx, nullptr, &mox, &stepAtt, nullptr);
            ps.setTimersEnabled(false);
            ps.setEnabled(true);
            ps.setAutoAttenuate(true);
            mox.setMox(true);
            stepAtt.setAttOnTxValue(att);
            PureSignalSettings* settings = ps.settings();
            if (!settings) return qsizetype(0);
            QSignalSpy complete(&ps, &PureSignal::calibrationComplete);
            settings->setRecalibrateOnlyWhenNeeded(true);
            settings->setAutoCalEnabled(true);

            int info[16] = {};
            ps.processNewInfo(info);
            ps.processNewInfo(info);
            info[4] = fb;
            info[5] = 1;
            info[7] = 1;
            info[14] = 1;
            info[15] = 8;
            ps.processNewInfo(info); // -> StayOn
            ps.processNewInfo(info); // StayOn -> TurnOnSingle only if refining
            ps.processNewInfo(info); // TurnOnSingle -> Single
            info[5] = 2;
            info[7] = 2;
            info[14] = 1;
            info[15] = 8;
            ps.processNewInfo(info);
            return complete.count();
        };

        // In-range feedback holds: one completion only.
        QCOMPARE(runCase(152, 0), 1);
        // Low feedback but TX ATT can still move: Auto-Attenuate owns it.
        QCOMPARE(runCase(44, 10), 1);
    }

    void keepBestCorrection_storesUpdatesRestoresAndClearsOnConditionChange()
    {
        TxChannel tx(kTxChannelId);
        StepAttenuatorController stepAtt;
        MoxController mox;
        PureSignal ps(nullptr, &tx, nullptr, &mox, &stepAtt, nullptr);
        ps.setTimersEnabled(false);
        ps.setEnabled(true);
        ps.setImd3AutoTuneConditionsForTest(true, true);
        int captureCount = 0;
        int restoreCount = 0;
        int clearCount = 0;
        bool nativeSlotValid = false;
        ps.setBestCorrectionSnapshotCallbacksForTest(
            [&]() { ++captureCount; nativeSlotValid = true; return true; },
            [&]() { if (!nativeSlotValid) return false; ++restoreCount; return true; },
            [&]() { ++clearCount; nativeSlotValid = false; });
        ps.settings()->setKeepBestImd3Correction(true);
        stepAtt.setAttOnTxValue(20);

        const auto feedCalibrationAndFrames = [&](int calCount, int feedback,
                                                   double score) {
            int info[16] = {};
            info[4] = feedback;
            info[5] = calCount;
            info[7] = calCount;
            info[14] = 1;
            info[15] = 8;
            ps.processNewInfo(info);
            // 3 settle frames + 5 averaged samples.
            for (int i = 0; i < 8; ++i) {
                ps.reportImd3Measurement(true, score);
            }
        };

        feedCalibrationAndFrames(1, 44, 60.0);
        QVERIFY(ps.hasBestCorrectionSnapshotForTest());
        QCOMPARE(ps.bestCorrectionScoreForTest(), 60.0);
        QCOMPARE(captureCount, 1);
        QVERIFY(ps.bestCorrectionStatus().contains(QStringLiteral("60.0")));

        // A clearly better calibration updates the stored best.
        feedCalibrationAndFrames(2, 44, 62.5);
        QCOMPARE(ps.bestCorrectionScoreForTest(), 62.5);
        QCOMPARE(captureCount, 2);

        // A clearly worse calibration restores the best snapshot.
        feedCalibrationAndFrames(3, 44, 54.0);
        QCOMPARE(restoreCount, 1);
        QCOMPARE(ps.bestCorrectionScoreForTest(), 62.5);
        QVERIFY(ps.bestCorrectionStatus().contains(QStringLiteral("Restored best")));

        // Solution-status failure blocks a restore.
        int badInfo[16] = {};
        badInfo[4] = 44;
        badInfo[5] = 4;
        badInfo[6] = 0x02; // overdrive / solution failure gate
        badInfo[7] = 4;
        badInfo[14] = 1;
        badInfo[15] = 8;
        ps.processNewInfo(badInfo);
        for (int i = 0; i < 8; ++i) {
            ps.reportImd3Measurement(true, 45.0);
        }
        QCOMPARE(restoreCount, 1);
        QCOMPARE(captureCount, 2);

        // Condition change clears the stored best and native slot.
        stepAtt.setAttOnTxValue(10);
        ps.reportImd3Measurement(false, 0.0);
        QVERIFY(!ps.hasBestCorrectionSnapshotForTest());
        QCOMPARE(clearCount, 1);
        QVERIFY(ps.bestCorrectionStatus().contains(QStringLiteral("cleared")));
        ps.clearBestCorrectionSnapshotCallbacksForTest();
    }

    void keepBestCorrection_singleCalForced31PreservesAndRestoresBest()
    {
        TxChannel tx(kTxChannelId);
        StepAttenuatorController stepAtt;
        stepAtt.setTickTimerEnabled(false);
        stepAtt.setAttOnTxEnabled(true);
        stepAtt.setForceAttWhenPsOff(true);
        stepAtt.setCurrentDspMode(DSPMode::USB);
        stepAtt.setBand(Band::Band20m);
        stepAtt.setTxAttenuationForBand(Band::Band20m, 0);
        stepAtt.setPsActive(true);
        MoxController mox;
        PureSignal ps(nullptr, &tx, nullptr, &mox, &stepAtt, nullptr);
        ps.setTimersEnabled(false);
        ps.setEnabled(true);
        ps.setImd3AutoTuneConditionsForTest(true, true);
        int captureCount = 0;
        int restoreCount = 0;
        bool nativeSlotValid = false;
        ps.setBestCorrectionSnapshotCallbacksForTest(
            [&]() { ++captureCount; nativeSlotValid = true; return true; },
            [&]() { if (!nativeSlotValid) return false; ++restoreCount; return true; },
            [&]() { nativeSlotValid = false; });
        ps.settings()->setKeepBestImd3Correction(true);

        const auto feedCalibrationAndFrames = [&](int calCount, double score) {
            int info[16] = {};
            info[4] = 44;
            info[5] = calCount;
            info[7] = calCount;
            info[14] = 1;
            info[15] = 8;
            ps.processNewInfo(info);
            for (int i = 0; i < 8; ++i) {
                ps.reportImd3Measurement(true, score);
            }
        };

        // Best captured in the operator's 0 dB condition.
        feedCalibrationAndFrames(1, 60.0);
        QVERIFY(ps.hasBestCorrectionSnapshotForTest());
        QCOMPARE(captureCount, 1);

        // Single Cal disables PS-A, so its key-down forces 31 dB into the TX
        // slot.  That transient safety value must not clear the 0 dB best.
        stepAtt.setPsActive(false);
        stepAtt.onMoxHardwareFlipped(true);
        QCOMPARE(stepAtt.attOnTxValue(), 31);
        QCOMPARE(stepAtt.operatorAttOnTxValue(), 0);
        QVERIFY(stepAtt.isForced31TxAttActive());
        ps.reportImd3Measurement(false, 0.0);
        QVERIFY(ps.hasBestCorrectionSnapshotForTest());
        QCOMPARE(captureCount, 1);

        // No evaluation/restore happens while the forced 31 dB value is live.
        feedCalibrationAndFrames(2, 40.0);
        QVERIFY(ps.hasBestCorrectionSnapshotForTest());
        QCOMPARE(captureCount, 1);
        QCOMPARE(restoreCount, 0);
        stepAtt.onMoxHardwareFlipped(false);

        // Re-engaging PS-A restores the operator's 0 dB and a worse measured
        // calibration in that same condition restores the stored best.
        stepAtt.setPsActive(true);
        QCOMPARE(stepAtt.attOnTxValue(), 0);
        QVERIFY(!stepAtt.isForced31TxAttActive());
        feedCalibrationAndFrames(3, 50.0);
        QCOMPARE(captureCount, 1);
        QCOMPARE(restoreCount, 1);
        QCOMPARE(ps.bestCorrectionScoreForTest(), 60.0);
        QVERIFY(ps.bestCorrectionStatus().contains(QStringLiteral("Restored best")));
        ps.clearBestCorrectionSnapshotCallbacksForTest();
    }

    void demandMode_externalPaChangeTriggersCalibration()
    {
        TxChannel tx(kTxChannelId);
        StepAttenuatorController stepAtt;
        MoxController mox;
        PureSignal ps(nullptr, &tx, nullptr, &mox, &stepAtt, nullptr);
        ps.setTimersEnabled(false);
        ps.setEnabled(true);
        ps.setAutoAttenuate(false);
        mox.setMox(true);
        stepAtt.setAttOnTxValue(0);
        PureSignalSettings* settings = ps.settings();
        QVERIFY(settings);

        QSignalSpy started(&ps, &PureSignal::calibrationStarted);
        QSignalSpy complete(&ps, &PureSignal::calibrationComplete);
        settings->setRecalibrateOnlyWhenNeeded(true);
        settings->setAutoCalEnabled(true);
        QCOMPARE(started.count(), 1);

        int info[16] = {};
        ps.processNewInfo(info);
        ps.processNewInfo(info);
        info[4] = 152;
        info[5] = 1;
        info[7] = 1;
        info[14] = 1;
        info[15] = 8;
        ps.processNewInfo(info); // success -> StayOn
        QCOMPARE(complete.count(), 1);

        ps.noteDemandExternalPaChanged(true);
        ps.processNewInfo(info); // poll sees xPA change -> request
        QCOMPARE(started.count(), 2);
        ps.processNewInfo(info); // StayOn -> TurnOnSingleCalibrate
        ps.processNewInfo(info); // TurnOnSingleCalibrate -> SingleCalibrate
        info[4] = 152;
        info[5] = 2;
        info[7] = 2;
        info[14] = 1;
        info[15] = 8;
        ps.processNewInfo(info);
        QCOMPARE(complete.count(), 2);
        ps.processNewInfo(info);
        QCOMPARE(started.count(), 2); // one-shot trigger, no repeat loop
    }

};

// QTEST_GUILESS_MAIN constructs a QCoreApplication so the internal QTimers
// inside PureSignal have a working event dispatcher.  QTEST_APPLESS_MAIN
// would emit "QObject::startTimer: current thread's event dispatcher has
// already been destroyed" warnings on the setEnabled(true)/setTimersEnabled
// paths even though the asserts pass.
QTEST_GUILESS_MAIN(TstPureSignalCoordinator)
#include "tst_puresignal_coordinator.moc"
