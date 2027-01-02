// no-port-check: NereusSDR-original wrapper class.  Thetis manages
// PureSignal via a Form (PSForm) directly bound to a static `puresignal`
// helper class on the WDSP P/Invoke side; there is no separate "PureSignal
// coordinator" in Thetis — the form IS the coordinator.  NereusSDR splits
// the host-side coordination (cal lifecycle, MOX integration, polling, save
// /restore, two-tone wiring) into this class so the UI surfaces (PsForm,
// PureSignalApplet, TxApplet [PS-A], PsaIndicatorWidget) can subscribe to
// model signals without each surface re-implementing the cmd-state machine.
//
// Behavior is faithful to PSForm.cs and the puresignal helper class:
//   - timer1code (PSForm.cs:555-728 [v2.10.3.13]) — 7-state cmd-state
//     machine + GetInfo polling + corrections-applied / correcting / cal-
//     count flags + feedback-colour fade.
//   - timer2code (PSForm.cs:729-790 [v2.10.3.13]) — 3-state eAAState
//     auto-attention machine that drives StepAttenuatorController::
//     setAttOnTxValue when the feedback level is out of the 128-181 range.
//   - puresignal helper (PSForm.cs:1060-1162 [v2.10.3.13]) — derived
//     properties (FeedbackLevel = info[4], CorrectionsBeingApplied =
//     info[14] == 1, CalibrationCount = info[5], Correcting = FeedbackLevel
//     > 90, FeedbackColourLevel range thresholds).
//
// =================================================================
// src/core/PureSignal.h  (NereusSDR)
// =================================================================
//
// PureSignal coordinator: cal lifecycle + MOX integration + auto-attention
// + status polling + save/restore + two-tone integration.  Ports the host-
// side logic from Thetis PSForm.cs timer1code [v2.10.3.13] and the
// puresignal helper class.  Calcc/iqc DSP runs autonomously inside WDSP
// (calcc.c:617 pscc() [v2.10.3.13]); this class is configuration +
// monitoring only.
//
// Source:
//   - PSForm.cs:90-122           (eCMDState + eAAState enums)
//   - PSForm.cs:271-289           (AutoCalEnabled property)
//   - PSForm.cs:425-545           (btnPSCalibrate / btnPSReset / btnPSSave
//                                  / btnPSRestore / btnPSTwoToneGen
//                                  handlers; SetDefaultPeaks)
//   - PSForm.cs:555-728           (timer1code — main polling loop +
//                                  cmd-state machine)
//   - PSForm.cs:729-790           (timer2code — eAAState transitions)
//   - PSForm.cs:920-955           (ForcePS body)
//   - PSForm.cs:1060-1162         (puresignal helper class properties)
//   - calcc.c:888 / 900           (PSSaveCorr / PSRestoreCorr exports)
//   - console.cs:43703            (ForcePureSignalAutoCalDisable)
//
// =================================================================
// Modification history (NereusSDR):
//   2026-10-25 — connectAttOnTxPsActive: the PS-A -> StepAttenuatorController
//                 setPsActive wire, shared by RadioModel and the tests.
//                 J.J. Boyd (KG4VCF), AI-assisted via Anthropic Claude Code.
//   2026-10-04 — Acknowledge PS3 calibration reset before AutoAtt changes,
//                 with causal TX status and cancellation drain. J.J. Boyd
//                 (KG4VCF), with OpenAI Codex assistance.
//   2026-05-06 — Created by J.J. Boyd (KG4VCF) for Phase 3M-4 Task 7
//                 PureSignal coordinator, with AI-assisted source-first
//                 protocol via Anthropic Claude Code.
//   2026-09-25 : R-R3-39 (station Task 32) by J.J. Boyd (KG4VCF): with a
//                 transmit lane the TX delay is applied there and reported
//                 back (psTxDelayApplied), the correction stop is chosen
//                 there from the RF gate, and the poll reads the status the
//                 lane caches. AI-assisted implementation via Anthropic
//                 Claude Code.
//   2026-11-05 - Corrections for review findings. J.J. Boyd (KG4VCF),
//                 AI-assisted via Anthropic Claude Code.
// =================================================================

#pragma once

#include "core/NereusCoreExport.h"
#include <QColor>
#include <QElapsedTimer>
#include <QObject>
#include <QPointer>
#include <QString>
#include <QStringList>
#include <QTimer>

#include <atomic>
#include <cstdint>
#include <cstring>
#include <optional>
#include <functional>

#include "BoardCapabilities.h"
#include "dsp/Ps3Snapshot.h"
#include "models/PureSignalSettings.h"

namespace NereusSDR {

class WdspEngine;
class TxChannel;
class PsFeedbackChannel;
class MoxController;
class StepAttenuatorController;
class TwoToneController;
class PureSignalSettings;

// PureSignal coordinator.  Owned by RadioModel via std::unique_ptr.
//
// Construction-time deps that DON'T change after connect:
//   - WdspEngine, MoxController, StepAttenuatorController, TwoToneController
//
// Late-bound deps (set after the WDSP-init lambda fires in connectToRadio):
//   - TxChannel  (created by WdspEngine when channel 1 opens)
//   - PsFeedbackChannel (created by WdspEngine when channel 5 opens)
//
// Thread safety: all public methods must be called from the main thread.
// The internal timers fire on the main thread.  Status getters are atomic
// for cheap cross-thread reads (e.g. SpectrumWidget LED indicator).
class NEREUS_CORE_EXPORT PureSignal : public QObject {
    Q_OBJECT

    Q_PROPERTY(bool enabled READ isEnabled WRITE setEnabled NOTIFY enabledChanged)
    Q_PROPERTY(bool autoCalEnabled READ isAutoCalEnabled WRITE setAutoCalEnabled NOTIFY autoCalEnabledChanged)
    // Codex Fix D: split predicates per Thetis PSForm.cs:1100-1108 [v2.10.3.13]:
    //   CorrectionsBeingApplied { _info[14] == 1; }   → gates Save / CO badge
    //   Correcting              { FeedbackLevel > 90; } → Lime vs Yellow CO state
    // The legacy code emitted correctingChanged for both predicates, so Save
    // could enable from feedback level alone (without corrections) and the CO
    // badge could never reach the Yellow "applied-but-not-correcting" state.
    Q_PROPERTY(bool correctionsApplied READ correctionsBeingApplied NOTIFY correctionsBeingAppliedChanged)
    Q_PROPERTY(bool correcting READ isCorrecting NOTIFY correctingChanged)
    Q_PROPERTY(int feedbackLevel READ feedbackLevel NOTIFY feedbackLevelChanged)
    Q_PROPERTY(int calibrationCount READ calibrationCount NOTIFY calibrationCountChanged)
    Q_PROPERTY(bool invertRedBlue READ invertRedBlue WRITE setInvertRedBlue NOTIFY invertRedBlueChanged)
    Q_PROPERTY(bool hideFeedback READ hideFeedback WRITE setHideFeedback NOTIFY hideFeedbackChanged)

public:
    using OperationalPredicate = std::function<bool()>;
    // From Thetis PSForm.cs:97-122 [v2.10.3.13] — eAAState enum.
    enum class AutoAttenuateState {
        Monitor          = 0,
        SetNewValues     = 1,
        RestoreOperation = 2
    };

    explicit PureSignal(WdspEngine* engine,
                        TxChannel* tx,
                        PsFeedbackChannel* fb,
                        MoxController* mox,
                        StepAttenuatorController* stepAtt,
                        TwoToneController* twoTone,
                        QObject* parent = nullptr);
    ~PureSignal() override;

    // ── Late-bound dependency setters ──────────────────────────────────────
    //
    // Both TxChannel and PsFeedbackChannel come up in the WDSP-init lambda,
    // AFTER PureSignal is constructed.  RadioModel calls these setters as
    // soon as the relevant pointers go live.  Pass nullptr to clear on
    // teardown (so a late timer tick after disconnect is a no-op).
    void setTxChannel(TxChannel* tx);
    void setPsFeedbackChannel(PsFeedbackChannel* fb);
    void setSettings(PureSignalSettings* settings);
    PureSignalSettings* settings() const noexcept;

    void setOperationalPermissionPredicate(OperationalPredicate predicate);
    void setOperationalReadinessPredicate(OperationalPredicate predicate);
    // WD5Y overlay: true only for a local station (not a remote window).
    // Unset (unit-test construction) allows the bench auto-tuner to run.
    void setImd3AutoTuneLocalGate(OperationalPredicate predicate);
    bool canActuate() const;
    void beginSettingsHydration();
    void endSettingsHydration();
    void initializeAutoCalPreference(bool enabled);
    bool resumeAutomaticCalibrationPreference();
    bool applyAcceptedSettingsToEngine();
    bool applyCurrentCorrection();
    void retireSessionOperations();
#ifdef NEREUS_BUILD_TESTS
    void setCorrectionStateForTest(const Ps3CorrectionState& state)
    {
        m_correctionStateForTest = state;
    }
#endif

    // ── Cal lifecycle ──────────────────────────────────────────────────────

    // PSForm.cs btnPSCalibrate_Click [v2.10.3.13] — kicks off a single
    // calibration.  Sets _singlecalON which the cmd-state machine picks up
    // on the next tick to transition through eCMDState::TurnOnSingleCalibrate
    // -> SingleCalibrate -> StayON.
    void singleCalibrate();

    // Master enable.  PSForm.cs:202-269 PSEnabled property [v2.10.3.13]
    // backs SetPureSignal(0/1) on the connection layer plus calcc setup.
    // For the coordinator we drive the cmd-state machine into a known
    // state.  setEnabled(false) ≡ PSForm.cs btnPSReset_Click (full OFF).
    void setEnabled(bool enabled);
    bool isEnabled() const noexcept { return m_enabled; }

    // Auto-cal toggle (Thetis PSForm.cs:272-289 AutoCalEnabled property
    // [v2.10.3.13]).  setAutoCalEnabled(true) sets _autoON=true and
    // PSState=true; setAutoCalEnabled(false) sets _OFF=true and
    // PSState=false.  The next cmd-state tick acts on those flags.
    void setAutoCalEnabled(bool on);
    bool isAutoCalEnabled() const noexcept;

    // WD5Y overlay: xPA/external-PA transitions change the RF path.  Arm a
    // demand-mode recalibration snapshot so the next poll requests a fresh
    // Single-Cal; no-op when PS-A demand mode is not active.  Also bounds the
    // keep-best-correction condition key.
    void noteDemandExternalPaChanged(bool on = true);
    bool externalPaEnabled() const noexcept { return m_externalPaEnabled; }

    // Effective radio/DDC run state. This follows the cmd-state machine's
    // PSEnabled transitions (Auto Cal, Single Cal, restore, and teardown),
    // unlike isAutoCalEnabled(), which is only the user's auto-cal preference.
    bool isPsEnabled() const noexcept { return m_psEnabled; }
    // calcc's clock: the board's, else Thetis's. On Protocol 2 the feedback
    // samples arrive at this rate too. On Protocol 1 they do not: they share
    // the wire rate of every DDC.
    int calccSampleRateHz() const noexcept
    { return m_caps.psSampleRate > 0 ? m_caps.psSampleRate : 192000; }

    // Wire the PS-A state into a StepAttenuatorController's key-down
    // "force 31 dB when PS is off" gate (setPsActive), then push the current
    // state.  Thetis tests the PS-A button there, chkFWCATUBypass.Checked
    // (console.cs:29612-29616 [v2.10.3.15]), so this follows
    // autoCalEnabledChanged, not psEnabledChanged.  RadioModel and the
    // tests both call this, so the tests exercise the production wiring.
    // Qt::UniqueConnection with a pointer-to-member slot: safe to call again
    // on reconnect.  Either pointer null: no-op.
    static void connectAttOnTxPsActive(PureSignal* ps,
                                       StepAttenuatorController* stepAtt);

    // ForcePS body — PSForm.cs:924-954 [v2.10.3.13].  Re-issues
    // SetPSControl based on _autoON (single 1,0,0,0 vs auto 0,0,1,0)
    // plus the retained state-transfer setter calls.  The coordinator
    // implements the SetPSControl half — the persisted-state pushes are
    // handled by the UI surfaces (PsForm) wiring AppSettings → setter
    // chain at task 11+.
    void forcePS();

    // PSForm.cs btnPSReset_Click [v2.10.3.13] — full OFF: _OFF=true,
    // PSState=false.  The state machine drains to eCMDState::OFF on the
    // next tick.
    void reset();

    // console.cs:43703 ForcePureSignalAutoCalDisable [v2.10.3.13] —
    // toggles the [PS-A] checkbox off, which fans out via
    // chkFWCATUBypass_CheckedChanged to AutoCalEnabled=false.  Provided
    // here as a convenience that calls setAutoCalEnabled(false).
    void forceAutoCalDisable();

    // PSForm.cs SetDefaultPeaks [v2.10.3.13] — pushes the per-board
    // psDefaultPeak constant into the UI text box AND through to
    // SetPSHWPeak.  We call setPSHWPeak directly with the value previously
    // set via applyBoardCapabilities.
    void setDefaultPeaks();

    // ── Save / restore (file-based, user-chosen path) ──────────────────────
    //
    // Returns false when m_tx is null (e.g. before the WDSP-init lambda
    // wires it).  filename should be a full filesystem path.  Calcc spawns
    // a detached thread for the actual disk I/O — true is returned as soon
    // as the thread is dispatched.
    bool saveCorrections(const QString& filename);
    bool restoreCorrections(const QString& filename);
    std::optional<Ps3FileOperationToken> beginSaveCorrections(
        const QString& filename);
    std::optional<Ps3FileOperationToken> beginRestoreCorrections(
        const QString& filename);

    // ── Two-tone integration ───────────────────────────────────────────────
    //
    // PsForm.cs btnPSTwoToneGen_Click [v2.10.3.13] toggles
    // SetupForm.TTgenrun.  In NereusSDR the TwoToneController owns the
    // activation / deactivation orchestrator (PSForm.cs route is just a
    // pass-through to console.SetupForm.TTgenrun).  PureSignal::setTwoToneOn
    // forwards to TwoToneController::setActive when wired; otherwise
    // it's a no-op (test-friendly).
    void setTwoToneOn(bool on);

    // ── Status reads ───────────────────────────────────────────────────────
    //
    // All four atomic so the SpectrumWidget LED indicator (cross-thread)
    // and any other UI subscriber can read without locks.

    // From Thetis PSForm.cs:1120-1122 [v2.10.3.13]:
    //   public static int FeedbackLevel { get { return _info[4]; } }
    int feedbackLevel() const noexcept { return m_feedbackLevel.load(); }

    // From Thetis PSForm.cs:1100-1102 [v2.10.3.13]:
    //   public static bool CorrectionsBeingApplied
    //     { get { return _info[14] == 1; } }
    bool correctionsBeingApplied() const noexcept { return m_correctionsApplied.load(); }

    // From Thetis PSForm.cs:1106-1108 [v2.10.3.13]:
    //   public static bool Correcting { get { return FeedbackLevel > 90; } }
    bool isCorrecting() const noexcept { return m_correcting.load(); }

    // From Thetis PSForm.cs:1116-1119 [v2.10.3.13]:
    //   public static bool IsFeedbackLevelOKRange
    //     { get { return FeedbackLevel > 128 && FeedbackLevel <= 181; } }
    // Tighter window than IsFeedbackLevelOK (`<= 256`).  Used by Codex Fix
    // E's single-cal retry branch (PSForm.cs:692 [v2.10.3.13]) to decide
    // whether the converged FB landed in the calcc happy-path band; if not,
    // retry up to 5 times before giving up.  The WD5Y feedback-target offset
    // scales this window along with the Auto-Attenuate target (offset 0 is
    // exactly the stock 128..181 window).
    bool isFeedbackLevelOKRange() const noexcept;

    // From Thetis PSForm.cs:1103-1105 [v2.10.3.13]:
    //   public static int CalibrationCount { get { return _info[5]; } }
    int calibrationCount() const noexcept { return m_calCount.load(); }
    int calibrationAttempts() const noexcept { return m_calAttempts.load(); }
    Ps3StatusSnapshot ps3StatusSnapshot() const;

    // ANAN-G2E bench-fix 2026-05-23 (JJ Boyd): expose raw info[i] so the
    // PsForm dialog can update all 9 calibration labels per Thetis
    // PSForm.cs:561-573 timer1code [v2.10.3.13]:
    //   lblPSInfo0.Text = puresignal.Info[0].ToString();   // bldr.rx
    //   lblPSInfo1.Text = puresignal.Info[1].ToString();   // bldr.cm
    //   lblPSInfo2.Text = puresignal.Info[2].ToString();   // bldr.cc
    //   lblPSInfo3.Text = puresignal.Info[3].ToString();   // bldr.cs
    //   lblPSfb2.Text   = puresignal.FeedbackLevel.ToString();   // info[4]
    //   lblPSInfo5.Text = puresignal.CalibrationCount.ToString();// info[5]
    //   lblPSInfo6.Text = puresignal.Info[6].ToString();   // sln.chk
    //   lblPSInfo13.Text = puresignal.Info[13].ToString(); // dg.cnt
    //   lblPSInfo15.Text = puresignal.Info[15].ToString(); // state
    // Pre-fix PsForm only wired lblPSInfo5 (CalibrationCount); the other
    // 8 fields stayed visually stuck at 0 because nothing pushed info[]
    // values to them.  Bench-confirmed by JJ 2026-05-23 16:34 — the
    // PsForm calibration grid showed state/sln.chk/dg.cnt all 0 while
    // the engine log clearly showed corrApplied=1 windows running.
    // Returns 0 for out-of-range indices.
    int infoAt(int idx) const noexcept {
        return (idx >= 0 && idx < 16) ? m_info[idx] : 0;
    }

    // ANAN-G2E bench-fix 2026-05-23 (JJ Boyd): Thetis PSForm.cs:614
    // timer1code [v2.10.3.13]:
    //   lblPSHWPeak.Text = puresignal.HWPeak.ToString("F4");
    // where HWPeak getter wraps GetPSHWPeak.  Pre-fix our PsForm
    // m_lblGetPSpeak was created but never updated.
    double getHwPeak() const;

    // WD5Y overlay: Auto-Attenuate feedback target offset.  Extra attenuation
    // in dB relative to stock target 152.293; effective setting is the user's
    // opt-in override when enabled, else the stock 0 dB default on every model
    // (Thetis PSForm.cs timer2code / NeedToRecalibrate use 152.293 and fixed
    // 181/128 thresholds).  When overridden: 152.293 * 10^(-dB/20), and
    // thresholds/zones/ddB derive from it.
    int feedbackTargetOffsetDb() const noexcept;
    double feedbackTargetLevel() const noexcept;
    double feedbackThresholdScale() const noexcept;
    static double feedbackZoneScaleForOffset(int offsetDb) noexcept;

#ifdef NEREUS_BUILD_TESTS
    // Test seam (PR #212 follow-up bench fix, J.J. KG4VCF, 2026-05-07):
    // simulate calcc completing a calibration cycle so unit tests can drive
    // the autoAttentionTick gate (curCalCount != m_aaLastSeenCalCount).
    // Production code populates m_calCount via pollTimerTick from WDSP's
    // info[5] — tests don't have WDSP available so they bump it directly.
    void setCalCountForTest(int n) { m_calCount.store(n); }
    void setPsEnabledForTest(bool on) { setPsEnabledWithFanOut(on); }
    void setAttemptCountForTest(int n) { m_calAttempts.store(n); }
#endif

    // From Thetis PSForm.cs:1123-1138 [v2.10.3.13] — FeedbackColourLevel:
    //   FB > 181 → DodgerBlue (or Red when InvertRedBlue)
    //   FB > 128 → Lime
    //   FB > 90  → Yellow
    //   else     → Red (or DodgerBlue when InvertRedBlue)
    QColor feedbackColour() const;

    // ── UI mirror state (no DSP effect) ────────────────────────────────────
    //
    // Both back the equivalent FB-label left/right click behaviors (Task
    // 10's PsaIndicatorWidget) AND the Setup → General → Options checkboxes
    // (Task 11).  Persisted by RadioModel via the per-MAC AppSettings
    // namespace at task time.

    bool invertRedBlue() const noexcept { return m_invertRedBlue; }
    void setInvertRedBlue(bool on);

    bool hideFeedback() const noexcept { return m_hideFeedback; }
    void setHideFeedback(bool on);

    // ── Calibration option setters (PsForm-driven, Task 8) ────────────────
    //
    // Thin pass-throughs to TxChannel calcc setters.  Each caches the value
    // for read-back (so PsForm can sync controls on open) and forwards to
    // the WDSP entry when m_tx is wired.  These mirror the chk* / ud*
    // controls in PSForm.designer.cs [v2.10.3.13].  Defaults match the
    // Thetis designer values verbatim:
    //   autoAttenuate   default true   (PSForm.designer.cs:227-228)
    //   quickAttenuate  default false  (PSForm.designer.cs:809)
    //   moxDelay        default 0.2    (PSForm.designer.cs:368-372 —
    //                                   decimal{2,0,0,65536} = 2 with scale 1)
    //   calDelay        default 0.0    (PSForm.designer.cs:801-805)
    //   ampDelay        default 150    (PSForm.designer.cs:409-413)
    //   loopback        default false  (PSForm.designer.cs:466-479)
    //   show2Tone       default false  (PSForm.designer.cs:846-857)
    // WD5Y overlay: optional manual/auto IMD3 auto-tuning (bench two-tone).
    // Manual (imd3AutoTuneEnabled false) is the safe default.  Auto is
    // local-only and starts only while a two-tone test is active, MOX is
    // keyed and valid IMD3 frames arrive.  The candidate sweep is bounded,
    // restores baseline tuning on cancel/failure, and applies and
    // recalibrates the winning candidate on completion.
    static constexpr int kImd3AutoTuneSettleFrames = 2;
    static constexpr int kImd3AutoTuneSamples = 3;
    static constexpr int kImd3AutoTuneCandidateCount = 11;
    static constexpr int kImd3AutoTuneCalibrationTimeoutMs = 15000;
    static constexpr int kImd3AutoTuneCollectionTimeoutMs = 12000;
    static constexpr int kImd3AutoTuneCandidateTimeoutMs = 30000;

    // Called once per accepted IMD measurement frame from the receiving
    // spectrum (MainWindow::refreshImdMeasurementForwarding).
    void reportImd3Measurement(bool valid, double worstImd3Dbc);
    // WD5Y overlay: keep the best measured two-tone IMD3 correction in memory
    // for the current band / TX ATT / xPA condition and restore it when a
    // later calibration measures worse.  Session-scoped and opt-in.
    QString bestCorrectionStatus() const { return m_bestCorrectionStatus; }
    bool isImd3AutoTuneRunning() const noexcept;
    bool isImd3AutoTuneArmed() const noexcept { return m_autoTuneArmed; }
    QString imd3AutoTuneStatus() const { return m_autoTuneStatus; }
    int imd3AutoTuneCandidateIndex() const noexcept { return m_autoTuneIndex; }
    int imd3AutoTuneCandidateCount() const noexcept { return kImd3AutoTuneCandidateCount; }
    QString imd3AutoTuneCandidateName() const;
    double imd3AutoTuneBestImd3Dbc() const noexcept { return m_autoTuneBestAvg; }
    QStringList imd3AutoTuneCandidateNames() const { return m_autoTuneCandidateNames; }
    // Tuning settings changed by the last completed Auto-tune (property
    // names such as "dcbEnabled").  Empty after baseline-retained, cancel,
    // failure, or before the first completed sweep.  The UI highlights the
    // matching controls in yellow.
    QStringList imd3AutoTuneAdjustedSettings() const {
        return m_autoTuneAdjustedSettings;
    }
    // Operator manually reset/replaced the tuning: retire the stale
    // Auto-tune highlight and completion note.
    void clearImd3AutoTuneAdjustedSettings();
    // Operator cancel (e.g. unchecking Auto-tune or resetting PureSignal).
    // resumeCalibration re-enters the operator's Auto/Manual calibration
    // mode after restoring baseline tuning; teardown/off callers pass false.
    void cancelImd3AutoTune(const QString& reason = QString(),
                            bool resumeCalibration = true);

#ifdef NEREUS_BUILD_TESTS
    // Bench-test seams: override the two-tone/MOX gates and the clock so
    // the bounded sweep, timeout and restore paths run without hardware.
    void setImd3AutoTuneConditionsForTest(bool twoToneActive, bool mox);
    void setImd3AutoTuneNowForTest(qint64 nowMs);
    void setTwoToneBenchActiveForTest(bool active) {
        onTwoToneActiveChangedForAutoTune(active);
    }
    void clearImd3AutoTuneTestOverrides();
    // Let a deterministic Auto-Attenuate settling test cross the 100 ms wait.
    void finishAutoAttenuationSettleForTest() { m_aaSettleExpiredForTest = true; }
    // Replace the native best-correction snapshot storage for host state tests.
    void setBestCorrectionSnapshotCallbacksForTest(
        std::function<bool()> capture,
        std::function<bool()> restore,
        std::function<void()> clear = {});
    void clearBestCorrectionSnapshotCallbacksForTest();
    bool hasBestCorrectionSnapshotForTest() const noexcept {
        return m_bestCorrectionHaveBest;
    }
    double bestCorrectionScoreForTest() const noexcept {
        return m_bestCorrectionScoreDb;
    }
#endif

    bool autoAttenuate() const noexcept;
    bool quickAttenuate() const noexcept;
    double moxDelay() const noexcept;
    double calDelay() const noexcept;
    int ampDelay() const noexcept;
    bool runCalibrationProcessing() const noexcept;
    double appliedTxDelayNs() const noexcept { return m_appliedTxDelayNs; }
    bool loopback()       const noexcept { return m_loopback; }
    bool show2ToneMeasurements() const noexcept { return m_show2Tone; }
    double hwPeak() const noexcept;

    // From Thetis PSForm.cs:chkPSAutoAttenuate_CheckedChanged [v2.10.3.13] —
    // toggles auto-attention behaviour; UI-only, no direct WDSP setter.
    void setAutoAttenuate(bool on);
    // From Thetis PSForm.cs:chkQuickAttenuate_CheckedChanged [v2.10.3.13]
    // PSForm.cs:958-961 — QuickAttenuate property mirror; drives the
    // auto-attention timer cadence.  UI-only, no direct WDSP setter.
    void setQuickAttenuate(bool on);
    // From Thetis PSForm.cs:493-496 udPSMoxDelay_ValueChanged [v2.10.3.13]
    // → puresignal.SetPSMoxDelay(_txachannel, value).
    void setMoxDelay(double seconds);
    // From Thetis PSForm.cs:498-501 udPSCalWait_ValueChanged [v2.10.3.13]
    // → puresignal.SetPSLoopDelay(_txachannel, value).
    void setCalDelay(double seconds);
    // From Thetis PSForm.cs:503-506 udPSPhnum_ValueChanged [v2.10.3.13]
    // → puresignal.SetPSTXDelay(_txachannel, value * 1.0e-09).  Stored as
    // ns int because the spinbox is integer-valued; conversion to seconds
    // happens at the WDSP boundary.
    void setAmpDelay(int ns);
    void setRunCalibrationProcessing(bool run);
    // From Thetis PSForm.cs:checkLoopback_CheckedChanged [v2.10.3.13] —
    // routes feedback streams to the panadapter.  UI-only here; the
    // panadapter wire-through is Task 13.
    void setLoopback(bool on);
    // From Thetis PSForm.cs:968-971 chkShow2ToneMeasurements_CheckedChanged
    // [v2.10.3.13] → Display.ShowIMDMeasurments = checked.  UI-only here;
    // the IMD-overlay wire-through is Task 12.
    void setShow2ToneMeasurements(bool on);
    // From Thetis PSForm.cs:792-803 PSpeak_TextChanged [v2.10.3.13] →
    // puresignal.SetPSHWPeak(_txachannel, value).  Stored for UI read-back.
    // (//MW0LGE attribution preserved — author tag from upstream
    // //[2.10.3.7]MW0LGE version-stamped comment at PSForm.cs:802.)
    void setHwPeak(double peak);

    // ── Per-board defaults ─────────────────────────────────────────────────
    //
    // Pushes psDefaultPeak + psSampleRate from BoardCapabilities (Task 1)
    // into the feedback channel and the calcc HW peak.  Called from
    // RadioModel::onConnected when the per-board codec applies its DDC
    // config.
    void applyBoardCapabilities(const BoardCapabilities& caps);
    void applyBoardCapabilities(const BoardCapabilities& caps, ProtocolVersion protocol);
    // Model-aware overload used by RadioModel so every model gets the stock
    // 0 dB feedback target default (Thetis); an operator can still opt into a
    // per-radio offset in PureSignalSettings.
    void applyBoardCapabilities(const BoardCapabilities& caps, ProtocolVersion protocol,
                                HPSDRModel model);

    std::optional<Ps3Snapshot> ps3DisplaySnapshot(
        std::uint64_t sessionGeneration,
        std::uint64_t sequence,
        std::int64_t capturedAtUnixMilliseconds);
    void setAmpViewSubscribed(bool subscribed);
    bool ampViewSubscribed() const noexcept { return m_ampViewSubscribed; }
    void setSessionGeneration(std::uint64_t generation);
    std::uint64_t sessionGeneration() const noexcept { return m_sessionGeneration; }

    // ── State accessors for tests ─────────────────────────────────────────
    AutoAttenuateState autoAttenuateState() const noexcept { return m_aaState; }

    // ── Test seam ─────────────────────────────────────────────────────────
    //
    // pollTimerTick() and autoAttentionTick() are public for unit testing
    // (Qt's invokeMethod or direct call from tst_puresignal_coordinator).
    // Production code uses the QTimer signals; tests stop the timers via
    // setTimersEnabled(false) and drive the ticks manually.
    void setTimersEnabled(bool on);

    // Test seam — pollTimerTick() reads info[] from m_tx->getPSInfo().
    // Tests bypass that read by passing a synthetic info[] directly into
    // processNewInfo().  Mirrors the Thetis split where the coordinator
    // could in principle be tested with a stubbed GetInfo (PSForm.cs:1076-
    // 1085 [v2.10.3.13] — GetInfo is the only call that touches WDSP, the
    // rest of timer1code operates on the cached _info / _oldInfo arrays).
    void processNewInfo(const int newInfo[16], std::uint64_t controlSerial = 0);

public slots:
    void onMoxChanged(bool mox);
    void pollTimerTick();        // PSForm.cs:555-728 [v2.10.3.13] timer1code
    void autoAttentionTick();    // PSForm.cs:729-790 [v2.10.3.13] timer2code

signals:
    void enabledChanged(bool);
    void autoCalEnabledChanged(bool);
    // Codex Fix C: psEnabledChanged is the radio/DDC fan-out signal that
    // ports Thetis PSForm.cs:235-269 PSEnabled property setter
    // [v2.10.3.15].  Emitted by the cmd-state machine on every PSEnabled
    // transition (TurnOnAutoCalibrate / TurnOnSingleCalibrate /
    // IntiateRestoredCorrection / StayON / TurnOFF).  Subscribers
    // (ReceiverManager::setPureSignalEnabled, RadioConnection::
    // setPuresignalRun) connect to THIS signal — not
    // autoCalEnabledChanged — so Single Cal / Restore / Stay-on / Turn-off
    // paths fire the radio/DDC routing alongside the setPSRunCal
    // calcc-side update.  autoCalEnabledChanged is the PS-A button state
    // (chkFWCATUBypass): the PS-A button visuals and
    // StepAttenuatorController::setPsActive follow it, because Thetis's
    // ATT-on-TX force-31 dB gates test chkFWCATUBypass.Checked
    // (console.cs:29612-29616, 46819-46826 [v2.10.3.15]), not PSEnabled.
    void psEnabledChanged(bool);
    // Codex Fix D: distinct predicates per Thetis PSForm.cs:1100-1108
    // [v2.10.3.13].  correctingChanged fires only on FeedbackLevel > 90
    // crossings.  correctionsBeingAppliedChanged fires only on _info[14]
    // toggles.  See Q_PROPERTY block above for the split rationale.
    void correctingChanged(bool);
    void correctionsBeingAppliedChanged(bool);
    void feedbackLevelChanged(int);
    void calibrationCountChanged(int);
    void calibrationAttemptsChanged(int);
    void feedbackColourChanged(QColor);
    void invertRedBlueChanged(bool);
    void hideFeedbackChanged(bool);
    void calibrationStarted();
    void calibrationComplete(bool success);
    void feedbackError(const QString& message);

    // ── Phase 3M-4 Task 13: applet-driven LED + correction-gauge signals ──
    //
    // calStateChanged carries the raw EngineState (info[15]) value from
    // GetPSInfo on every poll tick where the value differs from the prior
    // tick.  Subscribers (PureSignalApplet) translate the value into Cal LED
    // (LSETUP=3 / LCOLLECT=4 / LCALC=6) and Run LED (LSTAYON=8) state.
    //
    // Legacy correctionPeakChanged is the configured HW peak, not a measured
    // correction gain. Retained for API compatibility; presentation uses the
    // optional correction summary in ps3StatusSnapshot()/ps3StatusChanged.
    // Actual gain comes from the Core's lane-owned AmpView display adapter.
    //
    // feedbackActiveChanged fires when the predicate (m_correcting && MOX is
    // up) flips.  Subscribers (PureSignalApplet Fbk LED) light up while
    // feedback samples are flowing through PsFeedbackChannel into calcc.
    void calStateChanged(int engineState);
    void correctionPeakChanged(double peak);
    void feedbackActiveChanged(bool active);

    // ── Phase 3M-4 bench-fix Round 2: consolidated PSInfo dispatch ────────
    //
    // psInfoChanged carries the same 5 fields that Thetis's
    // ucInfoBar.PSInfo(int level, bool ok, bool corrApplied, bool calChanged,
    // Color colour) takes (ucInfoBar.cs:808-825 [v2.10.3.13]).  Per Thetis
    // PSForm.cs:614-619 [v2.10.3.13] timer1code:
    //   if (_autocal_enabled)
    //       if (puresignal.HasInfoChanged)
    //           console.InfoBarFeedbackLevel(...);   // → ucInfoBar.PSInfo
    // The signal is emitted only when BOTH gates pass, so subscribers
    // (PsaIndicatorWidget) get the atomic 5-field bundle the way
    // ucInfoBar.PSInfo expects.  Per-field signals above stay live for
    // PsForm and PureSignalApplet which use them differently.
    void psInfoChanged(int level, bool feedbackLevelOk,
                       bool correctionsBeingApplied,
                       bool calibrationAttemptsChanged,
                       const QColor& feedbackColour);

    // ── Calibration option change signals (Task 8) ─────────────────────────
    void autoAttenuateChanged(bool);
    void quickAttenuateChanged(bool);
    // WD5Y overlay: emitted whenever the manual/auto IMD3 auto-tuner
    // changes phase, candidate, measurement or status text.
    void imd3AutoTuneStateChanged();
    void bestCorrectionStatusChanged(const QString& status);
    void moxDelayChanged(double);
    void calDelayChanged(double);
    void ampDelayChanged(int);
    void loopbackChanged(bool);
    void show2ToneMeasurementsChanged(bool);
    void hwPeakChanged(double);
    void appliedTxDelayNsChanged(double);
    void ps3StatusChanged();
    void fileOperationAccepted(int kind, quint64 sessionGeneration,
                               quint64 nativeCompletionGeneration);
    void fileOperationCompleted(int kind, int result,
                                quint64 sessionGeneration,
                                quint64 nativeCompletionGeneration);
    void fileOperationRetired(int kind, quint64 sessionGeneration,
                              quint64 nativeCompletionGeneration);

private:
    // From Thetis PSForm.cs:79-89 [v2.10.3.13] — eCMDState enum.  The
    // cmd-state machine is the brain of timer1code.  Transitions are driven
    // by the input flags _autoON / _singlecalON / _restoreON / _OFF.
    enum class CommandState {
        Off                       = 0,
        TurnOnAutoCalibrate       = 1,
        AutoCalibrate             = 2,
        TurnOnSingleCalibrate     = 3,
        SingleCalibrate           = 4,
        StayOn                    = 5,
        TurnOff                   = 6,
        InitiateRestoredCorrection = 7
    };

    // From Thetis PSForm.cs:1140-1151 [v2.10.3.13] — info[15] enum.
    enum class EngineState {
        LRESET = 0,
        LWAIT,
        LMOXDELAY,
        LSETUP,
        LCOLLECT,
        MOXCHECK,
        LCALC,
        LDELAY,
        LSTAYON,
        LTURNON
    };

    // PSForm.cs:1086-1095 HasInfoChanged [v2.10.3.13] — true if any of
    // info[0..15] differs from the previous snapshot.
    bool hasInfoChanged(const int* current16) const;

    QColor computeFeedbackColour(int level) const;
    void bindSettingsSignals();
    void applyTuningSettingsToEngine();
    // WD5Y overlay: manual/auto IMD3 auto-tune state machine.
    enum class AutoTunePhase {
        Idle,
        AwaitingCalibration,
        Collecting,
        RecalibratingWinner
    };
    void buildImd3AutoTuneCandidates();
    void startImd3AutoTune();
    bool applyImd3AutoTuneCandidate(int index, QString* reason = nullptr);
    bool triggerImd3AutoTuneCalibration(QString* reason = nullptr);
    void onImd3AutoTuneCalibrationObserved();
    void onImd3AutoTuneCandidateComplete(double averageImd3Dbc);
    void completeImd3AutoTuneRecalibration();
    bool disarmImd3AutoTuneAfterSweep();
    void ensureImd3MeasurementsShownForAutoTune();
    void onImd3AutoTunePreferenceChanged(bool enabled);
    void onTwoToneActiveChangedForAutoTune(bool active);
    void pollImd3AutoTune();
    void failImd3AutoTune(const QString& reason);
    void restoreImd3AutoTuneBaseline();
    void resumeCalibrationAfterImd3AutoTune();
    void updateImd3AutoTuneAdjustedSettings();
    void setImd3AutoTuneStatus(const QString& status);
    static QString imd3AutoTuneSettingLabel(const QString& propertyName);
    bool imd3AutoTuneGatesOk(QString* reason = nullptr) const;
    qint64 imd3AutoTuneNowMs() const;
    void startAutomaticCalibration();
    // WD5Y overlay: opt-in PS-A demand mode keeps the applied correction and
    // only runs a Single-Cal measurement when a deterministic trigger changes.
    bool demandModeRequested() const noexcept;
    bool hasAppliedCorrection() const;
    void requestDemandCalibration(const QString& reason);
    void captureDemandTriggerSnapshot();
    void pollDemandCalibrationTriggers();
    void noteDemandSettingsChanged();
    bool shouldRefineDemandLowFeedback() const noexcept;
    // WD5Y overlay: session-scoped best-correction retention.
    bool bestCorrectionEnabled() const noexcept;
    bool bestCorrectionGatesOk() const;
    bool bestCorrectionConditionMatches() const noexcept;
    void refreshBestCorrectionCondition();
    void resetBestCorrectionTracking(bool clearNative, const QString& status = {});
    void beginBestCorrectionEvaluation();
    void trackBestCorrectionMeasurement(bool valid, double worstImd3Dbc);
    void handleBestCorrectionScore(double scoreDb);
    bool captureBestCorrectionSnapshot();
    bool restoreBestCorrectionSnapshot();
    void clearBestCorrectionSnapshot();
    void setBestCorrectionStatus(const QString& status);
    void requestOperationalStop();
    void requestNativeCorrectionStop();
    void cancelAutoAttenuation();
    // R-R3-39: the TX channel's lane reports; the TX delay on the lane (or
    // at once without one); the applied delay as either path reports it.
    void connectTxChannelSignals();
    void applyTxDelaySeconds(double seconds);
    void noteAppliedTxDelayNs(double actual);
    void clearTransientOperationsForOff();
    void pollFileOperation();
    void retirePendingFileOperation();
    void retirePendingRestoreOperation();
    void invalidateCorrectionSummary();
    void updateStatusSnapshot(std::uint64_t sequence,
                              std::int64_t capturedAtUnixMilliseconds);

    // Construction-time non-owning pointers
    WdspEngine* m_engine;
    TxChannel* m_tx;
    PsFeedbackChannel* m_fb;
    MoxController* m_mox;
    StepAttenuatorController* m_stepAtt;
    TwoToneController* m_twoTone;
    PureSignalSettings* m_fallbackSettings{nullptr};
    QPointer<PureSignalSettings> m_settings;
    OperationalPredicate m_permissionPredicate;
    OperationalPredicate m_readinessPredicate;
    bool m_operationalSettingsApplied{false};
    int m_settingsHydrationDepth{0};
    bool m_lastMox{false};

    QTimer m_pollTimer;          // 100 ms — drives pollTimerTick (timer1code)
    QTimer m_autoAttTimer;       // 100 ms — drives autoAttentionTick (timer2code)

    // Cmd-state-machine flags (Thetis PSForm.cs:51-56 + 56 [v2.10.3.13]):
    //   private static bool _autoON = false;
    //   private static bool _singlecalON = false;
    //   private static bool _restoreON = false;
    //   private static bool _OFF = true;
    bool m_autoON{false};
    bool m_singleCalON{false};
    bool m_restoreON{false};
    bool m_OFF{true};
    // WD5Y overlay: PS-A demand-mode state and deterministic trigger snapshot.
    bool m_demandAutoOn{false};
    bool m_demandCalibrationFailed{false};
    bool m_demandRefining{false};
    bool m_demandExternalPaChanged{false};
    bool m_externalPaEnabled{false};
    int m_demandRefinePasses{0};
    int m_demandLastAttOnTx{0};
    int m_demandLastTxBand{0};
    quint64 m_demandSettingsRevision{0};
    quint64 m_demandAppliedSettingsRevision{0};
    CommandState m_cmdState{CommandState::Off};
    AutoAttenuateState m_aaState{AutoAttenuateState::Monitor};

    // Auto-attention scratch values (PSForm.cs:64-66 [v2.10.3.13]):
    //   private int _save_autoON = 0;
    //   private int _save_singlecalON = 0;
    //   private int _deltadB = 0;
    int m_saveAutoOn{0};
    int m_saveSingleCalOn{0};
    int m_deltaDb{0};
    std::uint64_t m_infoControlSerial{0};
    std::uint64_t m_aaResetControlSerial{0};
    bool m_aaCancelPending{false};
    // Thetis PSForm.cs v2.10.4 dev19 (Richard Samphire MW0LGE / Thetis contributors): after Auto-Attenuate changes ATTOnTX,
    // wait 100 ms for the radio command to reach the hardware before
    // restarting calibration.
    QElapsedTimer m_aaSettleTimer;
    // Thetis PSForm.cs v2.10.4 dev19 (Richard Samphire MW0LGE / Thetis contributors): single calibration must observe its own
    // attempt before accepting LSTAYON success or LRESET failure.
    bool m_singleAttempted{false};
    // Rising-edge tracking for info[6] severe-overdrive / top-bucket warnings.
    int m_lastSolutionStatus{0};
    // Thetis v2.10.4 dev19 (Richard Samphire MW0LGE / Thetis contributors):
// wait up to 10 s for a correction file operation.
    QElapsedTimer m_fileOperationTimer;
#ifdef NEREUS_BUILD_TESTS
    bool m_aaSettleExpiredForTest{false};
#endif

    // Phase 3M-4 Task 17 fix: track calCount across autoAttentionTick
    // invocations so we only act ONCE per calcc cycle (mirrors Thetis
    // PSForm.cs:735 [v2.10.3.13] `puresignal.CalibrationAttemptsChanged`
    // guard).  Without this, the 100 ms timer fires multiple times per
    // calcc cycle on transient fbLevel readings, computing fresh
    // deltaDb on stale data → ATT oscillates 0↔31.
    //
    // PR #212 follow-up bench fix (J.J. KG4VCF, 2026-05-07): initialize to
    // 0 (matching calcc.c calCount initial value) instead of -1 so the
    // FIRST auto-att tick is properly gated by the calCount-unchanged
    // check.  Pre-fix: sentinel -1 made the first tick fire spuriously
    // when calcc had never advanced past LIDLE — fbLevel=0 → deltaDb=-10
    // (HL2 -∞ sentinel from PureSignal.cpp:1392) → SATT=-10 dB → HL2
    // firmware applies ~20 dB TX-path attenuation → DDC3 envelope halved
    // to ~0.117 → calcc can't fill bins 8-15 → LCOLLECT stalls forever.
    // Mirrors Thetis PSForm.cs:1097 NeedToRecalibrate gate where
    // _info[5] and _oldInfo[5] both start at 0 (calcc's binfo[5] init
    // value via calloc'd array), so the first 0==0 tick is properly
    // skipped.  HL2 in particular is sensitive because its 0→-10 first-
    // tick response transitions through enough TX attenuation to drop
    // the feedback ADC envelope below the threshold needed for calcc's
    // LCOLLECT bin-fill across all 16 amplitude bins.
    int m_aaLastSeenAttemptCount{0};

    // Codex Fix E: single-cal retry tracking.  Mirrors Thetis PSForm.cs:
    // 553-554 [v2.10.3.13]:
    //   private bool _performing_single_cal = false;
    //   private int _performing_single_cal_retries = 0;
    // Set true in TurnOnSingleCalibrate (PSForm.cs:660), cleared in StayOn
    // (PSForm.cs:691).  Retries cap at 5 (PSForm.cs:692-698) — the typical
    // trigger is AutoAttenuate adjusting ATT mid-cal, which resets calcc
    // and re-issues single-cal.  After 5 attempts of bad-feedback, the
    // counter resets and the user must manually re-trigger another cal.
    bool m_performingSingleCal{false};
    int  m_performingSingleCalRetries{0};

    // Master enable + auto-cal mirrors (drive Q_PROPERTY signals)
    bool m_enabled{false};

    // Codex Fix C: PSEnabled mirror for the cmd-state machine's per-
    // transition fan-out.  Ports the static `_psenabled` field at Thetis
    // PSForm.cs:234 [v2.10.3.13].  Updated only by setPsEnabledWithFanOut.
    bool m_psEnabled{false};

    // Codex Fix C helper — emit psEnabledChanged on a PSEnabled flip.
    // Mirrors the entry-condition check in each cmd-state case
    // (PSForm.cs:634/646/662/678/705/720 [v2.10.3.13]):
    //   if (!PSEnabled) PSEnabled = true;
    //   if (PSEnabled)  PSEnabled = false;
    // Runs the same idempotency guard so repeat-flips with the same value
    // stay silent on the wire.
    void setPsEnabledWithFanOut(bool on);

    // Atomic status mirrors (cross-thread cheap reads)
    std::atomic<int>  m_feedbackLevel{0};
    std::atomic<bool> m_correctionsApplied{false};
    std::atomic<bool> m_correcting{false};
    std::atomic<int>  m_calCount{0};
    std::atomic<int>  m_calAttempts{0};

    // UI mirror state
    bool m_invertRedBlue{false};
    bool m_hideFeedback{false};

    // ── Calibration option cache (Task 8 PsForm-driven) ────────────────────
    // Defaults match Thetis PSForm.designer.cs [v2.10.3.13] verbatim.
    // Defaults verified against Thetis PSForm.designer.cs [v2.10.3.13]:
    //   udPSMoxDelay.Value = decimal(2, 0, 0, 65536) = 2 with scale=1 → 0.2 sec
    //                        (designer.cs:368-372)
    //   udPSPhnum.Value    = decimal(150, 0, 0, 0)            = 150 ns
    //                        (designer.cs:409-413)
    //   udPSCalWait.Value  = decimal(0, 0, 0, 0)              = 0.0 sec
    //                        (designer.cs:801-805)
    // PureSignal::applyBoardCapabilities() pushes these to WDSP at init —
    // matching the bulk push Thetis does via udPS*_ValueChanged(this, e) at
    // PSForm.cs:942-944 [v2.10.3.13].  Without that push, WDSP runs with its
    // own zero defaults (calcc.c:190-205 txdelay=0/rxdelay=0; calcc state
    // machine moxdelay=0) — calcc converges with mis-aligned TX/FB samples,
    // baking a ~120° constant phase rotation into the iqc LUT (cc[0]/cs[0])
    // and producing correction that doesn't reduce IMD3 on the wire.
    bool   m_loopback{false};       // checkLoopback default unchecked
    bool   m_show2Tone{false};      // chkShow2ToneMeasurements default unchecked
    double m_appliedTxDelayNs{0.0};

    // Per-tick info[] snapshots for HasInfoChanged equivalence.  Sized 16
    // per Thetis _info / _oldInfo layout (PSForm.cs:1061-1062 [v2.10.3.13]).
    int m_info[16] = {};
    int m_oldInfo[16] = {};

    // The bench status line in processNewInfo: the sample tick and the
    // values last written, so the line appears only when one of them
    // changes. NereusSDR-original, not part of the Thetis port.
    struct DiagLine {
        int    state{0};
        int    corrApplied{0};
        int    calCount{0};
        int    feedbackLevel{0};
        int    dogCount{0};
        double hwPeak{0.0};
        double maxTx{0.0};
        bool   mox{false};
        bool   autoCal{false};
        bool operator==(const DiagLine&) const = default;
    };
    int m_diagTick{0};
    std::optional<DiagLine> m_lastDiagLine;

    // ── Phase 3M-4 Task 13: applet-driven signal change-detection ─────────
    // Per-tick caches so emit calStateChanged / correctionPeakChanged /
    // feedbackActiveChanged only fire on actual state transitions.  Tied to
    // the new public signals above; not part of the Thetis port.
    int    m_lastEngineState{-1};         // -1 sentinel forces first emit
    double m_lastCorrectionPeak{-1.0};    // -1 sentinel forces first emit
    bool   m_lastFeedbackActive{false};

    std::uint64_t m_sessionGeneration{0};
    std::uint64_t m_statusSequence{0};
    Ps3StatusSnapshot m_statusSnapshot;
    bool m_summaryNeedsCalibrationBaseline{true};
    std::optional<Ps3FileOperationToken> m_pendingFileOperation;
#ifdef NEREUS_BUILD_TESTS
    std::optional<Ps3CorrectionState> m_correctionStateForTest;
#endif
    bool m_ampViewSubscribed{false};
    std::optional<Ps3Snapshot> m_cachedDisplaySnapshot;

    BoardCapabilities m_caps{};

    // WD5Y overlay: manual/auto IMD3 auto-tuner (bench two-tone only).
    OperationalPredicate m_imd3AutoTuneLocalGate;
    AutoTunePhase m_autoTunePhase{AutoTunePhase::Idle};
    bool m_autoTuneArmed{false};
    // WD5Y overlay: one-shot auto-tune unchecks its persisted preference
    // after the sweep finishes/fails/cancels, without overwriting the outcome.
    bool m_autoTuneAutoDisarming{false};
    PureSignalSettingsValues m_autoTuneBaseline;
    QStringList m_autoTuneCandidateNames;
    int m_autoTuneIndex{0};
    int m_autoTuneBestIndex{-1};
    double m_autoTuneBaselineAvg{0.0};
    double m_autoTuneBestAvg{0.0};
    double m_autoTuneSampleSum{0.0};
    int m_autoTuneSampleCount{0};
    int m_autoTuneSettleRemaining{0};
    int m_autoTuneCalibrationBase{0};
    bool m_autoTuneWinnerFreshCalibration{false};
    qint64 m_autoTuneCandidateStartedMs{0};
    qint64 m_autoTuneCollectStartedMs{0};
    QString m_autoTuneStatus;
    QStringList m_autoTuneAdjustedSettings;
    // WD5Y overlay: best-correction retention (two-tone bench, local only).
    bool m_bestCorrectionHaveBest{false};
    bool m_bestCorrectionConditionValid{false};
    bool m_bestCorrectionExternalPa{false};
    int m_bestCorrectionBand{0};
    int m_bestCorrectionAtt{0};
    int m_bestCorrectionObservedCalCount{0};
    int m_bestCorrectionSampleCount{0};
    int m_bestCorrectionSettleRemaining{0};
    bool m_bestCorrectionEvaluationPending{false};
    double m_bestCorrectionScoreDb{0.0};
    double m_bestCorrectionSampleSum{0.0};
    QString m_bestCorrectionStatus;
#ifdef NEREUS_BUILD_TESTS
    std::function<bool()> m_bestCaptureForTest;
    std::function<bool()> m_bestRestoreForTest;
    std::function<void()> m_bestClearForTest;
    std::optional<bool> m_autoTuneTestTwoToneActive;
    std::optional<bool> m_autoTuneTestMox;
    std::optional<qint64> m_autoTuneTestNowMs;
#endif
};

} // namespace NereusSDR
