// no-port-check: NereusSDR-original wrapper class.  See PureSignal.h
// header banner for the rationale.
//
// =================================================================
// src/core/PureSignal.cpp  (NereusSDR)
// =================================================================
//
// Implementation of PureSignal coordinator — see PureSignal.h for the
// design.  All ported logic carries explicit Thetis cites so the GPL
// attribution chain is clear and the inline-tag preservation script can
// verify the upstream linkage.
//
// =================================================================
// Modification history (NereusSDR):
//   2026-12-27 - Ported verified Thetis v2.10.4 dev19 PureSignal host fixes
//                 by Richard Samphire (MW0LGE) and Thetis contributors:
//                 100 ms Auto-Attenuate settle, Monitor feedback/solution/
//                 retry gates, strict single-cal attempt/LSTAYON/LRESET
//                 handling, severe-overdrive/top-bucket warnings and safe
//                 abort, signed delay support, 10 s correction file timeout,
//                 and auto-tune save/restore/overdrive guards. Integrated
//                 into the WD5Y overlay by J.J. Boyd (KG4VCF) and
//                 contributors. WDSP behavior remains Warren Pratt (NR0V)
//                 and WDSP contributors.
//   2026-11-02 - Issue #734: consume the active-protocol hardware peak and
//                 reject invalid normalization before applying settings.
//                 J.J. Boyd (KG4VCF), with OpenAI Codex assistance.
//   2026-10-25 — connectAttOnTxPsActive: the PS-A -> StepAttenuatorController
//                 setPsActive wire (console.cs:29612-29616 [v2.10.3.15]),
//                 shared by RadioModel and the tests. J.J. Boyd (KG4VCF),
//                 AI-assisted via Anthropic Claude Code.
//   2026-10-27 - Add braces to the Auto-cal resume condition. J.J. Boyd
//                 (KG4VCF), AI-assisted via OpenAI Codex.
//   2026-10-04 — Acknowledge PS3 calibration reset before AutoAtt changes,
//                 with causal TX status and cancellation drain. J.J. Boyd
//                 (KG4VCF), with OpenAI Codex assistance.
//   2026-10-04 — Live Core status and passive numeric correction readouts,
//                 by J.J. Boyd (KG4VCF), with OpenAI Codex assistance.

//   2026-05-06 — Created by J.J. Boyd (KG4VCF) for Phase 3M-4 Task 7
//                 PureSignal coordinator, with AI-assisted source-first
//                 protocol via Anthropic Claude Code.
//   2026-09-25 : R-R3-39 (station Task 32) by J.J. Boyd (KG4VCF): with a
//                 transmit lane the TX delay is applied there and reported
//                 back (psTxDelayApplied), the correction stop is chosen
//                 there from the RF gate, and the poll reads the status the
//                 lane caches. AI-assisted implementation via Anthropic
//                 Claude Code.
// =================================================================

#include "PureSignal.h"

#include "LogCategories.h"
#include "MoxController.h"
#include "models/PureSignalSettings.h"
#include "PsFeedbackChannel.h"
#include "StepAttenuatorController.h"
#include "TwoToneController.h"
#include "TxChannel.h"
#include "WdspEngine.h"

#include <QLoggingCategory>
#include <QDateTime>

#include <cmath>
#include <algorithm>
#include <iterator>
#include <utility>

namespace NereusSDR {

// 100 ms cadence — same as Thetis's PSForm thread loop (PSForm.cs:154-186
// [v2.10.3.13] PSLoop runs timer1code every 10 ms when _power and counts
// 10 cycles between timer2code calls; net is one timer1 per 10 ms and one
// timer2 per ~100 ms).  NereusSDR uses 100 ms for both — the Thetis 10 ms
// timer1 cadence was for fine-grained _GetPSpeakval polling on a label;
// for Q_PROPERTY signal updates 100 ms is enough and avoids a hot timer
// on the main thread.  AmpView (Task 9) does its own faster polling for
// the chart update.
static constexpr int kPollIntervalMs = 100;
static constexpr int kAutoAttIntervalMs = 100;

namespace {
bool psTuningIsStock(const PureSignalSettings& settings)
{
    // WDSP 2.2.0 calcc.c defaults; a fresh channel already has these values,
    // so the stock path posts no extra TX-lane work (keeping timing/status
    // behavior identical to the unmodified 2.2.0 setup path).
    return settings.stabilize() && settings.emaAlpha() == 0.30
        && settings.pinEnabled() && settings.pinAlpha() == 0.10
        && settings.tintIndex() == 0
        && settings.outlierEnabled() && settings.outlierSigma() == 2.5
        && settings.eqEnabled() && !settings.dcbEnabled()
        && settings.dcbCap() == 0.25;
}

// WD5Y overlay: bounded bench auto-tune candidates.  Candidate 0 is the
// operator's baseline; every other candidate changes one WDSP 2.2.0 tuning
// variable at a time, so the sweep stays explainable and reversible.
PureSignalSettingsValues imd3AutoTuneCandidateValues(
    const PureSignalSettingsValues& baseline, int index)
{
    PureSignalSettingsValues values = baseline;
    switch (index) {
    case 1: values.tintIndex = 1; break;              // TINT 8 x 512
    case 2: values.tintIndex = 2; break;              // TINT 4 x 1024
    case 3: values.stabilize = false; break;          // STBL off
    case 4: values.pinEnabled = false; break;         // Pin zero-drive off
    case 5: values.outlierEnabled = false; break;     // Outlier rejection off
    case 6: values.outlierSigma = 5.0; break;         // Wider outlier sigma
    case 7: values.eqEnabled = false; break;          // EQ density off
    case 8: values.dcbEnabled = true; break;          // DCB anchor on
    case 9: values.emaAlpha = 0.50; break;            // Faster curve EMA
    case 10: values.pinAlpha = 0.20; break;           // Faster pin EMA
    default: break;                                   // 0 = baseline
    }
    return values;
}

constexpr double kImd3AutoTuneImprovementMarginDb = 0.10;
// Best-correction retention: wait for the applied correction to settle, average
// valid bench frames, require hysteresis before replacing or reverting.
constexpr int    kBestCorrectionSettleFrames = 3;
constexpr int    kBestCorrectionSampleCount  = 5;
constexpr double kBestCorrectionImproveMarginDb = 1.0;
constexpr double kBestCorrectionRegressMarginDb = 2.0;
// Demand mode normally holds one calibration per trigger.  When feedback is
// still low with TX ATT already at its floor (for example 5 W), allow a few
// additional refinement passes instead of parking on the first fit.
constexpr int kDemandLowFeedbackRefineMaxPasses = 8;
} // namespace

PureSignal::PureSignal(WdspEngine* engine,
                       TxChannel* tx,
                       PsFeedbackChannel* fb,
                       MoxController* mox,
                       StepAttenuatorController* stepAtt,
                       TwoToneController* twoTone,
                       QObject* parent)
    : QObject(parent)
    , m_engine(engine)
    , m_tx(tx)
    , m_fb(fb)
    , m_mox(mox)
    , m_stepAtt(stepAtt)
    , m_twoTone(twoTone)
{
    m_fallbackSettings = new PureSignalSettings(this);
    m_settings = m_fallbackSettings;
    bindSettingsSignals();
    // Legacy direct-construction tests use the owned defaults immediately.
    // RadioModel replaces this object before initialization, which resets the
    // operational gate until applyAcceptedSettingsToEngine() succeeds.
    m_operationalSettingsApplied = true;
    // Wire QTimer cadence and connect ticks.  Timers are started by
    // setEnabled(true); we don't start them in the ctor so a freshly-
    // constructed PureSignal sitting idle (e.g. before any user enables
    // PS-A) doesn't burn CPU on the main thread.
    m_pollTimer.setInterval(kPollIntervalMs);
    m_pollTimer.setTimerType(Qt::CoarseTimer);
    connect(&m_pollTimer, &QTimer::timeout, this, &PureSignal::pollTimerTick);

    m_autoAttTimer.setInterval(kAutoAttIntervalMs);
    m_autoAttTimer.setTimerType(Qt::CoarseTimer);
    connect(&m_autoAttTimer, &QTimer::timeout, this,
            &PureSignal::autoAttentionTick);

    // From Thetis PSForm.cs:1064-1071 [v2.10.3.13] — `static puresignal()`
    // zero-fills the 16-int info arrays.  std::array zero-init in the
    // header takes care of that here, but be explicit so a future
    // refactor doesn't drift.
    std::memset(m_info, 0, sizeof(m_info));
    std::memset(m_oldInfo, 0, sizeof(m_oldInfo));

    // MoxController fan-out — drive SetPSMox(true/false) on RX↔TX flip.
    // PSEnabled property (PSForm.cs:202-269 [v2.10.3.13]) does the
    // SetPSControl-fanout half; SetPSMox is the per-MOX-event signal.
    if (m_mox) {
        connect(m_mox, &MoxController::hardwareFlipped, this,
                &PureSignal::onMoxChanged);
    }
    // WD5Y overlay: a new two-tone test re-arms the optional IMD3 auto-tuner;
    // ending the test cancels a sweep in progress and restores baseline tuning.
    if (m_twoTone) {
        connect(m_twoTone, &TwoToneController::twoToneActiveChanged,
                this, &PureSignal::onTwoToneActiveChangedForAutoTune);
    }

    // Phase 3M-4 bench-fix: auto-start the poll + auto-attention timers
    // on construction.  Earlier comment said "don't start them in the ctor
    // so a freshly-constructed PureSignal sitting idle doesn't burn CPU"
    // — but no UI path calls setEnabled(true), so the poll loop never ran
    // and getPSInfo / FB level / corrections-being-applied / cal counters
    // never updated.  Mirrors Thetis PSForm starting timer1 on Show.
    // 100ms timer reading getPSInfo is trivially cheap; calcc returns
    // LRESET (zero-fill) when no TX so emit traffic is also zero.
    m_enabled = true;
    m_pollTimer.start();
    m_autoAttTimer.start();

    if (m_tx) {
        m_tx->invalidatePsCorrectionSummary();
    }
    connectTxChannelSignals();
    buildImd3AutoTuneCandidates();
    m_autoTuneStatus = m_settings && m_settings->imd3AutoTuneEnabled()
        ? QStringLiteral("IMD3 auto-tune: Auto armed; waiting for a local two-tone bench test.")
        : QStringLiteral("IMD3 auto-tune: Manual (safe default).");
}

PureSignal::~PureSignal()
{
    if (m_autoTunePhase != AutoTunePhase::Idle) {
        cancelImd3AutoTune(QStringLiteral("PureSignal stopped; baseline tuning restored."),
                           /*resumeCalibration=*/false);
    }
    m_pollTimer.stop();
    m_autoAttTimer.stop();
    retirePendingFileOperation();
    // Best-effort: leave the WDSP engine in a clean state on destruction.
    // From Thetis PSForm.cs:140-145 [v2.10.3.13] (StopPSThread sets
    // _ps_closing then joins; we rely on QTimer::stop being synchronous
    // on the main thread).
    if (m_tx) {
        m_tx->invalidatePsCorrectionSummary();
        m_tx->setPSMox(false);
        requestNativeCorrectionStop();
    }
}

void PureSignal::setTxChannel(TxChannel* tx)
{
    const bool changed = tx != m_tx;
    if (changed) {
        resetBestCorrectionTracking(true, QString());
        retireSessionOperations();
        m_operationalSettingsApplied = false;
        if (m_tx) {
            disconnect(m_tx, &TxChannel::psTxDelayApplied, this, nullptr);
        }
    }
    m_tx = tx;
    if (changed) {
        invalidateCorrectionSummary();
    }
    connectTxChannelSignals();
}

void PureSignal::connectTxChannelSignals()
{
    if (!m_tx) {
        return;
    }
    // R-R3-39: with a transmit lane the applied TX delay arrives from there.
    // One connection per channel: any earlier one is dropped first.
    disconnect(m_tx, &TxChannel::psTxDelayApplied, this, nullptr);
    connect(m_tx, &TxChannel::psTxDelayApplied, this,
            [this](double actualSeconds) { noteAppliedTxDelayNs(actualSeconds * 1.0e9); });
}

void PureSignal::applyTxDelaySeconds(double seconds)
{
    if (!m_tx) {
        return;
    }
    if (m_tx->controlLane() != nullptr) {
        // R-R3-39: SetPSTXDelay runs on the transmit lane, which reports the
        // delay it applied through psTxDelayApplied.
        m_tx->requestPSTXDelay(seconds);
        return;
    }
    noteAppliedTxDelayNs(m_tx->setPSTXDelay(seconds) * 1.0e9);
}

void PureSignal::noteAppliedTxDelayNs(double actual)
{
    if (actual != m_appliedTxDelayNs) {
        m_appliedTxDelayNs = actual;
        emit appliedTxDelayNsChanged(actual);
    }
}

void PureSignal::setPsFeedbackChannel(PsFeedbackChannel* fb)
{
    m_fb = fb;
}

void PureSignal::setSettings(PureSignalSettings* settings)
{
    PureSignalSettings* replacement = settings ? settings : m_fallbackSettings;
    if (replacement == m_settings) return;
    if (m_autoTunePhase != AutoTunePhase::Idle) {
        cancelImd3AutoTune(QStringLiteral("PureSignal settings changed; baseline tuning restored."),
                           /*resumeCalibration=*/false);
    }
    invalidateCorrectionSummary();
    resetBestCorrectionTracking(true, QString());
    if (m_settings) disconnect(m_settings, nullptr, this, nullptr);
    m_settings = replacement;
    m_demandAutoOn = false;
    m_demandCalibrationFailed = false;
    m_demandRefining = false;
    m_demandExternalPaChanged = false;
    m_demandRefinePasses = 0;
    m_operationalSettingsApplied = false;
    bindSettingsSignals();
}

PureSignalSettings* PureSignal::settings() const noexcept
{
    return m_settings.data();
}

void PureSignal::setOperationalPermissionPredicate(OperationalPredicate predicate)
{
    m_permissionPredicate = std::move(predicate);
}

void PureSignal::setOperationalReadinessPredicate(OperationalPredicate predicate)
{
    m_readinessPredicate = std::move(predicate);
}

bool PureSignal::canActuate() const
{
    return (!m_permissionPredicate || m_permissionPredicate())
        && (!m_readinessPredicate || m_readinessPredicate());
}

bool PureSignal::isAutoCalEnabled() const noexcept
{
    return m_settings && m_settings->autoCalEnabled();
}

void PureSignal::connectAttOnTxPsActive(PureSignal* ps,
                                        StepAttenuatorController* stepAtt)
{
    // The key-down force-31 dB gate follows PS-A.
    // From Thetis console.cs:29612-29616 [v2.10.3.15]:
    //   //MW0LGE [2.9.0.7] added option to always apply 31 att from setup form when not in ps
    //   if ((!chkFWCATUBypass.Checked && _forceATTwhenPSAoff) || ... ) txAtt = 31;
    // chkFWCATUBypass is the PS-A button; its handler drives AutoCalEnabled
    // (console.cs:43782-43787 [v2.10.3.15]).  See RadioModel's call site for
    // why PSEnabled is the wrong signal here.
    if (!ps || !stepAtt) {
        return;
    }
    QObject::connect(ps, &PureSignal::autoCalEnabledChanged,
                     stepAtt, &StepAttenuatorController::setPsActive,
                     Qt::UniqueConnection);
    // autoCalEnabledChanged fires only on a change, and the preference may
    // already be on, so sync the controller from the current PS-A state.
    stepAtt->setPsActive(ps->isAutoCalEnabled());
}

bool PureSignal::autoAttenuate() const noexcept
{
    return m_settings && m_settings->autoAttenuate();
}

bool PureSignal::quickAttenuate() const noexcept
{
    return m_settings && m_settings->quickAttenuate();
}

double PureSignal::moxDelay() const noexcept
{
    // Fix wave RD-I7: with no settings, Thetis udPSMoxDelay's Value 0.2.
    // From Thetis PSForm.Designer.cs:368-372 [v2.10.3.15].
    return m_settings ? m_settings->moxDelaySeconds() : PureSignalSettingsValues{}.moxDelaySeconds;
}

double PureSignal::calDelay() const noexcept
{
    return m_settings ? m_settings->loopDelaySeconds() : 0.0;
}

int PureSignal::ampDelay() const noexcept
{
    return m_settings ? static_cast<int>(std::lround(m_settings->requestedTxDelayNs())) : 150;
}

bool PureSignal::runCalibrationProcessing() const noexcept
{
    return m_settings && m_settings->runCalibrationProcessing();
}

double PureSignal::hwPeak() const noexcept
{
    if (m_settings && m_settings->hardwarePeakOverrideEnabled()) {
        return m_settings->hardwarePeakOverride();
    }
    return m_caps.psDefaultPeak;
}

void PureSignal::bindSettingsSignals()
{
    if (!m_settings) return;
    connect(m_settings, &PureSignalSettings::autoCalEnabledChanged, this,
            [this](bool enabled) {
        emit autoCalEnabledChanged(enabled);
        if (!m_operationalSettingsApplied || m_settingsHydrationDepth > 0) return;
        if (enabled) startAutomaticCalibration();
        else requestOperationalStop();
    });
    connect(m_settings, &PureSignalSettings::runCalibrationProcessingChanged,
            this, [this](bool run) {
        if (!m_operationalSettingsApplied || !m_tx
            || m_settingsHydrationDepth > 0) return;
        if (!run || canActuate()) m_tx->setPSRunCal(run ? 1 : 0);
        // Auto-cal turned on while processing was paused was refused by
        // startAutomaticCalibration(); start it now the pause is lifted.
        // Thetis has no such pause: AutoCalEnabled always reaches
        // PSEnabled=true and PSRunCal=true (PSForm.cs:235-251, 272-289,
        // 644-649 [v2.10.3.15]).
        if (run && !m_autoON) {
            resumeAutomaticCalibrationPreference();
        }
    });
    connect(m_settings, &PureSignalSettings::autoAttenuateChanged,
            this, &PureSignal::autoAttenuateChanged);
    connect(m_settings, &PureSignalSettings::quickAttenuateChanged,
            this, &PureSignal::quickAttenuateChanged);
    connect(m_settings, &PureSignalSettings::moxDelaySecondsChanged,
            this, [this](double value) {
        if (m_operationalSettingsApplied && m_tx
            && m_settingsHydrationDepth == 0) {
            m_tx->setPSMoxDelay(value);
            noteDemandSettingsChanged();
        }
        emit moxDelayChanged(value);
    });
    connect(m_settings, &PureSignalSettings::loopDelaySecondsChanged,
            this, [this](double value) {
        if (m_operationalSettingsApplied && m_tx
            && m_settingsHydrationDepth == 0) m_tx->setPSLoopDelay(value);
        emit calDelayChanged(value);
    });
    connect(m_settings, &PureSignalSettings::requestedTxDelayNsChanged,
            this, [this](double value) {
        if (m_operationalSettingsApplied && m_tx
            && m_settingsHydrationDepth == 0) {
            applyTxDelaySeconds(value * 1.0e-9);
            noteDemandSettingsChanged();
        }
        emit ampDelayChanged(static_cast<int>(std::lround(value)));
    });
    const auto applyPeak = [this] {
        if (m_operationalSettingsApplied && m_tx
            && m_settingsHydrationDepth == 0) {
            m_tx->setPSHWPeak(hwPeak());
            noteDemandSettingsChanged();
        }
        emit hwPeakChanged(hwPeak());
    };
    connect(m_settings, &PureSignalSettings::hardwarePeakOverrideEnabledChanged,
            this, [applyPeak](bool) { applyPeak(); });
    connect(m_settings, &PureSignalSettings::hardwarePeakOverrideChanged,
            this, [applyPeak](double) { applyPeak(); });
    // WD5Y overlay: optional WDSP 2.2.0 PureSignal tuning controls.  Apply
    // the full tuning set on any change only while the engine is live and
    // not hydrating persisted values (applyAcceptedSettingsToEngine pushes
    // the initial set).  Feedback-target offset is host-side Auto-Attenuate
    // logic and needs no WDSP call.
    const auto applyTuning = [this] {
        if (m_operationalSettingsApplied && m_tx
            && m_settingsHydrationDepth == 0) {
            applyTuningSettingsToEngine();
            noteDemandSettingsChanged();
        }
    };
    connect(m_settings, &PureSignalSettings::stabilizeChanged,
            this, [applyTuning](bool) { applyTuning(); });
    connect(m_settings, &PureSignalSettings::emaAlphaChanged,
            this, [applyTuning](double) { applyTuning(); });
    connect(m_settings, &PureSignalSettings::pinEnabledChanged,
            this, [applyTuning](bool) { applyTuning(); });
    connect(m_settings, &PureSignalSettings::pinAlphaChanged,
            this, [applyTuning](double) { applyTuning(); });
    connect(m_settings, &PureSignalSettings::tintIndexChanged,
            this, [applyTuning](int) { applyTuning(); });
    connect(m_settings, &PureSignalSettings::outlierEnabledChanged,
            this, [applyTuning](bool) { applyTuning(); });
    connect(m_settings, &PureSignalSettings::outlierSigmaChanged,
            this, [applyTuning](double) { applyTuning(); });
    connect(m_settings, &PureSignalSettings::eqEnabledChanged,
            this, [applyTuning](bool) { applyTuning(); });
    connect(m_settings, &PureSignalSettings::dcbEnabledChanged,
            this, [applyTuning](bool) { applyTuning(); });
    connect(m_settings, &PureSignalSettings::dcbCapChanged,
            this, [applyTuning](double) { applyTuning(); });
    // WD5Y overlay: manual/auto IMD3 auto-tune preference.  Manual (false)
    // is the default; enabling arms ONE sweep for the next local bench
    // two-tone with MOX and valid IMD3 frames.  A completed, failed or
    // automatically canceled sweep unchecks the preference so a later
    // two-tone test does not repeat the sweep without a fresh operator
    // check.  Manual disabling during a sweep cancels and restores baseline.
    m_autoTuneArmed = m_settings && m_settings->imd3AutoTuneEnabled();
    connect(m_settings, &PureSignalSettings::imd3AutoTuneEnabledChanged,
            this, &PureSignal::onImd3AutoTunePreferenceChanged);
    connect(m_settings, &PureSignalSettings::feedbackTargetOffsetOverrideEnabledChanged,
            this, [this](bool) { noteDemandSettingsChanged(); });
    connect(m_settings, &PureSignalSettings::feedbackTargetOffsetDbChanged,
            this, [this](int) { noteDemandSettingsChanged(); });
    connect(m_settings, &PureSignalSettings::recalibrateOnlyWhenNeededChanged,
            this, [this](bool on) {
        if (!m_operationalSettingsApplied || m_settingsHydrationDepth > 0) return;
        if (isAutoCalEnabled()) {
            startAutomaticCalibration();
        } else if (!on) {
            m_demandAutoOn = false;
            m_demandCalibrationFailed = false;
            m_demandRefining = false;
            m_demandExternalPaChanged = false;
            m_demandRefinePasses = 0;
        }
    });
    connect(m_settings, &PureSignalSettings::keepBestImd3CorrectionChanged,
            this, [this](bool on) {
        if (!m_operationalSettingsApplied || m_settingsHydrationDepth > 0) return;
        if (!on) {
            resetBestCorrectionTracking(
                true, QStringLiteral("Best IMD3 correction tracking off."));
            return;
        }
        resetBestCorrectionTracking(true, QString());
        refreshBestCorrectionCondition();
        if (m_correctionsApplied.load()) {
            beginBestCorrectionEvaluation();
        }
        setBestCorrectionStatus(QStringLiteral(
            "Best IMD3 correction tracking on; waiting for a valid two-tone bench measurement."));
    });
    if (m_autoTunePhase == AutoTunePhase::Idle) {
        setImd3AutoTuneStatus(
            m_settings->imd3AutoTuneEnabled()
                ? QStringLiteral("IMD3 auto-tune: Auto armed for one sweep; starts with a local two-tone test, MOX and a valid IMD3 reading; unchecks when done.")
                : QStringLiteral("IMD3 auto-tune: Manual (safe default)."));
    }
}

void PureSignal::initializeAutoCalPreference(bool enabled)
{
    if (!m_settings) return;
    beginSettingsHydration();
    m_settings->initializeAutoCalPreference(enabled);
    endSettingsHydration();
}

void PureSignal::beginSettingsHydration()
{
    ++m_settingsHydrationDepth;
}

void PureSignal::endSettingsHydration()
{
    if (m_settingsHydrationDepth > 0) {
        --m_settingsHydrationDepth;
    }
}

bool PureSignal::resumeAutomaticCalibrationPreference()
{
    if (!isAutoCalEnabled() || !runCalibrationProcessing()
        || !m_operationalSettingsApplied || !canActuate()) {
        return false;
    }
    startAutomaticCalibration();
    return true;
}

// WD5Y overlay: PS-A demand mode.  The PS-A button remains on and the
// current correction stays applied; instead of WDSP continuous automode,
// the existing Single-Cal command path runs once per deterministic trigger.
// Triggers are: missing applied correction, TX step attenuation change, TX
// band change, or a calibration-affecting setting change.  A failed attempt
// waits for the next trigger change rather than retrying endlessly.
bool PureSignal::demandModeRequested() const noexcept
{
    return m_settings && m_settings->recalibrateOnlyWhenNeeded()
        && isAutoCalEnabled() && runCalibrationProcessing() && canActuate();
}

bool PureSignal::hasAppliedCorrection() const
{
    // WD5Y overlay: the applied-correction flag reported by the calibration
    // engine (info[14]) is authoritative.  The native IQC run bit can stay
    // set across an unkey after the engine has reset, which made demand mode
    // believe a correction was still applied and refuse to re-arm on the
    // next key.  Using info[14] keeps demand mode's missing-correction
    // trigger aligned with the Correction Applied status shown in the UI.
    return m_correctionsApplied.load();
}

void PureSignal::noteDemandSettingsChanged()
{
    ++m_demandSettingsRevision;
}

void PureSignal::noteDemandExternalPaChanged(bool on)
{
    if (m_externalPaEnabled != on) {
        m_externalPaEnabled = on;
        if (bestCorrectionEnabled()) {
            resetBestCorrectionTracking(
                true,
                QStringLiteral("Best correction cleared: external PA (xPA) changed."));
        }
    }
    if (!m_demandAutoOn) return;
    m_demandExternalPaChanged = true;
}

bool PureSignal::shouldRefineDemandLowFeedback() const noexcept
{
    if (!m_demandAutoOn || !m_settings
        || !m_settings->recalibrateOnlyWhenNeeded()
        || !isAutoCalEnabled() || !runCalibrationProcessing()
        || !canActuate() || !m_mox || !m_mox->isMox() || !m_stepAtt) {
        return false;
    }
    const int fb = m_feedbackLevel.load();
    if (fb <= 0 || fb > 128.0 * feedbackThresholdScale()) {
        return false;
    }
    // Auto-Attenuate still has somewhere to go above the board floor.
    return m_stepAtt->attOnTxValue() <= m_stepAtt->minAttenuation();
}

void PureSignal::captureDemandTriggerSnapshot()
{
    m_demandLastAttOnTx = m_stepAtt ? m_stepAtt->attOnTxValue() : 0;
    m_demandLastTxBand = m_stepAtt ? static_cast<int>(m_stepAtt->txBand()) : 0;
    m_demandAppliedSettingsRevision = m_demandSettingsRevision;
}

void PureSignal::requestDemandCalibration(const QString& reason)
{
    if (!m_demandAutoOn || !demandModeRequested() || !m_tx) return;
    if (m_cmdState == CommandState::TurnOnSingleCalibrate
        || m_cmdState == CommandState::SingleCalibrate
        || m_singleCalON) {
        return;
    }
    m_singleCalON = true;
    m_performingSingleCal = true;
    m_performingSingleCalRetries = 0;
    m_singleAttempted = false;
    m_demandRefining = false;
    m_demandRefinePasses = 0;
    m_OFF = false;
    m_autoON = false;
    m_demandCalibrationFailed = false;
    if (m_cmdState == CommandState::AutoCalibrate
        || m_cmdState == CommandState::TurnOnAutoCalibrate) {
        m_tx->setPSControl(/*reset=*/0, /*mancal=*/0,
                           /*automode=*/0, /*turnon=*/0);
        m_cmdState = CommandState::TurnOnSingleCalibrate;
    }
    qCInfo(lcDsp).nospace() << "PureSignal demand: requested calibration: " << reason;
    emit calibrationStarted();
}

void PureSignal::pollDemandCalibrationTriggers()
{
    if (!m_demandAutoOn) return;
    if (!m_settings || !m_settings->recalibrateOnlyWhenNeeded()
        || !isAutoCalEnabled() || !runCalibrationProcessing()) {
        m_demandAutoOn = false;
        m_demandCalibrationFailed = false;
        m_demandRefining = false;
        m_demandExternalPaChanged = false;
        m_demandRefinePasses = 0;
        return;
    }
    if (!canActuate()) return;
    if (m_cmdState == CommandState::TurnOnSingleCalibrate
        || m_cmdState == CommandState::SingleCalibrate
        || m_cmdState == CommandState::TurnOnAutoCalibrate
        || m_cmdState == CommandState::AutoCalibrate
        || m_cmdState == CommandState::InitiateRestoredCorrection
        || m_cmdState == CommandState::TurnOff) {
        return;
    }
    const int currentAtt = m_stepAtt ? m_stepAtt->attOnTxValue() : 0;
    const int currentBand = m_stepAtt ? static_cast<int>(m_stepAtt->txBand()) : 0;
    QString reason;
    if (currentAtt != m_demandLastAttOnTx) {
        reason = QStringLiteral("TX step attenuation changed");
    } else if (currentBand != m_demandLastTxBand) {
        reason = QStringLiteral("TX band changed");
    } else if (m_demandSettingsRevision != m_demandAppliedSettingsRevision) {
        reason = QStringLiteral("calibration settings changed");
    } else if (m_demandExternalPaChanged) {
        reason = QStringLiteral("external PA changed");
    } else if (!m_correctionsApplied.load() && !hasAppliedCorrection()
               && !m_demandCalibrationFailed) {
        reason = QStringLiteral("no applied correction");
    }
    if (reason.isEmpty()) return;
    captureDemandTriggerSnapshot();
    m_demandExternalPaChanged = false;
    requestDemandCalibration(reason);
}

void PureSignal::startAutomaticCalibration()
{
    if (!canActuate() || !runCalibrationProcessing()) {
        return;
    }
    retirePendingRestoreOperation();
    cancelAutoAttenuation();
    // From Thetis PSForm.cs:670-674 [v2.10.3.15]: SingleCalibrate accepts
    // _autoON as a mode change. Retire a not-yet-polled Single request too,
    // so it cannot switch this explicit Auto request back to Single later.
    m_singleCalON = false;
    m_performingSingleCal = false;
    m_performingSingleCalRetries = 0;
    m_demandRefining = false;
    m_demandExternalPaChanged = false;
    m_demandRefinePasses = 0;
    if (demandModeRequested()) {
        m_autoON = false;
        m_OFF = false;
        m_demandAutoOn = true;
        m_demandCalibrationFailed = false;
        m_aaLastSeenAttemptCount = m_calAttempts.load();
        if (m_tx && (m_cmdState == CommandState::TurnOnAutoCalibrate
                     || m_cmdState == CommandState::AutoCalibrate)) {
            m_tx->setPSControl(/*reset=*/0, /*mancal=*/0,
                               /*automode=*/0, /*turnon=*/0);
            m_cmdState = CommandState::StayOn;
        }
        captureDemandTriggerSnapshot();
        pollDemandCalibrationTriggers();
        return;
    }
    m_demandAutoOn = false;
    m_demandCalibrationFailed = false;
    if (m_cmdState == CommandState::TurnOnSingleCalibrate) {
        m_cmdState = CommandState::TurnOnAutoCalibrate;
    }
    m_autoON = true;
    m_OFF = false;
    m_aaLastSeenAttemptCount = m_calAttempts.load();
    if (m_tx && !m_aaCancelPending) {
        m_tx->setPSControl(/*reset=*/0, /*mancal=*/0,
                           /*automode=*/1, /*turnon=*/0);
    }
}

void PureSignal::requestOperationalStop()
{
    cancelAutoAttenuation();
    invalidateCorrectionSummary();
    m_autoON = false;
    m_demandAutoOn = false;
    m_demandCalibrationFailed = false;
    m_demandRefining = false;
    m_demandExternalPaChanged = false;
    m_demandRefinePasses = 0;
    m_OFF = true;
    m_aaCancelPending = false;
    if (m_tx) {
        requestNativeCorrectionStop();
    }
}

void PureSignal::cancelAutoAttenuation()
{
    m_aaSettleTimer.invalidate();
    m_singleAttempted = false;
#ifdef NEREUS_BUILD_TESTS
    m_aaSettleExpiredForTest = false;
#endif
    if (m_aaState == AutoAttenuateState::Monitor || m_aaCancelPending) {
        return;
    }
    m_aaState = AutoAttenuateState::Monitor;
    m_aaLastSeenAttemptCount = m_calAttempts.load();
    m_saveAutoOn = 0;
    m_saveSingleCalOn = 0;
    m_deltaDb = 0;
    m_aaResetControlSerial = 0;
    // Unkey can remove the paired PSCC pump before reset is acknowledged.
    // Discard the pending ATT write, but keep calibration stopped until its
    // outstanding collection drains. Rekey must not reuse its old feedback.
    if (m_tx && canActuate() && !m_OFF) {
        m_aaCancelPending = true;
        m_aaResetControlSerial = m_tx->setPSControl(1, 0, 0, 0);
    }
}

void PureSignal::requestNativeCorrectionStop()
{
    if (!m_tx) {
        return;
    }
    if (m_tx->controlLane() != nullptr) {
        // R-R3-39: the transmit lane makes the same choice below, from the
        // RF gate as the keying calls queued before this one leave it.
        m_tx->stopPsCorrection();
        return;
    }
    if (!m_tx->isRunning()) {
        // With TXA quiescent no audio or PSCC block can finish the normal
        // END/reset transitions. The native helper fences stale workers and
        // publishes a durable CALCC/IQC acknowledgement synchronously.
        m_tx->stopPsCorrectionQuiescent();
        return;
    }
    // Request the active-stream IQC END directly; this does not depend on a
    // later paired-feedback pscc block. TXA audio drains the ramp and the
    // run/busy readback remains authoritative for completion.
    m_tx->requestPsCorrectionStop();
}

void PureSignal::clearTransientOperationsForOff()
{
    resetBestCorrectionTracking(true, QString());
    m_autoON = false;
    m_demandAutoOn = false;
    m_demandCalibrationFailed = false;
    m_demandRefining = false;
    m_demandExternalPaChanged = false;
    m_demandRefinePasses = 0;
    m_singleCalON = false;
    m_restoreON = false;
    m_performingSingleCal = false;
    m_performingSingleCalRetries = 0;
    m_singleAttempted = false;
    m_saveAutoOn = 0;
    m_saveSingleCalOn = 0;
    m_deltaDb = 0;
    m_aaSettleTimer.invalidate();
    m_lastSolutionStatus = 0;
#ifdef NEREUS_BUILD_TESTS
    m_aaSettleExpiredForTest = false;
#endif
    m_aaState = AutoAttenuateState::Monitor;
    m_aaCancelPending = false;
    m_OFF = true;
    m_cmdState = m_tx ? CommandState::TurnOff : CommandState::Off;
}

bool PureSignal::applyAcceptedSettingsToEngine()
{
    // Callers must apply board capabilities before accepted settings can reach WDSP;
    // the radio connection does this before applying those settings.
    if (!m_settings || !m_tx || !canActuate() || !m_caps.hasPureSignal) {
        return false;
    }
    const double peak = hwPeak();
    if (!std::isfinite(peak) || peak <= 0.0) {
        qCWarning(lcDsp) << "PureSignal: refusing invalid hardware peak" << peak;
        return false;
    }
    constexpr int kThetisPsRate = 192000;
    const int feedbackRate = m_caps.psSampleRate > 0
        ? m_caps.psSampleRate : kThetisPsRate;
    m_tx->setPSFeedbackRate(feedbackRate);
    if (m_fb && m_caps.psSampleRate > 0) {
        m_fb->setSampleRate(m_caps.psSampleRate);
    }
    m_tx->setPSMoxDelay(m_settings->moxDelaySeconds());
    m_tx->setPSLoopDelay(m_settings->loopDelaySeconds());
    applyTxDelaySeconds(m_settings->requestedTxDelayNs() * 1.0e-9);
    m_tx->setPSHWPeak(peak);
    // Only push tuning when a persisted setting differs from the WDSP 2.2.0
    // stock defaults; live edits below always re-push the full set.
    if (!psTuningIsStock(*m_settings)) applyTuningSettingsToEngine();
    m_tx->setPSRunCal(m_settings->runCalibrationProcessing() ? 1 : 0);
    m_operationalSettingsApplied = true;
    return true;
}

void PureSignal::applyTuningSettingsToEngine()
{
    if (!m_tx || !m_settings) return;
    // WD5Y overlay: forward the optional WDSP 2.2.0 PureSignal fine-tuning
    // settings.  Defaults are the stock 2.2.0 constants, so nothing changes
    // until the operator tunes a control in the PureSignal window.
    m_tx->setPSEMAAlpha(m_settings->emaAlpha());
    m_tx->setPSStabilize(m_settings->stabilize());
    m_tx->setPSPinMode(m_settings->pinEnabled());
    m_tx->setPSPinAlpha(m_settings->pinAlpha());
    static constexpr int kTintInts[3] = {16, 8, 4};
    static constexpr int kTintSpi[3]  = {256, 512, 1024};
    const int tint = std::clamp(m_settings->tintIndex(), 0, 2);
    m_tx->setPSIntsAndSpi(kTintInts[tint], kTintSpi[tint]);
    m_tx->setPSOutlierSigma(m_settings->outlierEnabled()
                                ? m_settings->outlierSigma() : 0.0);
    m_tx->setPSEQEnable(m_settings->eqEnabled());
    m_tx->setPSDCBEnable(m_settings->dcbEnabled());
    m_tx->setPSDCBCap(m_settings->dcbCap());
}

bool PureSignal::applyCurrentCorrection()
{
    if (!m_tx || !canActuate()) {
        return false;
    }
    if (m_autoTunePhase != AutoTunePhase::Idle) {
        cancelImd3AutoTune(QStringLiteral("Applying current correction stopped auto-tune; baseline tuning restored."),
                           /*resumeCalibration=*/false);
    }
    retirePendingRestoreOperation();
    const auto available = m_tx->psCorrectionAvailable();
    if (!available || !*available || !m_tx->applyPsCorrection()) {
        return false;
    }
    beginSettingsHydration();
    forceAutoCalDisable();
    endSettingsHydration();
    m_autoON = false;
    m_demandAutoOn = false;
    m_demandCalibrationFailed = false;
    m_OFF = false;
    m_restoreON = false;
    m_performingSingleCal = false;
    m_singleCalON = false;
    m_cmdState = CommandState::StayOn;
    // Applying retained IQC curves does not require feedback collection.
    setPsEnabledWithFanOut(false);
    return true;
}

void PureSignal::retireSessionOperations()
{
    resetBestCorrectionTracking(true, QString());
    if (m_autoTunePhase != AutoTunePhase::Idle) {
        cancelImd3AutoTune(QStringLiteral("Session retired; baseline tuning restored."),
                           /*resumeCalibration=*/false);
    }
    invalidateCorrectionSummary();
    retirePendingFileOperation();
    clearTransientOperationsForOff();
    if (m_tx) {
        // Preserve the desired settings object while forcing the retiring
        // native session through its durable CALCC/IQC Off acknowledgement.
        requestNativeCorrectionStop();
        m_tx->setPSMox(false);
    } else {
        setPsEnabledWithFanOut(false);
    }
    m_cachedDisplaySnapshot.reset();
    m_ampViewSubscribed = false;
}

// ── Cal lifecycle ──────────────────────────────────────────────────────────

void PureSignal::singleCalibrate()
{
    // From Thetis PSForm.cs:451-463 btnPSCalibrate_Click [v2.10.4 dev19]
    // (Richard Samphire MW0LGE / Thetis contributors):
    // a second click cancels the pending request before any other side effect.
    if (m_singleCalON) {
        m_singleCalON = false;
        return;
    }
    cancelAutoAttenuation();
    if (!canActuate() || !runCalibrationProcessing()) {
        return;
    }
    retirePendingRestoreOperation();
    // From Thetis PSForm.cs:466-478 btnPSCalibrate_Click [v2.10.3.13]:
    //   if (_singlecalON) { _singlecalON = false; return; }
    //   console.ForcePureSignalAutoCalDisable();
    //   _singlecalON = true;
    //   console.PSState = false;
    //
    // Also covers PSForm.cs:481-484 SingleCalrun [v2.10.3.13]:
    //   //-W2PA Adds capability for CAT control via console
    //   public void SingleCalrun() { btnPSCalibrate_Click(...); }
    // — same body, exposed for CAT clients.  We collapse both into this
    // entry point since NereusSDR's CAT layer reaches PureSignal directly.
    beginSettingsHydration();
    forceAutoCalDisable();
    endSettingsHydration();
    m_autoON = false;
    m_OFF = false;
    m_singleCalON = true;
    // The cmd-state machine picks up _singlecalON on the next tick.
    // ForcePS sends the SetPSControl(1, 0, 0, 0) immediately so the engine
    // resets to LRESET before the SingleCalibrate state runs.
    if (m_tx) {
        m_tx->setPSControl(/*reset=*/1, /*mancal=*/0,
                           /*automode=*/0, /*turnon=*/0);
    }
    emit calibrationStarted();
}

void PureSignal::setPsEnabledWithFanOut(bool on)
{
    // Codex Fix C — emit psEnabledChanged when the cmd-state machine flips
    // PSEnabled.  Ports the entry-condition check in every cmd-state case:
    //
    //   PSForm.cs:634  case eCMDState.OFF:                       if (PSEnabled)  PSEnabled = false;
    //   PSForm.cs:646  case eCMDState.TurnOnAutoCalibrate:       if (!PSEnabled) PSEnabled = true;
    //   PSForm.cs:662  case eCMDState.TurnOnSingleCalibrate:     if (!PSEnabled) PSEnabled = true;
    //   PSForm.cs:678  case eCMDState.StayON:                    if (PSEnabled)  PSEnabled = false;
    //   PSForm.cs:705  case eCMDState.TurnOFF:                   if (!PSEnabled) PSEnabled = true;
    //   PSForm.cs:720  case eCMDState.IntiateRestoredCorrection: if (!PSEnabled) PSEnabled = true;
    //                                                                  [all v2.10.3.13]
    //
    // The PSEnabled property setter at PSForm.cs:235-269 [v2.10.3.13] is the
    // fan-out itself — it calls UpdateDDCs / SetPureSignal / SendHighPriority
    // / setPSRunCal.  In NereusSDR the calcc-side setPSRunCal is already
    // wired inline at each cmd-state case (see pollTimerTick); the radio /
    // DDC side moves to subscribers of psEnabledChanged
    // (RadioModel::wireConnectionSignals).  The step attenuator's
    // ATT-on-TX gate is not part of this setter: it follows the PS-A state
    // (autoCalEnabledChanged), as console.cs:29612-29616 [v2.10.3.15]
    // tests chkFWCATUBypass.Checked.
    if (on == m_psEnabled) {
        return;
    }
    m_psEnabled = on;
    emit psEnabledChanged(on);
}

void PureSignal::setEnabled(bool enabled)
{
    if (enabled && !canActuate()) {
        return;
    }
    if (!enabled) {
        if (m_autoTunePhase != AutoTunePhase::Idle) {
            cancelImd3AutoTune(QStringLiteral("PureSignal disabled; baseline tuning restored."),
                               /*resumeCalibration=*/false);
        }
        invalidateCorrectionSummary();
        retirePendingFileOperation();
        beginSettingsHydration();
        forceAutoCalDisable();
        endSettingsHydration();
        clearTransientOperationsForOff();
        m_autoAttTimer.stop();
        if (!m_pollTimer.isActive()) {
            m_pollTimer.start();
        }
        if (m_tx) {
            requestNativeCorrectionStop();
        }
    }
    if (enabled == m_enabled) {
        return;
    }
    m_enabled = enabled;
    if (m_enabled) {
        m_OFF = false;
        m_pollTimer.start();
        m_autoAttTimer.start();
    } else {
        // The stop request and transient-state retirement were issued above,
        // including when this setter is called repeatedly with false.
    }
    emit enabledChanged(m_enabled);
}

double PureSignal::getHwPeak() const
{
    // ANAN-G2E bench-fix 2026-05-23 (JJ Boyd): expose calcc's current
    // hardware peak so PsForm GetPk label can mirror Thetis PSForm.cs:614
    // [v2.10.3.13].  Returns 0.0 when no TX channel is bound (e.g.
    // pre-connect).  Const-cast required because TxChannel::getPSHWPeak
    // wraps a non-const WDSP call (GetPSHWPeak); the WDSP call itself
    // is read-only despite the missing const qualifier.
    if (!m_tx) {
        return 0.0;
    }
    return const_cast<TxChannel*>(m_tx)->getPSHWPeak();
}

void PureSignal::setAutoCalEnabled(bool on)
{
    // From Thetis PSForm.cs:272-289 AutoCalEnabled property [v2.10.3.13]:
    //   _autocal_enabled = value;
    //   if (_autocal_enabled) { _autoON = true;  console.PSState = true;  }
    //   else                  { _OFF    = true;  console.PSState = false; }
    if (m_settings) m_settings->setAutoCalEnabled(on);
}

void PureSignal::forcePS()
{
    // From Thetis PSForm.cs:924-954 [v2.10.3.13] — ForcePS body.  The
    // SetPSControl fan-out is implemented here; the persisted-state pushes
    // (LoopDelay / TXDelay / MoxDelay / AutoAttenuate / OnTop /
    // QuickAttenuate / Show2ToneMeasurements)
    // are issued by the UI surfaces (PsForm) at task 11+ — they bind their
    // controls' value-changed signals to TxChannel setter methods directly.
    if (!m_tx || !canActuate()) {
        return;
    }
    if (!m_autoON) {
        m_tx->setPSControl(/*reset=*/1, /*mancal=*/0,
                           /*automode=*/0, /*turnon=*/0);
    } else {
        m_tx->setPSControl(/*reset=*/0, /*mancal=*/0,
                           /*automode=*/1, /*turnon=*/0);
    }
}

void PureSignal::reset()
{
    if (m_autoTunePhase != AutoTunePhase::Idle) {
        cancelImd3AutoTune(QStringLiteral("PureSignal reset stopped auto-tune; baseline tuning restored."),
                           /*resumeCalibration=*/false);
    }
    invalidateCorrectionSummary();
    // From Thetis PSForm.cs:486-491 btnPSReset_Click [v2.10.3.13]:
    //   console.ForcePureSignalAutoCalDisable();
    //   if (!_OFF) _OFF = true;
    //   console.PSState = false;
    // Invalidate an asynchronous restore before requesting Off. The vendor
    // cancel barrier guarantees that no stale IQC mutation can occur after
    // this call returns; worker completion remains observable as Cancelled.
    retirePendingFileOperation();
    beginSettingsHydration();
    forceAutoCalDisable();
    endSettingsHydration();
    clearTransientOperationsForOff();
    if (m_tx) {
        requestNativeCorrectionStop();
    }
}

void PureSignal::forceAutoCalDisable()
{
    // From Thetis console.cs:43705 [v2.10.3.13]:
    //   public void ForcePureSignalAutoCalDisable() {
    //       chkFWCATUBypass.Checked = false;
    //   }
    // The fan-out via chkFWCATUBypass_CheckedChanged then sets
    // psform.AutoCalEnabled = false (console.cs:43712 [v2.10.3.13]).
    setAutoCalEnabled(false);
}

void PureSignal::setDefaultPeaks()
{
    // From Thetis PSForm.cs:547-550 SetDefaultPeaks [v2.10.3.13]:
    //   psdefpeak(HardwareSpecific.PSDefaultPeak);
    // psdefpeak (PSForm.cs:371-381 [v2.10.3.13]) writes the value into
    // txtPSpeak, which fires PSpeak_TextChanged (PSForm.cs:787-794
    // [v2.10.3.13]), which updates _PShwpeak, calls SetPSHWPeak, and
    // refreshes pbWarningSetPk via UpdateWarningSetPk.
    //
    // Route through setHwPeak() so the m_hwPeak cache + hwPeakChanged
    // signal fire alongside the WDSP push.  Otherwise PsForm's editable
    // txtPSpeak field — which subscribes to hwPeakChanged — would
    // continue to display the old per-bench value after a Default click,
    // even though WDSP itself is using the new psDefaultPeak.
    if (m_settings) m_settings->setHardwarePeakOverrideEnabled(false);
    if (m_tx && m_operationalSettingsApplied) m_tx->setPSHWPeak(m_caps.psDefaultPeak);
}

// ── Save / restore ─────────────────────────────────────────────────────────

bool PureSignal::saveCorrections(const QString& filename)
{
    // From Thetis PSForm.cs:524-532 btnPSSave_Click [v2.10.3.13]:
    //   System.IO.Directory.CreateDirectory(console.AppDataPath + "PureSignal\\");
    //   SaveFileDialog savefile1 = new SaveFileDialog();
    //   ...
    //   if (savefile1.ShowDialog() == DialogResult.OK)
    //       puresignal.PSSaveCorr(_txachannel, savefile1.FileName);
    // Directory creation + dialog handling lives in the UI layer (Task 8
    // PsForm); this method just forwards the user-chosen filename to
    // calcc.  Returns false when the TX channel isn't wired yet (e.g.
    // before WdspEngine init lambda runs) or filename is empty.
    return beginSaveCorrections(filename).has_value();
}

bool PureSignal::restoreCorrections(const QString& filename)
{
    // From Thetis PSForm.cs:534-545 btnPSRestore_Click [v2.10.3.13]:
    //   ...
    //   if (openfile1.ShowDialog() == DialogResult.OK) {
    //       console.ForcePureSignalAutoCalDisable();
    //       _OFF = false;
    //       puresignal.PSRestoreCorr(_txachannel, openfile1.FileName);
    //       _restoreON = true;
    //   }
    return beginRestoreCorrections(filename).has_value();
}

std::optional<Ps3FileOperationToken> PureSignal::beginSaveCorrections(
    const QString& filename)
{
    if (!m_tx || m_pendingFileOperation) {
        return std::nullopt;
    }
    if (m_autoTunePhase != AutoTunePhase::Idle) {
        emit feedbackError(QStringLiteral(
            "PureSignal: IMD3 auto-tune is running; uncheck Auto-tune to cancel before saving corrections."));
        return std::nullopt;
    }
    const auto completion = m_tx->psSaveCorr(filename);
    if (!completion) {
        return std::nullopt;
    }
    Ps3FileOperationToken token{Ps3FileOperationKind::Save,
                                m_sessionGeneration, *completion};
    m_pendingFileOperation = token;
    m_fileOperationTimer.restart();
    emit fileOperationAccepted(static_cast<int>(token.kind),
                               token.sessionGeneration,
                               token.nativeCompletionGeneration);
    return token;
}

std::optional<Ps3FileOperationToken> PureSignal::beginRestoreCorrections(
    const QString& filename)
{
    // Native restore asserts turnon (vendored calcc.c:2404), which can skip
    // the reset acknowledgement between host polls. Do not dispatch it while
    // AutoAtt still owns a reset/settle transaction or cancellation drain.
    if (!m_tx || m_pendingFileOperation || !canActuate()
        || m_aaState != AutoAttenuateState::Monitor || m_aaCancelPending) {
        return std::nullopt;
    }
    if (m_autoTunePhase != AutoTunePhase::Idle) {
        emit feedbackError(QStringLiteral(
            "PureSignal: IMD3 auto-tune is running; uncheck Auto-tune to cancel before restoring corrections."));
        return std::nullopt;
    }
    // Refuse native restore while a calibration is mid-collection/calculation
    // or corrections are still applied.  A quiet LRESET with no applied
    // correction (for example after Auto-Attenuate canceled its reset
    // sequence) is safe to restore: pollFileOperation disables Auto-Cal and
    // takes over with restoreON when the file op succeeds.
    const bool midCalibration =
        (m_cmdState == CommandState::AutoCalibrate
         || m_cmdState == CommandState::SingleCalibrate)
        && (m_info[15] != static_cast<int>(EngineState::LRESET)
            || m_info[14] != 0);
    if (midCalibration) {
        emit feedbackError(QStringLiteral(
            "PureSignal: finish or turn off calibration before restoring a correction."));
        return std::nullopt;
    }
    const auto completion = m_tx->psRestoreCorr(filename);
    if (!completion) {
        return std::nullopt;
    }
    invalidateCorrectionSummary();
    Ps3FileOperationToken token{Ps3FileOperationKind::Restore,
                                m_sessionGeneration, *completion};
    m_pendingFileOperation = token;
    m_fileOperationTimer.restart();
    emit fileOperationAccepted(static_cast<int>(token.kind),
                               token.sessionGeneration,
                               token.nativeCompletionGeneration);
    return token;
}

void PureSignal::retirePendingFileOperation()
{
    if (!m_pendingFileOperation) {
        return;
    }
    const auto token = *m_pendingFileOperation;
    if (m_tx) {
        m_tx->cancelPsFileOperation(token.kind);
    }
    m_pendingFileOperation.reset();
    m_fileOperationTimer.invalidate();
    emit fileOperationRetired(static_cast<int>(token.kind),
                              token.sessionGeneration,
                              token.nativeCompletionGeneration);
}

void PureSignal::retirePendingRestoreOperation()
{
    if (m_pendingFileOperation
        && m_pendingFileOperation->kind == Ps3FileOperationKind::Restore) {
        retirePendingFileOperation();
    }
}

void PureSignal::pollFileOperation()
{
    if (!m_pendingFileOperation || !m_tx) {
        return;
    }
    const auto token = *m_pendingFileOperation;
    if (token.sessionGeneration != m_sessionGeneration) {
        retirePendingFileOperation();
        return;
    }
    const auto status = m_tx->psFileOperationStatus(token.kind);
    if ((!status || status->pending)
        && m_fileOperationTimer.isValid()
        && m_fileOperationTimer.elapsed() > 10000) {
        // Thetis v2.10.4 dev19 (Richard Samphire MW0LGE / Thetis contributors)
        // CheckCorrection timeout: cancel the native operation and publish a
        // Failure rather than leaving the action pending forever.
        m_tx->cancelPsFileOperation(token.kind);
        m_pendingFileOperation.reset();
        m_fileOperationTimer.invalidate();
        emit fileOperationCompleted(
            static_cast<int>(token.kind),
            static_cast<int>(Ps3FileOperationResult::Failure),
            token.sessionGeneration,
            token.nativeCompletionGeneration);
        return;
    }
    if (!status || status->pending) {
        return;
    }
    if (status->generation != token.nativeCompletionGeneration) {
        // A later native generation cannot satisfy an older host request.
        retirePendingFileOperation();
        return;
    }
    if (token.kind == Ps3FileOperationKind::Restore) {
        // The restored worker can replace IQC after a concurrent calibration.
        // Its completion retires any measurement from before that replacement.
        invalidateCorrectionSummary();
    }
    m_pendingFileOperation.reset();
    m_fileOperationTimer.invalidate();
    emit fileOperationCompleted(static_cast<int>(token.kind),
                                static_cast<int>(status->result),
                                token.sessionGeneration,
                                token.nativeCompletionGeneration);
    if (token.kind == Ps3FileOperationKind::Restore
        && status->result == Ps3FileOperationResult::Success
        && canActuate()) {
        // Restore owns the next correction state. Clear the desired auto
        // preference without dispatching an intervening operational Off.
        beginSettingsHydration();
        forceAutoCalDisable();
        endSettingsHydration();
        m_OFF = false;
        m_restoreON = true;
    }
}

// ── Two-tone integration ──────────────────────────────────────────────────

void PureSignal::setTwoToneOn(bool on)
{
    // From Thetis PSForm.cs:508-522 btnPSTwoToneGen_Click [v2.10.3.13]:
    //   if (_ttgenON == false) { ...; _ttgenON = true; console.SetupForm.TTgenrun = true; }
    //   else                   { ...; _ttgenON = false; console.SetupForm.TTgenrun = false; }
    // In NereusSDR the TwoToneController owns the activation orchestrator
    // (chunk I); here we forward setActive(on) when wired.
    if (on && !canActuate()) return;
    if (m_twoTone) {
        m_twoTone->setActive(on);
    }
}

// ── Status reads ──────────────────────────────────────────────────────────

int PureSignal::feedbackTargetOffsetDb() const noexcept
{
    if (m_settings && m_settings->feedbackTargetOffsetOverrideEnabled()) {
        return m_settings->feedbackTargetOffsetDb();
    }
    return m_caps.psDefaultFeedbackTargetOffsetDb;
}

double PureSignal::feedbackZoneScaleForOffset(int offsetDb) noexcept
{
    if (offsetDb <= 0) return 1.0;
    if (offsetDb > 20) offsetDb = 20;
    return std::pow(10.0, -static_cast<double>(offsetDb) / 20.0);
}

double PureSignal::feedbackThresholdScale() const noexcept
{
    return feedbackZoneScaleForOffset(feedbackTargetOffsetDb());
}

double PureSignal::feedbackTargetLevel() const noexcept
{
    // Thetis PSForm.cs:1124-1135 [v2.10.3.13]: extra attenuation N dB
    // yields target 152 * 10^(-N/20); N=0 is the exact stock target 152.293.
    constexpr double kStockTargetFeedback = 152.293;
    return kStockTargetFeedback * feedbackThresholdScale();
}

bool PureSignal::isFeedbackLevelOKRange() const noexcept
{
    const int fb = m_feedbackLevel.load();
    const double scale = feedbackThresholdScale();
    return fb > 128.0 * scale && fb <= 181.0 * scale;
}

QColor PureSignal::feedbackColour() const
{
    return computeFeedbackColour(m_feedbackLevel.load());
}

QColor PureSignal::computeFeedbackColour(int level) const
{
    // From Thetis PSForm.cs:1123-1138 FeedbackColourLevel [v2.10.3.13]:
    //   if (FeedbackLevel > 181) {
    //       if (_bInvertRedBlue) return Color.Red;
    //       return Color.DodgerBlue;
    //   }
    //   else if (FeedbackLevel > 128) return Color.Lime;
    //   else if (FeedbackLevel > 90)  return Color.Yellow;
    //   else {
    //       if (_bInvertRedBlue) return Color.DodgerBlue;
    //       return Color.Red;
    //   }
    // Color values match System.Drawing exact RGBs:
    //   DodgerBlue = #1E90FF
    //   Lime       = #00FF00
    //   Yellow     = #FFFF00
    //   Red        = #FF0000
    // WD5Y overlay: zone thresholds scale with the effective feedback target
    // (offset 0 -> exact stock 181/128/90).  Thetis note PSForm.cs:1127-1131:
    // "thresholds/zones/ddB all derive from it".
    const double scale = feedbackThresholdScale();
    if (level > 181.0 * scale) {
        if (m_invertRedBlue) {
            return QColor(0xFF, 0x00, 0x00); // Red
        }
        return QColor(0x1E, 0x90, 0xFF); // DodgerBlue
    }
    if (level > 128.0 * scale) {
        return QColor(0x00, 0xFF, 0x00); // Lime
    }
    if (level > 90.0 * scale) {
        return QColor(0xFF, 0xFF, 0x00); // Yellow
    }
    if (m_invertRedBlue) {
        return QColor(0x1E, 0x90, 0xFF); // DodgerBlue
    }
    return QColor(0xFF, 0x00, 0x00); // Red
}

// ── UI mirror state ───────────────────────────────────────────────────────

void PureSignal::setInvertRedBlue(bool on)
{
    if (on == m_invertRedBlue) {
        return;
    }
    m_invertRedBlue = on;
    emit invertRedBlueChanged(m_invertRedBlue);
    emit feedbackColourChanged(feedbackColour());
}

void PureSignal::setHideFeedback(bool on)
{
    if (on == m_hideFeedback) {
        return;
    }
    m_hideFeedback = on;
    emit hideFeedbackChanged(m_hideFeedback);
}

// ── Calibration option setters (Task 8 PsForm-driven) ────────────────────
//
// Each setter early-returns when the new value matches the cached value.
// When m_tx is wired, the value is forwarded to the corresponding TxChannel
// calcc setter; otherwise the cache is updated and the WDSP push happens
// later via forcePS() (which the UI will call after wiring lands).
//
// The forwarding maps mirror PSForm.cs *_CheckedChanged / *_ValueChanged
// handlers byte-for-byte [v2.10.3.13] — see the inline cite in each
// declaration block in PureSignal.h.

void PureSignal::setAutoAttenuate(bool on)
{
    if (m_settings) m_settings->setAutoAttenuate(on);
}

void PureSignal::setQuickAttenuate(bool on)
{
    if (m_settings) m_settings->setQuickAttenuate(on);
}

void PureSignal::setMoxDelay(double seconds)
{
    if (m_settings) m_settings->setMoxDelaySeconds(seconds);
}

void PureSignal::setCalDelay(double seconds)
{
    if (m_settings) m_settings->setLoopDelaySeconds(seconds);
}

void PureSignal::setAmpDelay(int ns)
{
    if (m_settings) m_settings->setRequestedTxDelayNs(ns);
}

void PureSignal::setRunCalibrationProcessing(bool run)
{
    if (m_settings) m_settings->setRunCalibrationProcessing(run);
}

void PureSignal::setLoopback(bool on)
{
    if (on == m_loopback) { return; }
    m_loopback = on;
    // UI-only mirror; the panadapter wire-through is Task 13.
    emit loopbackChanged(on);
}

void PureSignal::setShow2ToneMeasurements(bool on)
{
    if (on == m_show2Tone) { return; }
    m_show2Tone = on;
    // UI-only mirror; the SpectrumWidget IMD overlay is Task 12.  From
    // Thetis PSForm.cs:968-971 chkShow2ToneMeasurements_CheckedChanged
    // [v2.10.3.13]: Display.ShowIMDMeasurments = chkShow2ToneMeasurements.Checked;
    emit show2ToneMeasurementsChanged(on);
}

void PureSignal::setHwPeak(double peak)
{
    if (!m_settings) return;
    auto values = m_settings->values();
    values.hardwarePeakOverride = peak;
    values.hardwarePeakOverrideEnabled = true;
    m_settings->apply(values);
}

// ── Per-board defaults ────────────────────────────────────────────────────

void PureSignal::applyBoardCapabilities(const BoardCapabilities& caps)
{
    applyBoardCapabilities(caps, caps.protocol);
}

void PureSignal::applyBoardCapabilities(const BoardCapabilities& caps, ProtocolVersion protocol,
                                        HPSDRModel model)
{
    BoardCapabilities withModel = caps;
    withModel.psDefaultFeedbackTargetOffsetDb =
        BoardCapsTable::pureSignalFeedbackTargetOffsetForModel(model);
    applyBoardCapabilities(withModel, protocol);
}

void PureSignal::applyBoardCapabilities(const BoardCapabilities& caps, ProtocolVersion protocol)
{
    m_caps = caps;
    m_caps.psDefaultPeak = BoardCapsTable::pureSignalDefaultPeakFor(caps, protocol);
    // Push the per-board default peak through the calcc engine.  The
    // Thetis equivalent is psdefpeak (PSForm.cs:371-381 [v2.10.3.13])
    // chained from setDefaultPeaks; here we apply it directly.
    if (m_tx && m_operationalSettingsApplied && m_caps.hasPureSignal) {
        m_tx->setPSHWPeak(hwPeak());
    }
    // Push the per-board feedback rate to the feedback channel.
    //
    // From Thetis cmaster.cs:535 [v2.10.3.13]:
    //   puresignal.SetPSFeedbackRate(txch, ps_rate);   // ps_rate=192000 universally
    // The cmaster.cs:424 [v2.10.3.13] declaration:
    //   private static int ps_rate = 192000;
    // shows the rate is a SINGLE universal constant — Thetis does NOT
    // branch on board for SetPSFeedbackRate.
    //
    // HL2's psSampleRate=0 sentinel applies to the DDC sample rate (codec
    // sets rate[0]=rate[1]=rx1Rate per mi0bot console.cs:8472-8488
    // [v2.10.3.13-beta2] "HL2 can work at a high sample rate"), NOT to the
    // calcc feedback-rate clock — calcc.c:1069 [v2.10.3.13] stores
    // `a->rate = rate;` and uses it as the delay-time divisor:
    //   a->ctrl.moxsamps  = (int)(a->rate * a->ctrl.moxdelay);   // calcc.c:1070
    //   a->ctrl.waitsamps = (int)(a->rate * a->ctrl.loopdelay);  // calcc.c:1071
    // Passing 0 produces moxsamps=0 + waitsamps=0 + bogus state-machine
    // timeouts.  Resolve the sentinel here to the universal Thetis value.
    constexpr int kThetisPsRate = 192000;   // cmaster.cs:424 [v2.10.3.13]
    const int psFeedbackRateHz = (m_caps.psSampleRate > 0)
                                  ? m_caps.psSampleRate
                                  : kThetisPsRate;
    if (m_tx && m_operationalSettingsApplied) {
        m_tx->setPSFeedbackRate(psFeedbackRateHz);
    }
    if (m_fb && m_caps.psSampleRate > 0) {
        m_fb->setSampleRate(m_caps.psSampleRate);
    }

    // Bulk push the three PS timing parameters to WDSP — mirrors the
    // udPS*_ValueChanged(this, e) chain Thetis fires at PSForm.cs:942-944
    // [v2.10.3.13] when the form initializes.  Without these pushes, WDSP
    // sits at its create_calcc / create_delay zero defaults (calcc.c:190-205
    // [v2.10.3.13]) regardless of what the C++ Q_PROPERTY mirror values
    // are.  The setAmpDelay/setMoxDelay/setCalDelay setters all early-return
    // when called with the value they already have, so a "click button"
    // user flow never re-pushes initial values either.
    //
    // Concrete failure mode pre-fix (HL2 bench, 7 MHz, 2-Tone):
    //   - WDSP txdelay=0 (we never pushed 150 ns); calcc compares TX[t]
    //     vs FB[t] (no cable-delay compensation) → iqc LUT cc[0]≈-0.54,
    //     cs[0]≈-0.85 → constant ~120° phase rotation across envelope
    //     range.  Thetis on the same radio shows AmpView Phs Corr flat
    //     near 0° because Thetis pushed 150 ns at PSForm init.
    //   - calcc moxdelay=0 (we never pushed 0.2 s) → LMOXDELAY state
    //     short-circuits immediately into LSETUP without the settling
    //     pause Thetis uses.
    if (m_tx) {
        // From Thetis PSForm.cs:505 udPSPhnum_ValueChanged [v2.10.3.13]:
        //   double actual_delay = puresignal.SetPSTXDelay(_txachannel,
        //       (double)udPSPhnum.Value * 1.0e-09);
        applyTxDelaySeconds(static_cast<double>(ampDelay()) * 1.0e-9);
        // From Thetis PSForm.cs:495 udPSMoxDelay_ValueChanged [v2.10.3.13]:
        //   puresignal.SetPSMoxDelay(_txachannel, (double)udPSMoxDelay.Value);
        m_tx->setPSMoxDelay(moxDelay());
        // From Thetis PSForm.cs:500 udPSCalWait_ValueChanged [v2.10.3.13]:
        //   puresignal.SetPSLoopDelay(_txachannel, (double)udPSCalWait.Value);
        m_tx->setPSLoopDelay(calDelay());
    }
}

std::optional<Ps3Snapshot> PureSignal::ps3DisplaySnapshot(
    std::uint64_t sessionGeneration,
    std::uint64_t sequence,
    std::int64_t capturedAtUnixMilliseconds)
{
    if (!m_tx || !m_ampViewSubscribed) {
        return std::nullopt;
    }
    if (sessionGeneration != m_sessionGeneration) return std::nullopt;
    if (m_cachedDisplaySnapshot
        && capturedAtUnixMilliseconds - m_cachedDisplaySnapshot->capturedAtUnixMilliseconds
               < kPollIntervalMs) {
        return m_cachedDisplaySnapshot;
    }
    m_cachedDisplaySnapshot = m_tx->getPs3DisplaySnapshot(
        sessionGeneration, sequence, capturedAtUnixMilliseconds);
    return m_cachedDisplaySnapshot;
}

void PureSignal::setAmpViewSubscribed(bool subscribed)
{
    if (m_ampViewSubscribed == subscribed) return;
    m_ampViewSubscribed = subscribed;
    if (!subscribed) m_cachedDisplaySnapshot.reset();
}

void PureSignal::setSessionGeneration(std::uint64_t generation)
{
    if (generation == m_sessionGeneration) return;
    retireSessionOperations();
    m_sessionGeneration = generation;
    m_statusSequence = 0;
    m_cachedDisplaySnapshot.reset();
    m_ampViewSubscribed = false;
}

void PureSignal::setTimersEnabled(bool on)
{
    if (on) {
        if (!m_pollTimer.isActive())    m_pollTimer.start();
        if (!m_autoAttTimer.isActive()) m_autoAttTimer.start();
    } else {
        m_pollTimer.stop();
        m_autoAttTimer.stop();
    }
}

// ── MOX integration ───────────────────────────────────────────────────────

void PureSignal::onMoxChanged(bool mox)
{
    m_lastMox = mox;
    if (!mox && m_autoTunePhase != AutoTunePhase::Idle) {
        cancelImd3AutoTune(QStringLiteral("MOX released; baseline tuning restored."));
    }
    // From Thetis design — calcc enters its TX-aware state on MOX up and
    // transitions to LSTAYON / LWAIT on MOX down.  SetPSMox is the only
    // MOX-event signal needed.  PSEnabled fan-out (cmaster routing-bit
    // load + audio-mixer state + DSPRunCal etc., PSForm.cs:202-269
    // [v2.10.3.13]) is handled by the per-board codec layer (Task 5)
    // and the ReceiverManager DDC routing (Task 6) — this coordinator
    // doesn't duplicate that work.
    if (m_tx && (!mox || canActuate())) {
        m_tx->setPSMox(mox);
    }
    // WD5Y overlay: demand mode keeps the engine calibrated across a keyed
    // period, but WDSP resets calibration when the TX window closes.  Re-arm
    // one Single-Cal measurement on each key-down so the engine is enabled
    // and a correction is applied again; while keyed, the deterministic
    // demand triggers continue to govern any further recalibration.
    if (mox && m_demandAutoOn) {
        m_demandRefining = false;
        m_demandRefinePasses = 0;
    }
    if (mox && m_demandAutoOn && demandModeRequested()
        && m_cmdState != CommandState::TurnOnSingleCalibrate
        && m_cmdState != CommandState::SingleCalibrate
        && m_cmdState != CommandState::TurnOnAutoCalibrate
        && m_cmdState != CommandState::AutoCalibrate
        && m_cmdState != CommandState::InitiateRestoredCorrection
        && m_cmdState != CommandState::TurnOff) {
        captureDemandTriggerSnapshot();
        m_demandExternalPaChanged = false;
        requestDemandCalibration(QStringLiteral("MOX keyed"));
    }
    if (!mox) {
        if (bestCorrectionEnabled()) {
            m_bestCorrectionSampleSum = 0.0;
            m_bestCorrectionSampleCount = 0;
            m_bestCorrectionSettleRemaining = 0;
        }
        cancelAutoAttenuation();
        const bool wasRefining = m_demandRefining;
        m_demandRefining = false;
        m_demandRefinePasses = 0;
        if (wasRefining
            && (m_cmdState == CommandState::StayOn
                || m_cmdState == CommandState::TurnOnSingleCalibrate)) {
            // Drop a queued low-feedback refinement pass on key-up; the next
            // key-down re-arms demand calibration from a fresh snapshot.
            m_singleCalON = false;
            m_performingSingleCal = false;
        }
    }

    // ANAN-G2E bench-fix 2026-05-23 (JJ Boyd): on each MOX-on transition
    // while PS-A is armed, re-sync m_aaLastSeenCalCount = m_calCount so
    // the FIRST autoAttentionTick after MOX engages waits for calcc to
    // actually start a NEW cycle before firing.  Without this, calCount
    // may have drifted between PS-on and MOX-on (e.g. if a PRIOR MOX
    // cycle left calCount at N, and the next MOX-on starts cycle N+1),
    // and the first auto-att fire would read info[4] from BEFORE the
    // post-MOX PSCC pump has had time to fill its buffer — producing
    // the same stale-data 31 dB ATT slam observed on the G2E bench at
    // 11:58:03.570.  Cite: NereusSDR-only divergence (Thetis's parallel
    // CalibrationAttemptsChanged gate uses _info[5] vs _oldInfo[5]
    // which is auto-synced every timer1 tick — see setAutoCalEnabled
    // header for the full story).
    if (mox && isAutoCalEnabled()) {
        m_aaLastSeenAttemptCount = m_calAttempts.load();
    }
}

// ── Polling tick (timer1code port) ────────────────────────────────────────

bool PureSignal::hasInfoChanged(const int* current16) const
{
    // From Thetis PSForm.cs:1086-1095 HasInfoChanged [v2.10.3.13]:
    //   for (int n = 0; n < 16; n++)
    //     if (_info[n] != _oldInfo[n]) return true;
    //   return false;
    for (int i = 0; i < 16; ++i) {
        if (current16[i] != m_oldInfo[i]) {
            return true;
        }
    }
    return false;
}

void PureSignal::pollTimerTick()
{
    // WD5Y overlay: bounded auto-tune timeouts and gate loss are also
    // checked on the poll cadence, even if no new spectrum frame arrives.
    if (m_tx) {
        pollImd3AutoTune();
    }
    if (bestCorrectionEnabled()) {
        refreshBestCorrectionCondition();
    }
    // Phase 3M-4 bench-fix Round 2: thin wrapper.  Reads the info[]
    // vector from WDSP via TxChannel::getPSInfo, then dispatches to
    // processNewInfo() which holds change detection, signal emission,
    // and the cmd-state machine.  Tests bypass the WDSP read by calling
    // processNewInfo() directly with a synthetic info[] buffer.
    if (!m_tx) {
        return;
    }
    pollFileOperation();
    if (!m_enabled && m_cmdState == CommandState::Off && !m_OFF) {
        updateStatusSnapshot(++m_statusSequence,
                             QDateTime::currentMSecsSinceEpoch());
        return;
    }
    // Step 1: snapshot old info, read new info.  From Thetis PSForm.cs:
    // 1077-1085 GetInfo [v2.10.3.13]:
    //   fixed (void* dest = &_oldInfo[0])
    //   fixed (void* src  = &_info[0])
    //     Win32.memcpy(dest, src, 16 * sizeof(int));
    //   fixed (int* ptr = &(_info[0]))
    //     GetPSInfo(txachannel, ptr);
    int newInfo[16] = {};
    std::uint64_t controlSerial = 0;
    if (!m_tx->getPSInfo(newInfo, &controlSerial)) {
        updateStatusSnapshot(++m_statusSequence,
                             QDateTime::currentMSecsSinceEpoch());
        return;
    }
    processNewInfo(newInfo, controlSerial);
    updateStatusSnapshot(++m_statusSequence,
                         QDateTime::currentMSecsSinceEpoch());
}

Ps3StatusSnapshot PureSignal::ps3StatusSnapshot() const
{
    return m_statusSnapshot;
}

void PureSignal::invalidateCorrectionSummary()
{
    m_summaryNeedsCalibrationBaseline = true;
    if (m_tx) {
        m_tx->invalidatePsCorrectionSummary();
    }
    // Retire the visible scalar immediately, while stop/restore commands
    // may still be queued. Only a new successful calibration can re-enable it.
    m_statusSnapshot.correctionSummaryValid = false;
    m_statusSnapshot.correctionGainAtPeak = 0.0;
    m_statusSnapshot.correctionPhaseSpanDegrees = 0.0;
    emit ps3StatusChanged();
}

void PureSignal::updateStatusSnapshot(std::uint64_t sequence,
                                      std::int64_t capturedAtUnixMilliseconds)
{
    Ps3StatusSnapshot next;
    next.channelId = m_tx ? m_tx->channelId() : -1;
    next.sessionGeneration = m_sessionGeneration;
    next.sequence = sequence;
    next.capturedAtUnixMilliseconds = capturedAtUnixMilliseconds;
    std::copy(std::begin(m_info), std::end(m_info), next.raw.begin());
    next.feedbackLevel = m_info[4];
    next.successfulCalibrations = m_info[5];
    next.solutionStatusBits = m_info[6];
    next.attemptedCalibrations = m_info[7];
    next.fileStatusBits = m_info[12];
    next.dogCount = m_info[13];
    next.correctionsApplied = m_info[14] == 1;
    next.engineState = m_info[15];
    next.solutionComparisonFailed = (m_info[6] & 0x01) != 0;
    next.overdriveOrBucketFillFailure = (m_info[6] & 0x02) != 0;
    next.saveFailed = (m_info[12] & 0x01) != 0;
    next.restoreFailed = (m_info[12] & 0x02) != 0;
    next.requestedTxDelayNs = m_settings
        ? m_settings->requestedTxDelayNs() : 0.0;
    next.appliedTxDelayNs = m_appliedTxDelayNs;
    next.hardwarePeak = m_tx ? m_tx->getPSHWPeak() : 0.0;
    next.maxTx = m_tx ? m_tx->getPSMaxTX() : 0.0;
    next.feedbackRateHz = m_caps.psSampleRate > 0 ? m_caps.psSampleRate : 192000;
    next.psEnabled = isPsEnabled();
    next.mox = m_mox ? m_mox->isMox() : m_lastMox;
    if (m_tx) {
        const auto runCal = m_tx->psRunCal();
        next.runCalibrationProcessing = runCal.value_or(false);
        const auto correction = m_tx->psCorrectionState();
        if (correction) {
            next.correctionRun = correction->run;
            next.correctionBusy = correction->busy;
        }
        const auto save = m_tx->psFileOperationStatus(Ps3FileOperationKind::Save);
        if (save) {
            next.saveGeneration = save->generation;
            next.savePending = save->pending;
            next.saveResult = static_cast<int>(save->result);
        }
        const auto restore = m_tx->psFileOperationStatus(Ps3FileOperationKind::Restore);
        if (restore) {
            next.restoreGeneration = restore->generation;
            next.restorePending = restore->pending;
            next.restoreResult = static_cast<int>(restore->result);
        }
    }
    if (m_tx && next.correctionsApplied) {
        if (const auto summary = m_tx->psCorrectionSummary()) {
            next.correctionSummaryValid = true;
            next.correctionGainAtPeak = summary->gainAtPeak;
            next.correctionPhaseSpanDegrees = summary->phaseSpanDegrees;
        }
    }
    m_statusSnapshot = next;
    emit ps3StatusChanged();
}

void PureSignal::processNewInfo(const int newInfo[16], std::uint64_t controlSerial)
{
    m_infoControlSerial = controlSerial;
    // From Thetis PSForm.cs:555-728 timer1code [v2.10.3.13].  Skeleton:
    //   1) puresignal.GetInfo(_txachannel)  — copies _info → _oldInfo,
    //      then GetPSInfo into _info.
    //   2) HasInfoChanged → update label text + per-property mirrors.
    //   3) CorrectionsBeingApplied / Correcting → drive btnPSSave.Enabled
    //      and the PS-state colour box.
    //   4) FeedbackColourLevel — apply or fade away.
    //   5) Run cmd-state machine.
    //
    // NereusSDR splits the UI updates out (Q_PROPERTY + signals) but the
    // info[] read + flag derivation + cmd-state machine port verbatim.

    // Step 2: HasInfoChanged check.  Per Thetis PSForm.cs:1086-1095, the
    // check compares _info vs _oldInfo BEFORE the GetInfo memcpy/GetPSInfo
    // overwrite.  Here we already have the new values in newInfo and the
    // previous in m_oldInfo, so the comparison is the same.
    // WDSP 2.10 info[5]/info[7] publish success/attempt counts together
    // after calcdone. The first report after invalidation is a baseline;
    // retained counters from a restored or previous session are not new data.
    const bool restorePending = m_pendingFileOperation
        && m_pendingFileOperation->kind == Ps3FileOperationKind::Restore;
    const bool freshSuccessfulCalibration = !restorePending
        && !m_summaryNeedsCalibrationBaseline
        && newInfo[5] > m_calCount.load() && newInfo[7] > m_calAttempts.load();
    // While restoration owns the native curves, continue withholding scalar
    // measurements and seed the baseline only after its completion.
    m_summaryNeedsCalibrationBaseline = restorePending;
    if (freshSuccessfulCalibration && m_tx) {
        m_tx->markPsCorrectionSummaryCalibrationValid();
    }

    const bool changed = hasInfoChanged(newInfo);

    // WD5Y overlay: a successful calibration increments info[5].  Advance
    // the bench auto-tuner from calibration wait to valid-sample collection
    // only on a fresh success, never on a stale info[14] left over from the
    // previous candidate.  The winner recalibration waits for its own fresh
    // success plus corrections applied (info[14] == 1) before completing.
    if (m_autoTunePhase == AutoTunePhase::AwaitingCalibration
        && newInfo[5] > m_autoTuneCalibrationBase) {
        onImd3AutoTuneCalibrationObserved();
    } else if (m_autoTunePhase == AutoTunePhase::RecalibratingWinner) {
        if (newInfo[5] > m_autoTuneCalibrationBase) {
            m_autoTuneWinnerFreshCalibration = true;
        }
        if (m_autoTuneWinnerFreshCalibration && newInfo[14] == 1) {
            completeImd3AutoTuneRecalibration();
        }
    }

    // BENCH DIAGNOSTIC (Phase 3M-4 Task 17): sample info[] every ~10 ticks
    // (~1 sec) so the bench can see whether calcc is progressing. The line
    // is written only when a value it reports differs from the last line
    // written, so an idle radio no longer puts the same line in the Core's
    // journal once a second. Logged on change only, the same shape as the
    // txLpf lines in P1RadioConnection::setTxFrequency and
    // P2RadioConnection::setTxFrequency: it marks the event rather than the
    // poll cadence. A calibration in progress still changes these values
    // every sample, so the bench sees it tick as before.
    if (++m_diagTick % 10 == 0) {
        // hwPeak + maxTX added 2026-08-01 (J.J. Boyd, KG4VCF). PureSignal
        // parks in LCOLLECT on a live HL2 with both PS streams measurably
        // hot, so the question is no longer whether samples arrive but
        // whether the binning can ever complete.
        //
        // LCOLLECT sorts by n = env * hw_scale * ints and needs all `ints`
        // bins filled (calcc.c:733-775); hw_scale is 1/hwPeak. These two
        // numbers decide it between them:
        //
        //   maxTX * (1/hwPeak) reaching ~1.0   the envelope spans the bins
        //   much below 1.0                     only the low bins ever fill,
        //                                      and full_ints resets every
        //                                      4 seconds forever
        //
        // hwPeak is read back from the engine rather than from m_hwPeak, so
        // a value that never reached WDSP shows up as the default instead of
        // as the number we believe we pushed.
        const double hwPeak = m_tx ? m_tx->getPSHWPeak() : -1.0;
        const double maxTx  = m_tx ? m_tx->getPSMaxTX()  : -1.0;
        const DiagLine line{newInfo[15], newInfo[14], newInfo[5], newInfo[4],
                            newInfo[13], hwPeak, maxTx,
                            m_mox && m_mox->isMox(), isAutoCalEnabled()};
        if (m_lastDiagLine != line) {
            m_lastDiagLine = line;
            qCInfo(lcDsp).nospace()
                << "PureSignal info[]: state=" << newInfo[15]
                << " corrApplied=" << newInfo[14]
                << " calCount=" << newInfo[5]
                << " feedbackLevel=" << newInfo[4]
                << " dogCount=" << newInfo[13]
                << " hwPeak=" << hwPeak
                << " maxTX=" << maxTx
                << " binReach=" << (hwPeak > 0.0 ? maxTx / hwPeak : -1.0)
                << " (mox=" << line.mox
                << " autoCal=" << line.autoCal << ")";
        }
    }

    // From Thetis PSForm.cs:1097-1098 CalibrationAttemptsChanged
    // [v2.10.3.13]:
    //   public static bool CalibrationAttemptsChanged
    //     { get { return _info[5] != _oldInfo[5]; } }
    // Compute BEFORE the trailing memcpy at the end of this function
    // overwrites m_oldInfo with newInfo for the next tick.
    const bool calAttemptsChanged = (newInfo[7] != m_oldInfo[7]);

    if (changed) {
        // Mirror the field assignments from PSForm.cs:561-573 [v2.10.3.13]:
        //   lblPSInfo0.Text = puresignal.Info[0].ToString();
        //   ...
        //   lblPSfb2.Text   = puresignal.FeedbackLevel.ToString();   // _info[4]
        //   lblPSInfo5.Text = puresignal.CalibrationCount.ToString(); // _info[5]
        //   lblPSInfo6.Text = puresignal.Info[6].ToString();
        //   lblPSInfo13.Text = puresignal.Info[13].ToString();
        //   lblPSInfo15.Text = puresignal.Info[15].ToString();
        //
        // The Q_PROPERTY mirrors track the four interesting indices:
        //   info[4]  = FeedbackLevel
        //   info[5]  = CalibrationCount
        //   info[14] = CorrectionsBeingApplied (== 1)
        //   info[15] = EngineState
        const int newFb = newInfo[4];
        const int newCal = newInfo[5];

        if (newFb != m_feedbackLevel.exchange(newFb)) {
            emit feedbackLevelChanged(newFb);
            // From Thetis PSForm.cs:1106-1108 Correcting [v2.10.3.13]:
            //   public static bool Correcting { get { return FeedbackLevel > 90; } }
            const bool newCorr = newFb > 90;
            if (newCorr != m_correcting.exchange(newCorr)) {
                emit correctingChanged(newCorr);
            }
            emit feedbackColourChanged(computeFeedbackColour(newFb));
        }
        if (newCal != m_calCount.exchange(newCal)) {
            emit calibrationCountChanged(newCal);
        }
        const int newAttempts = newInfo[7];
        if (newAttempts != m_calAttempts.exchange(newAttempts)) {
            emit calibrationAttemptsChanged(newAttempts);
        }
    }

    // Step 3: CorrectionsBeingApplied flag — info[14] == 1 per
    // PSForm.cs:1100-1102 [v2.10.3.13].  Drives the Save-button
    // gating + PS-state colour box.
    //
    // Codex Fix D: emit correctionsBeingAppliedChanged (NOT correctingChanged)
    // to keep this predicate distinct from Correcting (FeedbackLevel > 90).
    // The legacy code crossed wires here — Save button could enable from
    // feedback level alone, and the CO badge never reached the Yellow
    // "applied-but-not-correcting" state per PSForm.cs:574-593 [v2.10.3.13].
    const bool newCorrApplied = (newInfo[14] == 1);
    if (newCorrApplied != m_correctionsApplied.exchange(newCorrApplied)) {
        emit correctionsBeingAppliedChanged(newCorrApplied);
    }

    // Step 4: feedback-colour-fade is a UI concern — handled by Task 10
    // PsaIndicatorWidget + Task 8 PsForm.  The colour value itself is
    // available via feedbackColour() / feedbackColourChanged.

    // ── Phase 3M-4 bench-fix Round 2: consolidated PSInfo dispatch ────────
    //
    // From Thetis PSForm.cs:614-619 timer1code [v2.10.3.13]:
    //   if (_autocal_enabled)
    //   {
    //       if (puresignal.HasInfoChanged)
    //           console.InfoBarFeedbackLevel(
    //               puresignal.FeedbackLevel,
    //               puresignal.IsFeedbackLevelOK,
    //               puresignal.CorrectionsBeingApplied,
    //               puresignal.CalibrationAttemptsChanged,
    //               puresignal.FeedbackColourLevel);
    //   }
    // Fan-out goes through console.InfoBarFeedbackLevel → infoBar.PSInfo
    // (console.cs:2307-2313 [v2.10.3.13]).  In NereusSDR the equivalent is
    // PureSignal::psInfoChanged → PsaIndicatorWidget::psInfo.  Per
    // PSForm.cs:1113-1115 [v2.10.3.13]:
    //   public static bool IsFeedbackLevelOK
    //     { get { return FeedbackLevel <= 256; } }
    if (isAutoCalEnabled() && changed) {
        const int level = newInfo[4];
        const bool feedbackLevelOk = (level <= 256);
        emit psInfoChanged(level, feedbackLevelOk, newCorrApplied,
                           calAttemptsChanged, computeFeedbackColour(level));
    }

    // ── Phase 3M-4 Task 13: applet-driven derived signals ──────────────────
    // calStateChanged carries the raw EngineState (info[15]).  Emitted on
    // every transition so the PureSignalApplet Cal/Run LEDs flip state as
    // calcc walks LRESET → LWAIT → LSETUP → LCOLLECT → LCALC → LSTAYON.
    // correctionPeakChanged carries the calcc HW peak (TxChannel::getPSHWPeak)
    // when it differs by > 0.001 from the prior reading; bound to the
    // PureSignalApplet correction gauge.
    // feedbackActiveChanged fires when (correcting && MOX) flips; bound to
    // the PureSignalApplet Fbk LED.
    {
        const int engineStateNow = newInfo[15];
        if (engineStateNow != m_lastEngineState) {
            m_lastEngineState = engineStateNow;
            emit calStateChanged(engineStateNow);
        }

        const double newPeak = m_tx ? m_tx->getPSHWPeak() : 0.0;
        if (std::abs(newPeak - m_lastCorrectionPeak) > 0.001) {
            m_lastCorrectionPeak = newPeak;
            emit correctionPeakChanged(newPeak);
        }

        const bool moxNow = (m_mox && m_mox->isMox());
        const bool feedbackActive = m_correcting.load() && moxNow;
        if (feedbackActive != m_lastFeedbackActive) {
            m_lastFeedbackActive = feedbackActive;
            emit feedbackActiveChanged(feedbackActive);
        }
    }

    // Step 5: cmd-state machine.  From Thetis PSForm.cs:632-727
    // [v2.10.3.13].  Use m_oldInfo[15] for the comparison since the
    // Thetis switch reads puresignal.State (info[15]) AFTER GetInfo, so
    // it should look at the new value — capture into a local first.
    const int engineStateRaw = newInfo[15];

    // Phase 3M-4 bench-fix Round 2: processNewInfo is now publicly callable
    // for tests, so guard the cmd-state machine's unguarded m_tx->setPSControl
    // calls.  Production always reaches this through pollTimerTick which
    // checks m_tx; this guard covers tests that drive signal emit gates
    // with a null TxChannel.  Save the info[] snapshot first so the
    // next-tick HasInfoChanged comparison still sees the right oldInfo.
    if (!m_tx) {
        std::memcpy(m_oldInfo, newInfo, sizeof(m_oldInfo));
        std::memcpy(m_info, newInfo, sizeof(m_info));
        return;
    }

    // Thetis PSForm.cs v2.10.4 dev19 (Richard Samphire MW0LGE / Thetis
    // contributors) timer1code: solution-status warnings.  Bit 1 = probable
    // severe overdrive; stops Single/Auto calibration and disables Auto-Cal.
    // Bit 2 = top bucket out of reach; warning only, the operator can raise
    // drive.  Rising edges are deduplicated, except severe overdrive repeats
    // on each new calibration attempt.
    {
        const int solution = newInfo[6];
        const bool overdriveNow = (solution & 0x02) != 0;
        const bool overdriveWas = (m_lastSolutionStatus & 0x02) != 0;
        const bool topBucketNow = (solution & 0x04) != 0;
        const bool topBucketWas = (m_lastSolutionStatus & 0x04) != 0;
        if (overdriveNow && (!overdriveWas || calAttemptsChanged)) {
            emit feedbackError(QStringLiteral(
                "PureSignal: probable severe overdrive. Check drive level."));
            if (m_autoTunePhase != AutoTunePhase::Idle) {
                cancelImd3AutoTune(QStringLiteral(
                    "IMD3 auto-tune stopped: probable severe overdrive; baseline tuning restored."),
                    /*resumeCalibration=*/false);
                beginSettingsHydration();
                forceAutoCalDisable();
                endSettingsHydration();
                requestOperationalStop();
                m_cmdState = CommandState::TurnOff;
            } else if (m_cmdState == CommandState::SingleCalibrate
                       || m_cmdState == CommandState::AutoCalibrate) {
                m_singleCalON = false;
                m_autoON = false;
                beginSettingsHydration();
                forceAutoCalDisable();
                endSettingsHydration();
                requestOperationalStop();
                m_cmdState = CommandState::TurnOff;
            }
        } else if (topBucketNow && !topBucketWas) {
            emit feedbackError(QStringLiteral(
                "PureSignal cannot recalibrate. Raise the TX signal level to reach the top bucket."));
        }
        m_lastSolutionStatus = solution;
    }

    // Thetis PSForm.cs v2.10.4 dev19 (Richard Samphire MW0LGE / Thetis
    // contributors): a single calibration attempt is only accepted once WDSP
    // has actually started calculating (attempt changed or state LCALC).
    // This prevents a stale info[14] from completing it.
    if (m_cmdState == CommandState::SingleCalibrate
        && (calAttemptsChanged
            || engineStateRaw == static_cast<int>(EngineState::LCALC))) {
        m_singleAttempted = true;
    }

    if (!canActuate()
        && m_cmdState != CommandState::Off
        && m_cmdState != CommandState::TurnOff) {
        m_autoON = false;
        m_singleCalON = false;
        m_restoreON = false;
        m_OFF = true;
        requestNativeCorrectionStop();
        m_cmdState = CommandState::TurnOff;
    }
    if (m_OFF
        && m_cmdState != CommandState::Off
        && m_cmdState != CommandState::TurnOff) {
        m_cmdState = CommandState::TurnOff;
    }

    if (m_aaCancelPending) {
        if (m_OFF || !canActuate()) {
            m_aaCancelPending = false;
        } else if (m_mox && m_mox->isMox() && runCalibrationProcessing()
                   && controlSerial >= m_aaResetControlSerial
                   && engineStateRaw == static_cast<int>(EngineState::LRESET)) {
            m_aaCancelPending = false;
            m_aaLastSeenAttemptCount = m_calAttempts.load();
            // The operator may have changed Auto/Single during the drain.
            // Resume the current intent only after the old collection retires.
            m_tx->setPSControl(0, m_singleCalON ? 1 : 0,
                               m_autoON && isAutoCalEnabled() ? 1 : 0, 0);
        } else {
            std::memcpy(m_oldInfo, newInfo, sizeof(m_oldInfo));
            std::memcpy(m_info, newInfo, sizeof(m_info));
            return;
        }
    }

    switch (m_cmdState) {
    case CommandState::Off:
        // From Thetis PSForm.cs:634-650 [v2.10.3.13] case eCMDState.OFF:
        //   puresignal.SetPSControl(_txachannel, 1, 0, 0, 0);
        //   if (PSEnabled) PSEnabled = false;
        //   ...
        //   if (_restoreON)        _cmdstate = eCMDState.IntiateRestoredCorrection;
        //   else if (_autoON)      _cmdstate = eCMDState.TurnOnAutoCalibrate;
        //   else if (_singlecalON) _cmdstate = eCMDState.TurnOnSingleCalibrate;
        //   _OFF = false;
        // PSEnabled=false ports to PSForm.cs:235-263 [v2.10.3.13]:
        //   console.radio.GetDSPTX(0).PSRunCal = false;
        // which calls puresignal.SetPSRunCal(WDSP.id(thread, 0), false)
        // → calcc.c:891-898 SetPSRunCal sets runcal=0, gating pscc().
        m_tx->setPSControl(/*reset=*/1, /*mancal=*/0,
                           /*automode=*/0, /*turnon=*/0);
        if (m_OFF) {
            m_tx->setPSRunCal(1);
            m_cmdState = CommandState::TurnOff;
            break;
        }
        m_tx->setPSRunCal(runCalibrationProcessing() && canActuate() ? 1 : 0);
        // Codex Fix C — PSForm.cs:634 [v2.10.3.13]:
        //   if (PSEnabled) PSEnabled = false;
        // Fans out the radio/DDC OFF state to subscribers of psEnabledChanged.
        setPsEnabledWithFanOut(false);
        if (m_restoreON) {
            m_cmdState = CommandState::InitiateRestoredCorrection;
        } else if (m_autoON) {
            m_cmdState = CommandState::TurnOnAutoCalibrate;
        } else if (m_singleCalON) {
            m_cmdState = CommandState::TurnOnSingleCalibrate;
        }
        m_OFF = false;
        break;

    case CommandState::TurnOnAutoCalibrate:
        // From Thetis PSForm.cs:651-657 [v2.10.3.13]:
        //   puresignal.SetPSControl(_txachannel, 1, 0, 1, 0);
        //   if (!PSEnabled) PSEnabled = true;
        //   _cmdstate = eCMDState.AutoCalibrate;
        // PSEnabled=true ports to PSForm.cs:235-252 [v2.10.3.13]:
        //   console.radio.GetDSPTX(0).PSRunCal = true;
        // which sets calcc.runcal=1 — without it, pscc() returns
        // immediately and info[16] never updates (cor.cnt etc. stay 0).
        if (!runCalibrationProcessing()) {
            m_autoON = false;
            setPsEnabledWithFanOut(false);
            m_cmdState = CommandState::StayOn;
            break;
        }
        m_tx->setPSControl(/*reset=*/1, /*mancal=*/0,
                           /*automode=*/1, /*turnon=*/0);
        m_tx->setPSRunCal(1);
        // Codex Fix C — PSForm.cs:646 [v2.10.3.13]:
        //   if (!PSEnabled) PSEnabled = true;
        // Fans out the radio/DDC ON state to subscribers of psEnabledChanged
        // (UpdateDDCs / SetPureSignal / setPuresignalRun).
        setPsEnabledWithFanOut(true);
        m_cmdState = CommandState::AutoCalibrate;
        break;

    case CommandState::AutoCalibrate:
        // From Thetis PSForm.cs:658-666 [v2.10.3.13]:
        //   if (_OFF)              _cmdstate = eCMDState.TurnOFF;
        //   else if (_restoreON)   _cmdstate = eCMDState.IntiateRestoredCorrection;
        //   else if (_singlecalON) _cmdstate = eCMDState.TurnOnSingleCalibrate;
        if (m_OFF) {
            m_cmdState = CommandState::TurnOff;
        } else if (m_restoreON) {
            m_cmdState = CommandState::InitiateRestoredCorrection;
        } else if (m_singleCalON) {
            m_cmdState = CommandState::TurnOnSingleCalibrate;
        }
        break;

    case CommandState::TurnOnSingleCalibrate:
        // From Thetis PSForm.cs:658-665 [v2.10.3.13]:
        //   _autoON = false;
        //   _performing_single_cal = true;
        //   puresignal.SetPSControl(_txachannel, 1, 1, 0, 0);
        //   if (!PSEnabled) PSEnabled = true;
        //   _cmdstate = eCMDState.SingleCalibrate;
        // PSEnabled=true → calcc.runcal=1 (see Off-case comment above).
        if (!runCalibrationProcessing()) {
            m_singleCalON = false;
            m_performingSingleCal = false;
            setPsEnabledWithFanOut(false);
            m_cmdState = CommandState::StayOn;
            break;
        }
        m_autoON = false;
        // Codex Fix E — PSForm.cs:660 [v2.10.3.13]:
        //   _performing_single_cal = true;
        // Marks the entry into the retry-tracked window.  The flag is read
        // by the StayOn branch below to decide whether to re-arm m_singleCalON.
        // Auto-tune borrows this Single Cal path; it must not arm the
        // bad-feedback retry loop behind the sweep's back.
        m_performingSingleCal =
            m_autoTunePhase != AutoTunePhase::AwaitingCalibration
            && m_autoTunePhase != AutoTunePhase::RecalibratingWinner;
        m_singleAttempted = false;
        m_tx->setPSControl(/*reset=*/1, /*mancal=*/1,
                           /*automode=*/0, /*turnon=*/0);
        m_tx->setPSRunCal(1);
        // Codex Fix C — PSForm.cs:662 [v2.10.3.13]:
        //   if (!PSEnabled) PSEnabled = true;
        // Same radio/DDC fan-out as TurnOnAutoCalibrate; pre-fix Single Cal
        // never fired this branch because the wiring was bound only to
        // autoCalEnabledChanged.
        setPsEnabledWithFanOut(true);
        m_cmdState = CommandState::SingleCalibrate;
        break;

    case CommandState::SingleCalibrate:
        // From Thetis PSForm.cs:674-684 [v2.10.3.13]:
        //   _singlecalON = false;
        //   if (_OFF)              _cmdstate = eCMDState.TurnOFF;
        //   else if (_restoreON)   _cmdstate = eCMDState.IntiateRestoredCorrection;
        //   else if (_autoON)      _cmdstate = eCMDState.TurnOnAutoCalibrate;
        //   else if (puresignal.CorrectionsBeingApplied)
        //       _cmdstate = eCMDState.StayON;
        m_singleCalON = false;
        if (m_OFF) {
            m_cmdState = CommandState::TurnOff;
        } else if (m_restoreON) {
            m_cmdState = CommandState::InitiateRestoredCorrection;
        } else if (m_autoON) {
            m_cmdState = CommandState::TurnOnAutoCalibrate;
        } else {
            if (m_autoTunePhase != AutoTunePhase::Idle) {
                // WD5Y overlay: info[14] can still be 1 for a poll or two after
                // a new candidate reset was sent; treating that stale value as
                // success aborts the calibration and leaves the engine at state
                // 0/corrApplied 0.  While auto-tune is waiting for a fresh
                // calibration count, hold in SingleCalibrate instead.
                const bool autoTuneNeedsFreshCalibration =
                    (m_autoTunePhase == AutoTunePhase::AwaitingCalibration
                     && newInfo[5] <= m_autoTuneCalibrationBase)
                    || m_autoTunePhase == AutoTunePhase::RecalibratingWinner;
                if (newCorrApplied && !autoTuneNeedsFreshCalibration) {
                    m_cmdState = CommandState::StayOn;
                    emit calibrationComplete(true);
                }
            } else if (m_aaState == AutoAttenuateState::Monitor
                       && m_singleAttempted) {
                // From Thetis PSForm.cs v2.10.4 dev19 (Richard Samphire MW0LGE / Thetis contributors): wait for real attempt +
                // LSTAYON with correction applied; surface LRESET failure.
                if (newCorrApplied
                    && engineStateRaw == static_cast<int>(EngineState::LSTAYON)) {
                    m_cmdState = CommandState::StayOn;
                    if (m_demandAutoOn) {
                        m_demandCalibrationFailed = false;
                        m_performingSingleCal = false;
                        m_singleCalON = false;
                        m_performingSingleCalRetries = 0;
                        captureDemandTriggerSnapshot();
                        m_demandRefining = false;
                        if (shouldRefineDemandLowFeedback()
                            && m_demandRefinePasses
                                   < kDemandLowFeedbackRefineMaxPasses) {
                            ++m_demandRefinePasses;
                            m_demandRefining = true;
                            m_singleCalON = true;
                            m_performingSingleCal = true;
                            qCInfo(lcDsp).nospace()
                                << "PureSignal demand: refining low feedback "
                                << m_feedbackLevel.load() << " (pass "
                                << m_demandRefinePasses << "/"
                                << kDemandLowFeedbackRefineMaxPasses
                                << ", TX ATT "
                                << (m_stepAtt ? m_stepAtt->attOnTxValue() : 0)
                                << " dB)";
                        }
                    }
                    emit calibrationComplete(true);
                } else if (engineStateRaw == static_cast<int>(EngineState::LRESET)) {
                    m_singleAttempted = false;
                    emit feedbackError(QStringLiteral("PureSignal: calibration failed."));
                    emit calibrationComplete(false);
                    if (m_demandAutoOn) {
                        m_demandCalibrationFailed = true;
                        m_demandRefining = false;
                        m_demandRefinePasses = 0;
                        m_performingSingleCal = false;
                        m_singleCalON = false;
                        m_performingSingleCalRetries = 0;
                        captureDemandTriggerSnapshot();
                        m_cmdState = CommandState::StayOn;
                    } else {
                        beginSettingsHydration();
                        forceAutoCalDisable();
                        endSettingsHydration();
                        requestOperationalStop();
                        m_cmdState = CommandState::TurnOff;
                    }
                }
            }
        }
        break;

    case CommandState::StayOn: {
        // From Thetis PSForm.cs:677-700 [v2.10.3.13]:
        //   case eCMDState.StayON://5:     // Stay-ON
        //       if (PSEnabled) PSEnabled = false;
        //       btnPSCalibrate.BackColor = SystemColors.Control;
        //       if (_OFF)              _cmdstate = eCMDState.TurnOFF;
        //       else if (_restoreON)   _cmdstate = eCMDState.IntiateRestoredCorrection;
        //       else if (_autoON)      _cmdstate = eCMDState.TurnOnAutoCalibrate;
        //       else if (_singlecalON) _cmdstate = eCMDState.TurnOnSingleCalibrate;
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
        // WD5Y overlay: keep the PureSignal feedback pipeline alive while
        // Auto-Attenuate owns (or is about to claim) a reset/ATT transaction.
        // Single-Cal and demand-mode calibration land in StayOn on the same
        // poll that exposes a fresh calibration attempt to timer2.  WDSP's
        // pscc() only consumes SetPSControl(reset=1) while runcal is set and
        // the host PsccPump is active; parking PS here stranded the reset at
        // LSTAYON forever (TX ATT stuck at 31, retained raw feedback 1).
        const bool autoAttPending =
            m_aaState != AutoAttenuateState::Monitor || m_aaCancelPending;
        const bool autoAttFreshAttempt =
            m_enabled && m_mox && m_mox->isMox() && autoAttenuate()
            && runCalibrationProcessing() && canActuate() && !m_OFF
            && (m_calAttempts.load() != m_aaLastSeenAttemptCount);
        if (!autoAttPending && !autoAttFreshAttempt) {
            // PSEnabled=false → calcc.runcal=0.  Calibration is converged;
            // corrections continue to be applied passively to TX without
            // further pscc() processing.
            m_tx->setPSRunCal(0);
            // Codex Fix C — PSForm.cs:678 [v2.10.3.13]:
            //   if (PSEnabled) PSEnabled = false;
            // Calibration converged: drop the radio-side fan-out (corrections
            // continue passively).  Subscribers (UpdateDDCs / SetPureSignal)
            // see the radio leave puresignal_run mode.
            setPsEnabledWithFanOut(false);
        }
        if (m_OFF) {
            m_cmdState = CommandState::TurnOff;
        } else if (m_restoreON) {
            m_cmdState = CommandState::InitiateRestoredCorrection;
        } else if (m_autoON) {
            m_cmdState = CommandState::TurnOnAutoCalibrate;
        } else if (m_singleCalON) {
            m_cmdState = CommandState::TurnOnSingleCalibrate;
        } else if (m_performingSingleCal) {
            // Codex Fix E — PSForm.cs:688-699 [v2.10.3.13]:
            //   else if (_performing_single_cal)
            //   {
            //       // fix for when we were performing a single cal, but needed to change attenuation
            //       _performing_single_cal = false;
            //       if (!puresignal.IsFeedbackLevelOKRange && _performing_single_cal_retries < 5)
            //       {
            //           _performing_single_cal_retries++;
            //           _singlecalON = true;
            //       }
            //       else
            //           _performing_single_cal_retries = 0;
            //   }
            // Typical trigger: AutoAttenuate adjusted ATT mid-cal, calcc
            // resets, single-cal re-issued.  After 5 retries with FB still
            // outside (128, 181] we give up and reset the counter so the
            // next user-triggered single-cal starts fresh.
            //
            // fix for when we were performing a single cal, but needed to change attenuation [original from PSForm.cs:690]
            m_performingSingleCal = false;
            if (!isFeedbackLevelOKRange() && m_performingSingleCalRetries < 5) {
                m_performingSingleCalRetries++;
                m_singleCalON = true;
            } else {
                m_performingSingleCalRetries = 0;
            }
        }
        break;
    }

    case CommandState::TurnOff:
        // From Thetis PSForm.cs:701-720 [v2.10.3.13]:
        //   if(!_autocal_enabled) _autoON = false; // only want to turn this off if autocal is off MW0LGE_21k9rc4
        //   puresignal.SetPSControl(_txachannel, 1, 0, 0, 0);
        //   if (!PSEnabled) PSEnabled = true;
        //   _OFF = false;
        //   if (_restoreON)        _cmdstate = eCMDState.IntiateRestoredCorrection;
        //   else if (_autoON)      _cmdstate = eCMDState.TurnOnAutoCalibrate;
        //   else if (_singlecalON) _cmdstate = eCMDState.TurnOnSingleCalibrate;
        //   else if (!puresignal.CorrectionsBeingApplied
        //            && puresignal.State == puresignal.EngineState.LRESET)
        //       _cmdstate = eCMDState.OFF;
        if (!isAutoCalEnabled()) {
            m_autoON = false;  // MW0LGE_21k9rc4 — only want to turn this off if autocal is off  [original inline comment from PSForm.cs:703]
        }
        // The stop was requested exactly once by the public Off/retirement
        // path (or the permission-loss guard) before entering this state.
        // Reissuing active END on every poll could restart its ramp.
        setPsEnabledWithFanOut(false);
        m_OFF = false;
        if (m_restoreON) {
            m_cmdState = CommandState::InitiateRestoredCorrection;
        } else if (m_autoON) {
            m_cmdState = CommandState::TurnOnAutoCalibrate;
        } else if (m_singleCalON) {
            m_cmdState = CommandState::TurnOnSingleCalibrate;
        } else {
            const auto correction = m_tx->psCorrectionState();
#ifdef NEREUS_BUILD_TESTS
            const auto acknowledgedCorrection = m_correctionStateForTest
                ? m_correctionStateForTest : correction;
#else
            const auto& acknowledgedCorrection = correction;
#endif
            const bool correctionStopped = acknowledgedCorrection
                && !acknowledgedCorrection->run && !acknowledgedCorrection->busy;
            if (!newCorrApplied
                && engineStateRaw == static_cast<int>(EngineState::LRESET)
                && correctionStopped) {
                m_tx->setPSRunCal(
                    runCalibrationProcessing() && canActuate() ? 1 : 0);
                setPsEnabledWithFanOut(false);
                m_cmdState = CommandState::Off;
                if (!m_enabled) m_pollTimer.stop();
            }
        }
        break;

    case CommandState::InitiateRestoredCorrection:
        // From Thetis PSForm.cs:721-728 [v2.10.3.13]:
        //   _autoON = false;
        //   puresignal.SetPSControl(_txachannel, 0, 0, 0, 1);
        //   if (!PSEnabled) PSEnabled = true;
        //   _restoreON = false;
        //   if (puresignal.State == puresignal.EngineState.LSTAYON)
        //       _cmdstate = eCMDState.StayON;
        m_autoON = false;
        m_tx->setPSControl(/*reset=*/0, /*mancal=*/0,
                           /*automode=*/0, /*turnon=*/1);
        m_tx->setPSRunCal(runCalibrationProcessing() ? 1 : 0);
        // Codex Fix C — PSForm.cs:720 [v2.10.3.13]:
        //   if (!PSEnabled) PSEnabled = true;
        // Native restore has already installed and started IQC. Retained
        // correction application does not need feedback collection, so the
        // persisted RunCal pause remains authoritative.
        setPsEnabledWithFanOut(false);
        m_restoreON = false;
        if (engineStateRaw == static_cast<int>(EngineState::LSTAYON)) {
            m_cmdState = CommandState::StayOn;
        }
        break;
    }

    // Save current → old for next tick.  Mirrors GetInfo's memcpy at
    // PSForm.cs:1079-1081 [v2.10.3.13].
    // WD5Y overlay: a new applied calibration begins a fresh best-IMD3
    // evaluation window, scoped to the current band / TX ATT / xPA condition.
    if (m_settings && m_settings->keepBestImd3Correction()) {
        // Preserve the last seen WDSP calibration count across a condition
        // refresh: clearing on a band/ATT/xPA change reseeds the tracker from
        // m_calCount, which already holds this tick's newInfo[5].
        const int previouslyObservedCalCount = m_bestCorrectionObservedCalCount;
        refreshBestCorrectionCondition();
        if (newInfo[5] != previouslyObservedCalCount) {
            m_bestCorrectionObservedCalCount = newInfo[5];
            if (newInfo[14] == 1 && newInfo[6] == 0
                && m_autoTunePhase == AutoTunePhase::Idle
                && !(m_settings->imd3AutoTuneEnabled() && m_autoTuneArmed)) {
                beginBestCorrectionEvaluation();
            }
        }
    } else {
        m_bestCorrectionObservedCalCount = newInfo[5];
    }
    std::memcpy(m_oldInfo, newInfo, sizeof(m_oldInfo));
    std::memcpy(m_info, newInfo, sizeof(m_info));
    pollDemandCalibrationTriggers();
}

// ── Auto-attention tick (timer2code port) ─────────────────────────────────

void PureSignal::autoAttentionTick()
{
    // From Thetis PSForm.cs:729-790 timer2code [v2.10.3.13].  Three-state
    // machine: Monitor → SetNewValues → RestoreOperation → Monitor.  Only
    // active when PS is enabled, _autoattenuate is true, and MOX is on.
    // Inline tags in the source range preserved verbatim per CLAUDE.md
    // "Inline comment preservation":
    //   //MW0LGE  [original inline comment from PSForm.cs:738]
    //   //[2.10.3.12]MW0LGE  [original inline comment from PSForm.cs:754]
    if (!m_enabled) {
        return;
    }

    if (m_aaCancelPending) {
        return;
    }

    if (m_aaState != AutoAttenuateState::Monitor
        && (!m_mox || !m_mox->isMox() || !autoAttenuate()
            || !runCalibrationProcessing() || !canActuate() || m_OFF
            || (m_saveAutoOn && m_cmdState != CommandState::AutoCalibrate)
            || (m_saveSingleCalOn && m_cmdState != CommandState::SingleCalibrate))) {
        cancelAutoAttenuation();
        return;
    }

    switch (m_aaState) {
    case AutoAttenuateState::Monitor: {
        // From Thetis PSForm.cs:733-762 [v2.10.3.13]:
        //   if (_autoattenuate && puresignal.CalibrationAttemptsChanged
        //       && puresignal.NeedToRecalibrate(console.SetupForm.ATTOnTX))
        //   {
        //       if (!console.ATTOnTX) AutoAttenuate = true; //MW0LGE
        //       _autoAttenuateState = eAAState.SetNewValues;
        //       double ddB;
        //       if (puresignal.IsFeedbackLevelOK) {
        //           ddB = 20.0 * Math.Log10((double)puresignal.FeedbackLevel / 152.293);
        //           ...
        //       } else ddB = 31.1;
        //       _deltadB = (int)Math.Round(ddB, MidpointRounding.AwayFromZero); //[2.10.3.12]MW0LGE use rounding, to fix Banker's rounding issue
        //       _save_autoON = (_cmdstate == eCMDState.AutoCalibrate) ? 1 : 0;
        //       _save_singlecalON = (_cmdstate == eCMDState.SingleCalibrate) ? 1 : 0;
        //       puresignal.SetPSControl(_txachannel, 1, 0, 0, 0);
        //   }
        // Inline tags preserved verbatim per CLAUDE.md "Inline comment
        // preservation":
        //   //MW0LGE  [original inline comment from PSForm.cs:738]
        //   //[2.10.3.12]MW0LGE  [original inline comment from PSForm.cs:754]

        // We don't yet have the calibration-attempts-changed flag (it's
        // derived from info[5] != oldInfo[5]; pollTimerTick already
        // tracks calCount changes via emit calibrationCountChanged).
        // Re-derive here by checking that the call count differs from
        // our auto-attention scratch storage.  Cheaper than a separate
        // dirty bit.
        if (!m_stepAtt) {
            return;
        }
        if (!m_mox || !m_mox->isMox()) {
            return;
        }
        // Phase 3M-4 Task 17 fix: honour the m_autoAttenuate flag per
        // Thetis PSForm.cs:735 [v2.10.3.13] (`if (_autoattenuate && ...)`).
        // The earlier port omitted this check — auto-att fired even when
        // the user unchecked the AutoAttenuate box in PsForm Advanced.
        if (!autoAttenuate()) {
            return;
        }
        // Phase 3M-4 Task 17 fix: gate on CalibrationAttemptsChanged per
        // Thetis PSForm.cs:735 [v2.10.3.13] — auto-att fires once per
        // calcc cycle, not on every 100 ms timer tick.  Without this,
        // multiple ticks per cycle compute fresh deltaDb on stale
        // transient fbLevel readings (e.g. fbLevel=1 right after an
        // ATT bump but before pscc resyncs), causing ATT to oscillate
        // 0↔31 instead of converging to mid-band [128, 181].  Bench
        // evidence: ATT toggled 0↔31 every ~0.3-1 s at calCount=180
        // with fbLevel stuck at 20 — exactly the over-correction
        // pattern this guard prevents.
        const int curAttemptCount = m_calAttempts.load();
        if (curAttemptCount == m_aaLastSeenAttemptCount) {
            return;
        }
        m_aaLastSeenAttemptCount = curAttemptCount;

        // Vendored PS3 calcc.c:1257,1274-1280 increments attempts before
        // extrapolation. An RX-builder failure exits before updating info[4],
        // so that attempt cannot authorize an ATT step on retained feedback.
        if (m_info[0] != 0) {
            return;
        }
        // Thetis PSForm.cs v2.10.4 dev19 (Richard Samphire MW0LGE / Thetis contributors) Monitor gates: never auto-step while
        // a solution-status failure is present, when no feedback is available,
        // or after five single-calibration retries.
        if (m_info[6] != 0) {
            return;
        }
        if (m_feedbackLevel.load() <= 0) {
            return;
        }
        if (m_cmdState == CommandState::SingleCalibrate
            && m_performingSingleCalRetries >= 5) {
            return;
        }

        const int currentAttOnTx = m_stepAtt->attOnTxValue();
        const int fbLevel = m_feedbackLevel.load();
        // From Thetis PSForm.cs:1109-1112 NeedToRecalibrate [v2.10.3.13]:
        //   return (FeedbackLevel > 181 || (FeedbackLevel <= 128 && nCurrentATTonTX > 0));
        //
        // Phase 3M-4 mi0bot audit: HL2 has its own NeedToRecalibrate_HL2
        // variant at mi0bot PSForm.cs:1142-1144 [v2.10.3.13-beta2]:
        //   return (FeedbackLevel > 181 || (FeedbackLevel <= 128 && nCurrentATTonTX > -28));
        //   // MI0BOT: Needed seperate function for HL2 as ...
        //
        // The two predicates differ only in the lower-bound: standard boards
        // use `> 0` (the floor of their 0..31 ATT range), HL2 uses `> -28`
        // (the floor of its signed -28..+31 range).  StepAttenuatorController
        // exposes the per-board floor via minAttenuation() — which already
        // returns 0 for legacy boards and -28 for HL2 (set in
        // BoardCapsTable's attenuator min).  So the unified predicate
        // `currentAttOnTx > minAttenuation()` is the byte-for-byte port of
        // both Thetis branches without an explicit board check.
        const int minAtt = m_stepAtt->minAttenuation();
        // WD5Y overlay: scale the recalibration window by the effective
        // feedback target (offset 0 -> exact stock 181/128 thresholds).
        const double targetScale = feedbackThresholdScale();
        const bool needRecal = (fbLevel > 181.0 * targetScale)
            || (fbLevel <= 128.0 * targetScale && currentAttOnTx > minAtt);
        if (!needRecal) {
            return;
        }
        qCInfo(lcDsp).nospace()
            << "PureSignal: AutoAtt fbLevel=" << fbLevel
            << " currentAttOnTx=" << currentAttOnTx
            << " → SetNewValues";

        // From Thetis PSForm.cs:738 [v2.10.3.13]:
        //   if (!console.ATTOnTX) AutoAttenuate = true; //MW0LGE
        // The AutoAttenuate setter (PSForm.cs:295-314 [v2.10.3.13]) chains:
        //   _autoattenuate = value;
        //   if (_autoattenuate) console.ATTOnTX = _autoattenuate;
        // i.e. setting AutoAttenuate=true when console.ATTOnTX is false
        // force-enables the ATT-on-TX master toggle.
        //
        // Mapping in NereusSDR:
        //   console.ATTOnTX  ≡  m_stepAtt->attOnTxEnabled()
        //   AutoAttenuate=true setter side-effect on console.ATTOnTX
        //                    ≡  m_stepAtt->setAttOnTxEnabled(true)
        //
        // _autoattenuate is already true at this point (we passed the
        // m_autoAttenuate guard above), so the only setter side-effect
        // we need to mirror is the master-toggle force-enable.
        //
        // Inline tag preserved verbatim per CLAUDE.md "Inline comment
        // preservation":
        //   //MW0LGE  [original inline comment from PSForm.cs:738]
        if (!m_stepAtt->attOnTxEnabled()) {
            m_stepAtt->setAttOnTxEnabled(true); //MW0LGE
        }

        m_aaState = AutoAttenuateState::SetNewValues;

        // From Thetis PSForm.cs:743-754 [v2.10.3.13] (legacy, non-HL2):
        //   if (puresignal.IsFeedbackLevelOK)  (FeedbackLevel <= 256)
        //       ddB = 20.0 * Math.Log10((double)puresignal.FeedbackLevel / 152.293);
        //   else
        //       ddB = 31.1;
        // Constants 152.293 + 31.1 are calcc-derived calibration anchors —
        // preserve verbatim per CLAUDE.md "Constants and Magic Numbers".
        //
        // PR #212 codex-fix B: mi0bot PSForm.cs:744-769 [v2.10.3.13-beta2]
        // splits the four clamp/fallback lines on HL2:
        //   if (HPSDRModel.HERMESLITE != HardwareSpecific.Model)
        //   {
        //       if (Double.IsNaN(ddB)) ddB = 31.1;
        //       if (ddB < -100.0) ddB = -100.0;
        //       if (ddB > +100.0) ddB = +100.0;
        //   }
        //   else
        //   {
        //       if (Double.IsNaN(ddB)) ddB = 10.0;  // MI0BOT: Handle the Not A Number situation
        //       if (ddB < -100.0) ddB = -10.0;      // MI0BOT: Handle - infinity
        //       if (ddB > +100.0) ddB = 10.0;       // MI0BOT: Handle + infinity
        //   }
        //   ...
        //   else  // !IsFeedbackLevelOK
        //   {
        //       if (HPSDRModel.HERMESLITE == HardwareSpecific.Model)
        //           ddB = 10.0;
        //       else
        //           ddB = 31.1;
        //   }
        //
        // The HL2 ATT range is signed [-28, +31] vs legacy unsigned [0, 31].
        // A transient bad feedback reading on HL2 with the legacy ±100 clamp
        // would slam ATT to the -28 floor instead of a -10 dB nudge.  The
        // HL2 clamps keep deltaDb in a much tighter envelope so each cycle
        // converges instead of flapping floor-to-ceiling.
        //
        // Inline tags preserved verbatim per CLAUDE.md "Inline comment
        // preservation":
        //   //[2.10.3.12]MW0LGE  [original from PSForm.cs:754]
        //   //MI0BOT             [originals from mi0bot PSForm.cs:758-760, 766]
        const bool isHl2 = (m_caps.board == HPSDRHW::HermesLite
                            || m_caps.board == HPSDRHW::HermesLiteRxOnly);
        const double targetFeedback = feedbackTargetLevel();
        double ddB;
        if (fbLevel <= 256) {
            // Thetis casts the int through double directly:
            //   ddB = 20.0 * Math.Log10((double)FeedbackLevel / 152.293);
            // C# Math.Log10(0.0) returns -Infinity; C++ std::log10(0.0)
            // likewise returns -infinity per IEEE 754.  The downstream
            // `if (ddB < -100.0)` clamp is the actual sentinel-handler for
            // that path — it's what fires the per-board fallback (-100 vs
            // -10).  We must NOT clamp safeFb up to 1 here: that would
            // mask the -inf path and prevent the HL2 -10 clamp from ever
            // firing on real fbLevel=0 readings (a documented HL2 mode
            // when calcc is mid-dropout).
            ddB = 20.0 * std::log10(static_cast<double>(fbLevel) / targetFeedback);
            if (!isHl2) {
                if (std::isnan(ddB)) {
                    ddB = 31.1;
                }
                if (ddB < -100.0) ddB = -100.0;
                if (ddB > +100.0) ddB = +100.0;
            } else {
                if (std::isnan(ddB)) ddB = 10.0;  // MI0BOT: Handle the Not A Number situation
                if (ddB < -100.0)    ddB = -10.0; // MI0BOT: Handle - infinity
                if (ddB > +100.0)    ddB = 10.0;  // MI0BOT: Handle + infinity
            }
        } else {
            // !IsFeedbackLevelOK (FeedbackLevel > 256) — mi0bot
            // PSForm.cs:765-768 [v2.10.3.13-beta2]:
            //   if (HPSDRModel.HERMESLITE == HardwareSpecific.Model)
            //       ddB = 10.0;
            //   else
            //       ddB = 31.1;
            ddB = isHl2 ? 10.0 : 31.1;
        }
        // From Thetis PSForm.cs:756 [v2.10.3.13] —
        //   _deltadB = (int)Math.Round(ddB, MidpointRounding.AwayFromZero);
        //   //[2.10.3.12]MW0LGE use rounding, to fix Banker's rounding issue
        // C++ std::lround is round-half-away-from-zero by default.
        m_deltaDb = static_cast<int>(std::lround(ddB));

        // From Thetis PSForm.cs:758-759 [v2.10.3.13]:
        //   _save_autoON = (_cmdstate == eCMDState.AutoCalibrate) ? 1 : 0;
        //   _save_singlecalON = (_cmdstate == eCMDState.SingleCalibrate) ? 1 : 0;
        m_saveAutoOn = (m_cmdState == CommandState::AutoCalibrate) ? 1 : 0;
        m_saveSingleCalOn = (m_cmdState == CommandState::SingleCalibrate) ? 1 : 0;

        // From Thetis PSForm.cs:761 [v2.10.3.13] — reset everything.
        if (m_tx) {
            m_aaResetControlSerial = m_tx->setPSControl(
                /*reset=*/1, /*mancal=*/0, /*automode=*/0, /*turnon=*/0);
        }
        break;
    }

    case AutoAttenuateState::SetNewValues: {
        // PS3 LCALC observes reset only after calcdone, publishing the old
        // collection's info[0..7] first (vendored calcc.c:2264-2279).
        // A 200 ms reset pulse can expire during its multi-second calculation.
        // Wait for a valid snapshot taken after our reset reached the TX lane,
        // with LRESET acknowledged, before changing the radio attenuation.
        if (!m_tx || m_aaResetControlSerial == 0
            || m_infoControlSerial < m_aaResetControlSerial
            || m_info[15] != static_cast<int>(EngineState::LRESET)) {
            break;
        }
        m_aaLastSeenAttemptCount = m_calAttempts.load();
        // From Thetis PSForm.cs:763-778 [v2.10.3.13]:
        //   _autoAttenuateState = eAAState.RestoreOperation;
        //   int newAtten;
        //   int oldAtten = console.SetupForm.ATTOnTX;
        //   if ((oldAtten + _deltadB) > 0)
        //       newAtten = oldAtten + _deltadB;
        //   else
        //       newAtten = 0;
        //   if (oldAtten != newAtten) {
        //       console.SetupForm.ATTOnTX = newAtten;
        //       if (m_bQuckAttenuate) Thread.Sleep(100);
        //   }
        //
        // Phase 3M-4 mi0bot audit: HL2 has a different clamp at
        // mi0bot PSForm.cs:786-790 [v2.10.3.13-beta2]:
        //   if (HPSDRModel.HERMESLITE == HardwareSpecific.Model)
        //   {
        //       newAtten = oldAtten + _deltadB;
        //       //MI0BOT: HL2 can handle negative up to -28, just let it be
        //       //handled in ATTOnTx section
        //   }
        //   else
        //   {
        //       if ((oldAtten + _deltadB) > 0)
        //           newAtten = oldAtten + _deltadB;
        //       else
        //           newAtten = 0;
        //   }
        //
        // The two branches differ only in the lower bound: standard boards
        // clamp to 0 (their ATT floor), HL2 lets values pass through to its
        // [-28, +31] range.  StepAttenuatorController exposes the per-board
        // floor via minAttenuation() — 0 for legacy boards, -28 for HL2.
        // So the unified clamp `max(oldAtten + deltaDb, minAttenuation())`
        // is the byte-for-byte port of both Thetis branches.  HL2's
        // SetupForm.ATTOnTX setter (m_stepAtt->setAttOnTxValue downstream)
        // does its own additional clamp at the [m_minAttDb, 31] range —
        // matching Thetis's "just let it be handled in ATTOnTx section"
        // comment.
        m_aaState = AutoAttenuateState::RestoreOperation;
        if (!m_stepAtt) {
            break;
        }
        const int oldAtten = m_stepAtt->attOnTxValue();
        const int minAtt   = m_stepAtt->minAttenuation();
        int newAtten;
        if ((oldAtten + m_deltaDb) > minAtt) {
            newAtten = oldAtten + m_deltaDb;
        } else {
            newAtten = minAtt; //MI0BOT HL2: handled by setAttOnTxValue clamp
        }
        if (oldAtten != newAtten) {
            qCInfo(lcDsp).nospace()
                << "PureSignal: AutoAtt setAttOnTx " << oldAtten
                << " → " << newAtten << " dB (deltaDb=" << m_deltaDb << ")";
            m_stepAtt->setAttOnTxValue(newAtten);
            // From Thetis PSForm.cs v2.10.4 dev19 (Richard Samphire MW0LGE / Thetis contributors): give the new attenuation
            // command 100 ms to reach the radio before restarting calibration.
            m_aaSettleTimer.restart();
#ifdef NEREUS_BUILD_TESTS
            m_aaSettleExpiredForTest = false;
#endif
        }
        break;
    }

    case AutoAttenuateState::RestoreOperation: {
        // From Thetis PSForm.cs v2.10.4 dev19 (Richard Samphire MW0LGE / Thetis contributors): wait 100 ms after changing
        // ATTOnTX before restarting the calibration state machine.
#ifdef NEREUS_BUILD_TESTS
        const bool settleExpired = m_aaSettleExpiredForTest
            || !m_aaSettleTimer.isValid() || m_aaSettleTimer.elapsed() >= 100;
#else
        const bool settleExpired = !m_aaSettleTimer.isValid()
            || m_aaSettleTimer.elapsed() >= 100;
#endif
        if (!settleExpired) {
            break;
        }
        m_aaSettleTimer.invalidate();
#ifdef NEREUS_BUILD_TESTS
        m_aaSettleExpiredForTest = false;
#endif
        // From Thetis PSForm.cs:779-790 [v2.10.3.13]:
        //   _autoAttenuateState = eAAState.Monitor;
        //   puresignal.SetPSControl(_txachannel, 0, _save_singlecalON, _save_autoON, 0);
        m_aaState = AutoAttenuateState::Monitor;
        m_aaLastSeenAttemptCount = m_calAttempts.load();
        m_singleAttempted = false;
        if (m_saveSingleCalOn != 0) {
            m_performingSingleCalRetries++;
        }
        if (m_tx) {
            m_tx->setPSControl(/*reset=*/0,
                               /*mancal=*/m_saveSingleCalOn,
                               /*automode=*/m_saveAutoOn,
                               /*turnon=*/0);
        }
        break;
    }
    }
}

// ===========================================================================
// WD5Y overlay addition: optional manual/auto IMD3 auto-tuning (bench
// two-tone only).  Manual (imd3AutoTuneEnabled == false) is the safe default.
// ===========================================================================
//
// Auto mode is an explicit operator choice and is gated on local actuation,
// an active two-tone test, MOX, working calibration processing and valid
// IMD3 measurement frames.  It never runs during an ordinary QSO, from a
// remote window, or while PureSignal is disabled.  The sweep is bounded:
// baseline plus single-variable WDSP 2.2.0 tuning candidates are calibrated
// and scored by averaged worst IMD3 (higher dBc is better).  Cancellation or
// failure restores the baseline tuning controls; completion applies the
// winning candidate (or baseline when no candidate clears the small
// improvement margin) and re-triggers calibration.  The operator's Auto-Cal
// preference is never modified by the tuner.

void PureSignal::setImd3AutoTuneLocalGate(OperationalPredicate predicate)
{
    m_imd3AutoTuneLocalGate = std::move(predicate);
}

bool PureSignal::isImd3AutoTuneRunning() const noexcept
{
    return m_autoTunePhase != AutoTunePhase::Idle;
}

QString PureSignal::imd3AutoTuneCandidateName() const
{
    if (m_autoTuneIndex < 0 || m_autoTuneIndex >= m_autoTuneCandidateNames.size()) {
        return {};
    }
    return m_autoTuneCandidateNames.at(m_autoTuneIndex);
}

void PureSignal::buildImd3AutoTuneCandidates()
{
    m_autoTuneCandidateNames = QStringList{
        QStringLiteral("Baseline"),
        QStringLiteral("TINT 8x512"),
        QStringLiteral("TINT 4x1024"),
        QStringLiteral("STBL off"),
        QStringLiteral("Pin off"),
        QStringLiteral("Outlier off"),
        QStringLiteral("Outlier sigma 5"),
        QStringLiteral("EQ off"),
        QStringLiteral("DCB on"),
        QStringLiteral("EMA alpha 0.50"),
        QStringLiteral("Pin alpha 0.20"),
    };
}

qint64 PureSignal::imd3AutoTuneNowMs() const
{
#ifdef NEREUS_BUILD_TESTS
    if (m_autoTuneTestNowMs) {
        return *m_autoTuneTestNowMs;
    }
#endif
    return QDateTime::currentMSecsSinceEpoch();
}

void PureSignal::setImd3AutoTuneStatus(const QString& status)
{
    if (status == m_autoTuneStatus) {
        return;
    }
    m_autoTuneStatus = status;
    emit imd3AutoTuneStateChanged();
}

bool PureSignal::imd3AutoTuneGatesOk(QString* reason) const
{
    const auto reject = [reason](const QString& message) {
        if (reason) {
            *reason = message;
        }
        return false;
    };
    if (!m_settings || !m_settings->imd3AutoTuneEnabled()) {
        return reject(QStringLiteral("auto-tune is turned off"));
    }
    if (!m_operationalSettingsApplied) {
        return reject(QStringLiteral("PureSignal settings are not applied"));
    }
    if (m_imd3AutoTuneLocalGate && !m_imd3AutoTuneLocalGate()) {
        return reject(QStringLiteral("auto-tune is local-station only"));
    }
    if (!canActuate()) {
        return reject(QStringLiteral("transmit is not permitted"));
    }
    if (!m_tx) {
        return reject(QStringLiteral("no transmit channel"));
    }
    if (!runCalibrationProcessing()) {
        return reject(QStringLiteral("calibration processing is off"));
    }
    bool twoToneActive = false;
    bool mox = false;
#ifdef NEREUS_BUILD_TESTS
    if (m_autoTuneTestTwoToneActive) {
        twoToneActive = *m_autoTuneTestTwoToneActive;
    } else
#endif
    {
        twoToneActive = m_twoTone && m_twoTone->isActive();
    }
#ifdef NEREUS_BUILD_TESTS
    if (m_autoTuneTestMox) {
        mox = *m_autoTuneTestMox;
    } else
#endif
    {
        mox = (m_mox && m_mox->isMox()) || m_lastMox;
    }
    if (!twoToneActive) {
        return reject(QStringLiteral("two-tone test is not active"));
    }
    if (!mox) {
        return reject(QStringLiteral("MOX is not keyed"));
    }
    if (reason) {
        reason->clear();
    }
    return true;
}

void PureSignal::startImd3AutoTune()
{
    if (!m_settings) {
        return;
    }
    qCInfo(lcDsp).nospace()
        << "PureSignal: IMD3 auto-tune starting; consuming one-shot arm.";
    // WD5Y overlay: a one-shot sweep must be observable even if the operator
    // left the IMD3 measurements/overlay button off.  Turn it on for the bench
    // (and leave it on afterwards so the final measurement/result can be read).
    ensureImd3MeasurementsShownForAutoTune();
    // Keep the checkbox true during the sweep and snapshot every accepted
    // value so cancel/failure can restore the operator's tuning exactly.
    m_autoTuneBaseline = m_settings->values();
    buildImd3AutoTuneCandidates();
    m_autoTuneIndex = 0;
    m_autoTuneBestIndex = -1;
    m_autoTuneBaselineAvg = 0.0;
    m_autoTuneBestAvg = 0.0;
    m_autoTuneSampleSum = 0.0;
    m_autoTuneSampleCount = 0;
    m_autoTuneSettleRemaining = kImd3AutoTuneSettleFrames;
    m_autoTuneCollectStartedMs = 0;
    m_autoTuneArmed = false;  // one sweep per explicit arming / two-tone test
    m_autoTuneWinnerFreshCalibration = false;
    m_autoTuneAdjustedSettings.clear();
    m_autoTunePhase = AutoTunePhase::AwaitingCalibration;
    QString reason;
    if (!applyImd3AutoTuneCandidate(0, &reason)) {
        failImd3AutoTune(QStringLiteral("IMD3 auto-tune could not start: %1; baseline tuning restored.")
                             .arg(reason));
        return;
    }
    emit imd3AutoTuneStateChanged();
}

bool PureSignal::applyImd3AutoTuneCandidate(int index, QString* reason)
{
    const auto reject = [reason](const QString& message) {
        if (reason) {
            *reason = message;
        }
        return false;
    };
    if (!m_settings) {
        return reject(QStringLiteral("no PureSignal settings"));
    }
    if (index < 0 || index >= kImd3AutoTuneCandidateCount) {
        return reject(QStringLiteral("invalid candidate index"));
    }
    const PureSignalSettingsValues values =
        imd3AutoTuneCandidateValues(m_autoTuneBaseline, index);
    if (!m_settings->apply(values)) {
        return reject(QStringLiteral("the tuning candidate was rejected"));
    }
    m_autoTuneIndex = index;
    m_autoTunePhase = AutoTunePhase::AwaitingCalibration;
    m_autoTuneCalibrationBase = m_calCount.load();
    m_autoTuneCandidateStartedMs = imd3AutoTuneNowMs();
    m_autoTuneCollectStartedMs = 0;
    m_autoTuneSampleSum = 0.0;
    m_autoTuneSampleCount = 0;
    m_autoTuneSettleRemaining = kImd3AutoTuneSettleFrames;
    if (!triggerImd3AutoTuneCalibration(reason)) {
        return false;
    }
    setImd3AutoTuneStatus(
        QStringLiteral("IMD3 auto-tune: calibrating %1 (%2/%3)...")
            .arg(imd3AutoTuneCandidateName())
            .arg(index + 1)
            .arg(kImd3AutoTuneCandidateCount));
    return true;
}

bool PureSignal::triggerImd3AutoTuneCalibration(QString* reason)
{
    const auto reject = [reason](const QString& message) {
        if (reason) {
            *reason = message;
        }
        return false;
    };
    if (!m_tx) {
        return reject(QStringLiteral("no transmit channel"));
    }
    if (!canActuate()) {
        return reject(QStringLiteral("transmit is not permitted"));
    }
    if (!runCalibrationProcessing()) {
        return reject(QStringLiteral("calibration processing is off"));
    }
    // Single-cal request shaped like singleCalibrate() but deliberately does
    // not touch the persisted Auto-Cal preference: the tuner only borrows
    // one calibration cycle per candidate.
    cancelAutoAttenuation();
    retirePendingRestoreOperation();
    m_autoON = false;
    m_OFF = false;
    m_singleCalON = true;
    m_performingSingleCal = false;
    m_performingSingleCalRetries = 0;
    // Drive the command state machine straight to TurnOnSingleCalibrate so
    // every candidate receives a fresh SetPSControl(1,1,0,0), even when a
    // previous candidate left it in SingleCalibrate/StayOn.
    m_cmdState = CommandState::TurnOnSingleCalibrate;
    m_tx->setPSControl(/*reset=*/1, /*mancal=*/0,
                       /*automode=*/0, /*turnon=*/0);
    emit calibrationStarted();
    return true;
}

void PureSignal::onImd3AutoTuneCalibrationObserved()
{
    if (m_autoTunePhase != AutoTunePhase::AwaitingCalibration) {
        return;
    }
    m_autoTunePhase = AutoTunePhase::Collecting;
    m_autoTuneCollectStartedMs = imd3AutoTuneNowMs();
    m_autoTuneSampleSum = 0.0;
    m_autoTuneSampleCount = 0;
    m_autoTuneSettleRemaining = kImd3AutoTuneSettleFrames;
    setImd3AutoTuneStatus(
        QStringLiteral("IMD3 auto-tune: measuring %1 (%2/%3), collecting %4 samples...")
            .arg(imd3AutoTuneCandidateName())
            .arg(m_autoTuneIndex + 1)
            .arg(kImd3AutoTuneCandidateCount)
            .arg(kImd3AutoTuneSamples));
}

void PureSignal::onImd3AutoTuneCandidateComplete(double averageImd3Dbc)
{
    if (!m_settings || m_autoTunePhase != AutoTunePhase::Collecting) {
        return;
    }
    if (m_autoTuneIndex == 0) {
        m_autoTuneBaselineAvg = averageImd3Dbc;
        m_autoTuneBestIndex = 0;
        m_autoTuneBestAvg = averageImd3Dbc;
    } else if (m_autoTuneBestIndex < 0 || averageImd3Dbc > m_autoTuneBestAvg) {
        m_autoTuneBestIndex = m_autoTuneIndex;
        m_autoTuneBestAvg = averageImd3Dbc;
    }
    const int next = m_autoTuneIndex + 1;
    if (next < kImd3AutoTuneCandidateCount) {
        QString reason;
        if (!applyImd3AutoTuneCandidate(next, &reason)) {
            failImd3AutoTune(
                QStringLiteral("IMD3 auto-tune could not apply the next candidate: %1; baseline tuning restored.")
                    .arg(reason));
        }
        return;
    }

    // All candidates measured.  Prefer baseline unless a variant clears the
    // small improvement margin; ties and noise stay on the safe settings.
    int winner = m_autoTuneBestIndex >= 0 ? m_autoTuneBestIndex : 0;
    if (winner != 0
        && m_autoTuneBestAvg <= m_autoTuneBaselineAvg + kImd3AutoTuneImprovementMarginDb) {
        winner = 0;
    }
    const QString winnerName =
        (winner >= 0 && winner < m_autoTuneCandidateNames.size())
            ? m_autoTuneCandidateNames.at(winner) : QStringLiteral("Baseline");
    const double reportedBest = winner == 0 ? m_autoTuneBaselineAvg : m_autoTuneBestAvg;

    const PureSignalSettingsValues winnerValues =
        imd3AutoTuneCandidateValues(m_autoTuneBaseline, winner);
    if (!m_settings->apply(winnerValues)) {
        failImd3AutoTune(QStringLiteral(
            "IMD3 auto-tune could not apply the winning candidate; baseline tuning restored."));
        return;
    }
    m_autoTuneIndex = winner;
    m_autoTuneBestAvg = reportedBest;
    m_autoTunePhase = AutoTunePhase::RecalibratingWinner;
    m_autoTuneArmed = false;
    m_autoTuneWinnerFreshCalibration = false;
    m_autoTuneCalibrationBase = m_calCount.load();
    m_autoTuneCandidateStartedMs = imd3AutoTuneNowMs();
    m_autoTuneAdjustedSettings.clear();
    QString reason;
    if (!triggerImd3AutoTuneCalibration(&reason)) {
        failImd3AutoTune(
            QStringLiteral("IMD3 auto-tune could not start the winner recalibration (%1); baseline tuning restored.")
                .arg(reason));
        return;
    }
    // The sweep is not complete until this fresh winner recalibration lands:
    // the old candidate's correction must not be mistaken for completion.
    setImd3AutoTuneStatus(
        QStringLiteral("IMD3 auto-tune: sweep finished; winner %1, best IMD3 %2 dBc (baseline %3 dBc). Recalibrating winner, keep MOX keyed...")
            .arg(winnerName)
            .arg(reportedBest, 0, 'f', 2)
            .arg(m_autoTuneBaselineAvg, 0, 'f', 2));
    emit imd3AutoTuneStateChanged();
}

void PureSignal::completeImd3AutoTuneRecalibration()
{
    if (!m_settings || m_autoTunePhase != AutoTunePhase::RecalibratingWinner) {
        return;
    }
    m_autoTunePhase = AutoTunePhase::Idle;
    m_autoTuneArmed = false;
    m_autoTuneWinnerFreshCalibration = false;
    updateImd3AutoTuneAdjustedSettings();
    // WD5Y overlay: one-shot checkbox.  Complete first, then clear the
    // persisted preference so the next two-tone test stays Manual until the
    // operator explicitly checks Auto-tune again.
    const bool autoUnchecked = disarmImd3AutoTuneAfterSweep();
    const QString oneShotNote = autoUnchecked
        ? QStringLiteral("Auto-tune unchecked for Manual operation. Check it again to run another sweep.")
        : QStringLiteral("Auto-tune preference could not be cleared; uncheck it before the next sweep.");

    const QString winnerName =
        (m_autoTuneIndex >= 0 && m_autoTuneIndex < m_autoTuneCandidateNames.size())
            ? m_autoTuneCandidateNames.at(m_autoTuneIndex)
            : QStringLiteral("Baseline");
    const double reportedBest =
        m_autoTuneIndex == 0 ? m_autoTuneBaselineAvg : m_autoTuneBestAvg;
    QStringList labels;
    for (const QString& field : std::as_const(m_autoTuneAdjustedSettings)) {
        labels.append(imd3AutoTuneSettingLabel(field));
    }
    const QString summary = labels.isEmpty()
        ? QStringLiteral("Baseline retained; no tuning items changed.")
        : QStringLiteral("Adjusted: %1.").arg(labels.join(QStringLiteral(", ")));
    setImd3AutoTuneStatus(
        QStringLiteral("IMD3 auto-tune complete: %1, best IMD3 %2 dBc (baseline %3 dBc). %4 Tuning applied and saved automatically for this radio; %5")
            .arg(winnerName)
            .arg(reportedBest, 0, 'f', 2)
            .arg(m_autoTuneBaselineAvg, 0, 'f', 2)
            .arg(summary)
            .arg(oneShotNote));
    qCInfo(lcDsp).nospace()
        << "PureSignal: IMD3 auto-tune complete: winner=" << winnerName
        << " best=" << reportedBest
        << " baseline=" << m_autoTuneBaselineAvg
        << " adjusted=" << m_autoTuneAdjustedSettings.join(QLatin1Char(','));

    // Hand the engine back to the operator's calibration mode instead of
    // leaving it parked in the borrowed Single Cal command state.
    if (isAutoCalEnabled() && runCalibrationProcessing()) {
        startAutomaticCalibration();
    } else if (!isAutoCalEnabled()) {
        m_autoON = false;
        m_singleCalON = false;
        m_OFF = false;
        m_performingSingleCal = false;
        m_performingSingleCalRetries = 0;
        m_cmdState = CommandState::StayOn;
    }
    emit imd3AutoTuneStateChanged();
}

void PureSignal::updateImd3AutoTuneAdjustedSettings()
{
    m_autoTuneAdjustedSettings.clear();
    if (!m_settings) {
        return;
    }
    const PureSignalSettingsValues current = m_settings->values();
    const PureSignalSettingsValues& base = m_autoTuneBaseline;
    if (current.stabilize != base.stabilize)
        m_autoTuneAdjustedSettings.append(QStringLiteral("stabilize"));
    if (current.emaAlpha != base.emaAlpha)
        m_autoTuneAdjustedSettings.append(QStringLiteral("emaAlpha"));
    if (current.pinEnabled != base.pinEnabled)
        m_autoTuneAdjustedSettings.append(QStringLiteral("pinEnabled"));
    if (current.pinAlpha != base.pinAlpha)
        m_autoTuneAdjustedSettings.append(QStringLiteral("pinAlpha"));
    if (current.tintIndex != base.tintIndex)
        m_autoTuneAdjustedSettings.append(QStringLiteral("tintIndex"));
    if (current.outlierEnabled != base.outlierEnabled)
        m_autoTuneAdjustedSettings.append(QStringLiteral("outlierEnabled"));
    if (current.outlierSigma != base.outlierSigma)
        m_autoTuneAdjustedSettings.append(QStringLiteral("outlierSigma"));
    if (current.eqEnabled != base.eqEnabled)
        m_autoTuneAdjustedSettings.append(QStringLiteral("eqEnabled"));
    if (current.dcbEnabled != base.dcbEnabled)
        m_autoTuneAdjustedSettings.append(QStringLiteral("dcbEnabled"));
    if (current.dcbCap != base.dcbCap)
        m_autoTuneAdjustedSettings.append(QStringLiteral("dcbCap"));
}

QString PureSignal::imd3AutoTuneSettingLabel(const QString& propertyName)
{
    if (propertyName == QStringLiteral("stabilize"))
        return QStringLiteral("STBL (curve smoothing)");
    if (propertyName == QStringLiteral("emaAlpha"))
        return QStringLiteral("EMA alpha");
    if (propertyName == QStringLiteral("pinEnabled"))
        return QStringLiteral("Pin zero-drive start");
    if (propertyName == QStringLiteral("pinAlpha"))
        return QStringLiteral("Pin alpha");
    if (propertyName == QStringLiteral("tintIndex"))
        return QStringLiteral("TINT fit resolution");
    if (propertyName == QStringLiteral("outlierEnabled"))
        return QStringLiteral("Outlier rejection");
    if (propertyName == QStringLiteral("outlierSigma"))
        return QStringLiteral("Outlier sigma");
    if (propertyName == QStringLiteral("eqEnabled"))
        return QStringLiteral("EQ density");
    if (propertyName == QStringLiteral("dcbEnabled"))
        return QStringLiteral("DCB low-level anchor");
    if (propertyName == QStringLiteral("dcbCap"))
        return QStringLiteral("DCB cap");
    return propertyName;
}

void PureSignal::clearImd3AutoTuneAdjustedSettings()
{
    if (m_autoTuneAdjustedSettings.isEmpty()) {
        return;
    }
    m_autoTuneAdjustedSettings.clear();
    if (m_autoTunePhase == AutoTunePhase::Idle) {
        setImd3AutoTuneStatus(
            m_settings && m_settings->imd3AutoTuneEnabled()
                ? QStringLiteral("IMD3 auto-tune: tuning reset; Auto armed for the next local two-tone bench test.")
                : QStringLiteral("IMD3 auto-tune: tuning reset; Manual (safe default)."));
    }
    emit imd3AutoTuneStateChanged();
}

void PureSignal::resumeCalibrationAfterImd3AutoTune()
{
    m_autoTuneWinnerFreshCalibration = false;
    m_performingSingleCal = false;
    m_performingSingleCalRetries = 0;
    if (!m_tx || !runCalibrationProcessing() || !canActuate()) {
        m_autoON = false;
        m_singleCalON = false;
        return;
    }
    if (isAutoCalEnabled()) {
        // Normal PS-A on setup: return to the automatic calibration loop.
        startAutomaticCalibration();
        return;
    }
    // Manual PS-A off: arm a fresh Single Cal of the restored baseline so
    // the engine cannot be left uncorrected in a borrowed command state.
    m_autoON = false;
    m_OFF = false;
    m_singleCalON = true;
    m_performingSingleCal = false;
    m_performingSingleCalRetries = 0;
    m_cmdState = CommandState::TurnOnSingleCalibrate;
    m_tx->setPSControl(/*reset=*/1, /*mancal=*/0,
                       /*automode=*/0, /*turnon=*/0);
    emit calibrationStarted();
}

void PureSignal::restoreImd3AutoTuneBaseline()
{
    if (!m_settings) {
        return;
    }
    // Restore only the tuning variables the sweep can change.  Non-tuning
    // settings (including Auto-Cal and the operator's Auto-tune checkbox)
    // stay at their current accepted values.
    PureSignalSettingsValues values = m_settings->values();
    values.stabilize = m_autoTuneBaseline.stabilize;
    values.emaAlpha = m_autoTuneBaseline.emaAlpha;
    values.pinEnabled = m_autoTuneBaseline.pinEnabled;
    values.pinAlpha = m_autoTuneBaseline.pinAlpha;
    values.tintIndex = m_autoTuneBaseline.tintIndex;
    values.outlierEnabled = m_autoTuneBaseline.outlierEnabled;
    values.outlierSigma = m_autoTuneBaseline.outlierSigma;
    values.eqEnabled = m_autoTuneBaseline.eqEnabled;
    values.dcbEnabled = m_autoTuneBaseline.dcbEnabled;
    values.dcbCap = m_autoTuneBaseline.dcbCap;
    m_settings->apply(values);
}

bool PureSignal::disarmImd3AutoTuneAfterSweep()
{
    m_autoTuneArmed = false;
    if (!m_settings || !m_settings->imd3AutoTuneEnabled()) {
        return false;
    }
    PureSignalSettingsValues values = m_settings->values();
    values.imd3AutoTuneEnabled = false;
    m_autoTuneAutoDisarming = true;
    const bool applied = m_settings->apply(values);
    m_autoTuneAutoDisarming = false;
    if (!applied) {
        qCWarning(lcDsp)
            << "PureSignal: IMD3 auto-tune could not clear its persisted "
               "Auto-tune preference.";
    }
    return applied;
}

void PureSignal::ensureImd3MeasurementsShownForAutoTune()
{
    if (!m_show2Tone) {
        setShow2ToneMeasurements(true);
    }
}

void PureSignal::failImd3AutoTune(const QString& reason)
{
    if (m_autoTunePhase == AutoTunePhase::Idle) {
        return;
    }
    restoreImd3AutoTuneBaseline();
    m_autoTuneAdjustedSettings.clear();
    m_autoTunePhase = AutoTunePhase::Idle;
    m_autoTuneArmed = false;
    m_autoTuneWinnerFreshCalibration = false;
    m_autoTuneSampleSum = 0.0;
    m_autoTuneSampleCount = 0;
    m_autoTuneSettleRemaining = 0;
    const bool autoUnchecked = disarmImd3AutoTuneAfterSweep();
    QString message = reason;
    if (autoUnchecked) {
        if (!message.endsWith(QLatin1Char('.'))) message += QLatin1Char('.');
        message += QStringLiteral(" Auto-tune unchecked; check again to retry.");
    }
    setImd3AutoTuneStatus(message);
    qCInfo(lcDsp).nospace() << "PureSignal: IMD3 auto-tune failed: " << message;
    resumeCalibrationAfterImd3AutoTune();
    emit imd3AutoTuneStateChanged();
}

void PureSignal::cancelImd3AutoTune(const QString& reason, bool resumeCalibration)
{
    if (m_autoTunePhase == AutoTunePhase::Idle) {
        return;
    }
    restoreImd3AutoTuneBaseline();
    m_autoTuneAdjustedSettings.clear();
    m_autoTunePhase = AutoTunePhase::Idle;
    m_autoTuneArmed = false;
    m_autoTuneWinnerFreshCalibration = false;
    m_autoTuneSampleSum = 0.0;
    m_autoTuneSampleCount = 0;
    m_autoTuneSettleRemaining = 0;
    const bool autoUnchecked = disarmImd3AutoTuneAfterSweep();
    QString message = reason.isEmpty()
        ? QStringLiteral("IMD3 auto-tune canceled; baseline tuning restored.")
        : reason;
    if (autoUnchecked) {
        if (!message.endsWith(QLatin1Char('.'))) message += QLatin1Char('.');
        message += QStringLiteral(" Auto-tune unchecked for Manual operation.");
    }
    setImd3AutoTuneStatus(message);
    if (resumeCalibration && m_enabled) {
        resumeCalibrationAfterImd3AutoTune();
    }
    emit imd3AutoTuneStateChanged();
}

void PureSignal::onImd3AutoTunePreferenceChanged(bool enabled)
{
    if (!enabled && m_autoTuneAutoDisarming) {
        // Internal one-shot uncheck: the sweep result owns the final status.
        m_autoTuneArmed = false;
        qCInfo(lcDsp) << "PureSignal: IMD3 auto-tune preference cleared for one-shot completion.";
        return;
    }
    if (enabled) {
        if (m_autoTunePhase != AutoTunePhase::Idle) {
            // A sweep is already running; never re-arm a second one from a
            // redundant setting notification.
            m_autoTuneArmed = false;
            return;
        }
        m_autoTuneArmed = true;
        qCInfo(lcDsp) << "PureSignal: IMD3 auto-tune explicitly armed by operator check.";
        bool twoToneActive = false;
#ifdef NEREUS_BUILD_TESTS
        if (m_autoTuneTestTwoToneActive) {
            twoToneActive = *m_autoTuneTestTwoToneActive;
        } else
#endif
        {
            twoToneActive = m_twoTone && m_twoTone->isActive();
        }
        if (twoToneActive) {
            // Arming during an active local bench test must enable the IMD3
            // presentation before the first valid frame can start the sweep.
            ensureImd3MeasurementsShownForAutoTune();
        }
        if (m_autoTunePhase == AutoTunePhase::Idle) {
            setImd3AutoTuneStatus(QStringLiteral(
                "IMD3 auto-tune: Auto armed for one sweep; starts with a local two-tone test, MOX and a valid IMD3 reading; unchecks when done."));
        }
        return;
    }
    m_autoTuneArmed = false;
    if (m_autoTunePhase != AutoTunePhase::Idle) {
        cancelImd3AutoTune(QStringLiteral(
            "IMD3 auto-tune turned off (Manual); baseline tuning restored."));
    } else {
        setImd3AutoTuneStatus(QStringLiteral("IMD3 auto-tune: Manual (safe default)."));
    }
}

void PureSignal::onTwoToneActiveChangedForAutoTune(bool active)
{
    if (!active) {
        const bool wasRunning = m_autoTunePhase != AutoTunePhase::Idle;
        if (wasRunning) {
            cancelImd3AutoTune(QStringLiteral(
                "Two-tone test ended; auto-tune canceled and baseline tuning restored."));
        }
        if (!m_settings || !m_settings->imd3AutoTuneEnabled()) {
            m_autoTuneArmed = false;
            // One-shot completion/failure/cancellation owns its outcome
            // status; do not overwrite it with a generic Manual note.
            if (!wasRunning && m_autoTuneAdjustedSettings.isEmpty()
                && m_autoTuneStatus.isEmpty()) {
                setImd3AutoTuneStatus(QStringLiteral("IMD3 auto-tune: Manual (safe default)."));
            }
        } else if (m_autoTunePhase == AutoTunePhase::Idle && m_autoTuneArmed) {
            // An explicit pending operator check stays armed for the next
            // two-tone test.  Never recreate the arm token here: a completed
            // one-shot sweep must stay finished even if the preference is
            // still true for any reason.
            if (m_autoTuneAdjustedSettings.isEmpty()) {
                setImd3AutoTuneStatus(QStringLiteral(
                    "IMD3 auto-tune: Auto armed for one sweep; starts with a local two-tone test, MOX and a valid IMD3 reading; unchecks when done."));
            }
        }
        return;
    }
    // A fresh two-tone test starts a sweep only when an explicit operator
    // check left the one-shot arm token set and the preference is still on.
    if (m_settings && m_settings->imd3AutoTuneEnabled()
        && m_autoTuneArmed
        && m_autoTunePhase == AutoTunePhase::Idle) {
        qCInfo(lcDsp) << "PureSignal: IMD3 auto-tune armed for local two-tone test.";
        // Enable the IMD3 measurement presentation before frames are needed
        // so a forgotten IMD3 button cannot leave the sweep waiting forever.
        ensureImd3MeasurementsShownForAutoTune();
        setImd3AutoTuneStatus(QStringLiteral(
            "IMD3 auto-tune: Auto armed for one sweep; waiting for MOX and a valid IMD3 reading; unchecks when done."));
    } else if (!m_settings || !m_settings->imd3AutoTuneEnabled()) {
        m_autoTuneArmed = false;
    }
}

bool PureSignal::bestCorrectionEnabled() const noexcept
{
    return m_settings && m_settings->keepBestImd3Correction();
}

bool PureSignal::bestCorrectionConditionMatches() const noexcept
{
    if (!m_bestCorrectionConditionValid) return false;
    const int band = m_stepAtt ? static_cast<int>(m_stepAtt->txBand()) : 0;
    const int att = m_stepAtt ? m_stepAtt->operatorAttOnTxValue() : 0;
    return band == m_bestCorrectionBand
        && att == m_bestCorrectionAtt
        && m_externalPaEnabled == m_bestCorrectionExternalPa;
}

bool PureSignal::bestCorrectionGatesOk() const
{
    if (!bestCorrectionEnabled() || !m_tx || !m_operationalSettingsApplied
        || !m_enabled || !canActuate() || !runCalibrationProcessing()) {
        return false;
    }
    if (m_imd3AutoTuneLocalGate && !m_imd3AutoTuneLocalGate()) {
        return false;
    }
    if (m_autoTunePhase != AutoTunePhase::Idle
        || (m_settings && m_settings->imd3AutoTuneEnabled() && m_autoTuneArmed)) {
        return false;
    }
    if (!m_correctionsApplied.load() || m_calCount.load() <= 0) {
        return false;
    }
    if (m_info[0] != 0 || m_info[6] != 0) {
        return false;
    }
    const int fb = m_feedbackLevel.load();
    if (fb <= 0 || fb > 256) {
        return false;
    }
    if (m_aaState != AutoAttenuateState::Monitor || m_aaCancelPending) {
        return false;
    }
    if (m_pendingFileOperation) {
        return false;
    }
    // WD5Y overlay: the PS-A-off / Single-Cal safety gate temporarily stores
    // 31 dB in the TX slot.  Do not compare or restore best corrections under
    // that forced value; it is not the operator's configured condition.
    if (m_stepAtt && m_stepAtt->isForced31TxAttActive()) {
        return false;
    }
    bool twoToneActive = false;
    bool mox = false;
#ifdef NEREUS_BUILD_TESTS
    if (m_autoTuneTestTwoToneActive) {
        twoToneActive = *m_autoTuneTestTwoToneActive;
    } else
#endif
    {
        twoToneActive = m_twoTone && m_twoTone->isActive();
    }
#ifdef NEREUS_BUILD_TESTS
    if (m_autoTuneTestMox) {
        mox = *m_autoTuneTestMox;
    } else
#endif
    {
        mox = m_mox && m_mox->isMox();
    }
    return twoToneActive && mox;
}

void PureSignal::setBestCorrectionStatus(const QString& status)
{
    if (m_bestCorrectionStatus == status) return;
    m_bestCorrectionStatus = status;
    emit bestCorrectionStatusChanged(m_bestCorrectionStatus);
}

void PureSignal::resetBestCorrectionTracking(bool clearNative, const QString& status)
{
    if (clearNative && m_bestCorrectionHaveBest) {
        clearBestCorrectionSnapshot();
    }
    m_bestCorrectionHaveBest = false;
    m_bestCorrectionConditionValid = false;
    m_bestCorrectionExternalPa = false;
    m_bestCorrectionBand = 0;
    m_bestCorrectionAtt = 0;
    m_bestCorrectionObservedCalCount = m_calCount.load();
    m_bestCorrectionSampleCount = 0;
    m_bestCorrectionSettleRemaining = 0;
    m_bestCorrectionEvaluationPending = false;
    m_bestCorrectionScoreDb = 0.0;
    m_bestCorrectionSampleSum = 0.0;
    if (!status.isEmpty()) {
        setBestCorrectionStatus(status);
    }
}

void PureSignal::refreshBestCorrectionCondition()
{
    if (!bestCorrectionEnabled()) return;
    const int band = m_stepAtt ? static_cast<int>(m_stepAtt->txBand()) : 0;
    const int att = m_stepAtt ? m_stepAtt->operatorAttOnTxValue() : 0;
    if (!m_bestCorrectionConditionValid) {
        m_bestCorrectionBand = band;
        m_bestCorrectionAtt = att;
        m_bestCorrectionExternalPa = m_externalPaEnabled;
        m_bestCorrectionConditionValid = true;
        return;
    }
    if (band == m_bestCorrectionBand && att == m_bestCorrectionAtt
        && m_externalPaEnabled == m_bestCorrectionExternalPa) {
        return;
    }
    const bool hadTracking = m_bestCorrectionHaveBest
        || m_bestCorrectionEvaluationPending;
    resetBestCorrectionTracking(
        m_bestCorrectionHaveBest,
        hadTracking
            ? QStringLiteral("Best correction cleared: band / TX ATT / xPA condition changed.")
            : QString());
    m_bestCorrectionBand = band;
    m_bestCorrectionAtt = att;
    m_bestCorrectionExternalPa = m_externalPaEnabled;
    m_bestCorrectionConditionValid = true;
    if (hadTracking) {
        qCInfo(lcDsp).nospace()
            << "PureSignal best correction: cleared on condition change band="
            << band << " txAtt=" << att << " xpa=" << m_externalPaEnabled;
    }
}

void PureSignal::beginBestCorrectionEvaluation()
{
    if (!bestCorrectionEnabled()) return;
    refreshBestCorrectionCondition();
    m_bestCorrectionEvaluationPending = true;
    m_bestCorrectionSampleSum = 0.0;
    m_bestCorrectionSampleCount = 0;
    m_bestCorrectionSettleRemaining = kBestCorrectionSettleFrames;
}

bool PureSignal::captureBestCorrectionSnapshot()
{
#ifdef NEREUS_BUILD_TESTS
    if (m_bestCaptureForTest) {
        return m_bestCaptureForTest();
    }
#endif
    return m_tx && m_tx->capturePsBestCorrectionSnapshot();
}

bool PureSignal::restoreBestCorrectionSnapshot()
{
#ifdef NEREUS_BUILD_TESTS
    if (m_bestRestoreForTest) {
        return m_bestRestoreForTest();
    }
#endif
    return m_tx && m_tx->restorePsBestCorrectionSnapshot();
}

void PureSignal::clearBestCorrectionSnapshot()
{
#ifdef NEREUS_BUILD_TESTS
    if (m_bestClearForTest) {
        m_bestClearForTest();
        return;
    }
#endif
    if (m_tx) {
        m_tx->clearPsBestCorrectionSnapshot();
    }
}

void PureSignal::trackBestCorrectionMeasurement(bool valid, double worstImd3Dbc)
{
    if (!bestCorrectionEnabled() || m_autoTunePhase != AutoTunePhase::Idle) {
        return;
    }
    if (m_settings && m_settings->imd3AutoTuneEnabled() && m_autoTuneArmed) {
        return;
    }
    refreshBestCorrectionCondition();
    if (!m_bestCorrectionEvaluationPending) {
        return;
    }
    if (!valid || !std::isfinite(worstImd3Dbc)) {
        return;
    }
    if (!bestCorrectionGatesOk()) {
        return;
    }
    if (m_bestCorrectionSettleRemaining > 0) {
        --m_bestCorrectionSettleRemaining;
        return;
    }
    m_bestCorrectionSampleSum += worstImd3Dbc;
    ++m_bestCorrectionSampleCount;
    if (m_bestCorrectionSampleCount < kBestCorrectionSampleCount) {
        return;
    }
    const double average =
        m_bestCorrectionSampleSum / static_cast<double>(m_bestCorrectionSampleCount);
    m_bestCorrectionEvaluationPending = false;
    m_bestCorrectionSampleSum = 0.0;
    m_bestCorrectionSampleCount = 0;
    handleBestCorrectionScore(average);
}

void PureSignal::handleBestCorrectionScore(double scoreDb)
{
    if (!std::isfinite(scoreDb) || !bestCorrectionGatesOk()
        || !bestCorrectionConditionMatches()) {
        return;
    }
    const QString condition = QStringLiteral("band %1, TX ATT %2 dB, xPA %3")
        .arg(m_bestCorrectionBand)
        .arg(m_bestCorrectionAtt)
        .arg(m_bestCorrectionExternalPa ? QStringLiteral("on")
                                        : QStringLiteral("off"));
    if (!m_bestCorrectionHaveBest) {
        if (!captureBestCorrectionSnapshot()) {
            setBestCorrectionStatus(QStringLiteral(
                "Best correction could not be stored (native snapshot unavailable)."));
            return;
        }
        m_bestCorrectionHaveBest = true;
        m_bestCorrectionScoreDb = scoreDb;
        const QString status = QStringLiteral(
            "Best correction kept: -%1 dBc (%2).")
            .arg(scoreDb, 0, 'f', 1).arg(condition);
        setBestCorrectionStatus(status);
        qCInfo(lcDsp).nospace()
            << "PureSignal best correction: stored -" << QString::number(scoreDb, 'f', 1)
            << " dBc (" << condition << ")";
        return;
    }
    if (scoreDb > m_bestCorrectionScoreDb + kBestCorrectionImproveMarginDb) {
        if (!captureBestCorrectionSnapshot()) {
            setBestCorrectionStatus(QStringLiteral(
                "New best correction could not be stored (native snapshot unavailable)."));
            return;
        }
        const double oldScore = m_bestCorrectionScoreDb;
        m_bestCorrectionScoreDb = scoreDb;
        const QString status = QStringLiteral(
            "Best correction updated: -%1 dBc (was -%2 dBc; %3).")
            .arg(scoreDb, 0, 'f', 1).arg(oldScore, 0, 'f', 1).arg(condition);
        setBestCorrectionStatus(status);
        qCInfo(lcDsp).nospace()
            << "PureSignal best correction: updated -" << QString::number(scoreDb, 'f', 1)
            << " dBc (was -" << QString::number(oldScore, 'f', 1)
            << " dBc, " << condition << ")";
        return;
    }
    if (scoreDb < m_bestCorrectionScoreDb - kBestCorrectionRegressMarginDb) {
        if (!restoreBestCorrectionSnapshot()) {
            setBestCorrectionStatus(QStringLiteral(
                "Worse calibration measured -%1 dBc but the best correction could not be restored.")
                .arg(scoreDb, 0, 'f', 1));
            return;
        }
        m_bestCorrectionEvaluationPending = false;
        m_bestCorrectionSampleCount = 0;
        m_bestCorrectionSampleSum = 0.0;
        m_bestCorrectionSettleRemaining = 0;
        invalidateCorrectionSummary();
        const QString status = QStringLiteral(
            "Restored best correction: -%1 dBc (later calibration measured -%2 dBc; %3).")
            .arg(m_bestCorrectionScoreDb, 0, 'f', 1)
            .arg(scoreDb, 0, 'f', 1)
            .arg(condition);
        setBestCorrectionStatus(status);
        qCInfo(lcDsp).nospace()
            << "PureSignal best correction: restored -"
            << QString::number(m_bestCorrectionScoreDb, 'f', 1)
            << " dBc after worse -" << QString::number(scoreDb, 'f', 1)
            << " dBc (" << condition << ")";
    }
}

void PureSignal::reportImd3Measurement(bool valid, double worstImd3Dbc)
{
    if (!m_settings || !m_tx) {
        return;
    }
    trackBestCorrectionMeasurement(valid, worstImd3Dbc);
    if (m_autoTunePhase == AutoTunePhase::Idle) {
        if (!m_autoTuneArmed || !m_settings->imd3AutoTuneEnabled()
            || !valid || !std::isfinite(worstImd3Dbc)) {
            return;
        }
        QString reason;
        if (!imd3AutoTuneGatesOk(&reason)) {
            return;
        }
        startImd3AutoTune();
        return;
    }

    pollImd3AutoTune();
    if (m_autoTunePhase == AutoTunePhase::Idle) {
        return;
    }
    QString gateReason;
    if (!imd3AutoTuneGatesOk(&gateReason)) {
        cancelImd3AutoTune(
            QStringLiteral("IMD3 auto-tune stopped (%1); baseline tuning restored.")
                .arg(gateReason));
        return;
    }
    // Valid frames while calibration or the winner recalibration is still
    // running belong to the previous candidate; ignore them until the fresh
    // successful calibration lands.
    if (m_autoTunePhase == AutoTunePhase::AwaitingCalibration
        || m_autoTunePhase == AutoTunePhase::RecalibratingWinner) {
        return;
    }
    if (!valid || !std::isfinite(worstImd3Dbc)) {
        return;  // transient invalid frames are bounded by the timeout
    }
    if (m_autoTuneSettleRemaining > 0) {
        --m_autoTuneSettleRemaining;
        return;
    }
    m_autoTuneSampleSum += worstImd3Dbc;
    ++m_autoTuneSampleCount;
    if (m_autoTuneSampleCount < kImd3AutoTuneSamples) {
        setImd3AutoTuneStatus(
            QStringLiteral("IMD3 auto-tune: measuring %1 (%2/%3), sample %4/%5...")
                .arg(imd3AutoTuneCandidateName())
                .arg(m_autoTuneIndex + 1)
                .arg(kImd3AutoTuneCandidateCount)
                .arg(m_autoTuneSampleCount)
                .arg(kImd3AutoTuneSamples));
        return;
    }
    const double average = m_autoTuneSampleSum / m_autoTuneSampleCount;
    onImd3AutoTuneCandidateComplete(average);
}

void PureSignal::pollImd3AutoTune()
{
    if (m_autoTunePhase == AutoTunePhase::Idle) {
        return;
    }
    QString gateReason;
    if (!imd3AutoTuneGatesOk(&gateReason)) {
        cancelImd3AutoTune(
            QStringLiteral("IMD3 auto-tune stopped (%1); baseline tuning restored.")
                .arg(gateReason));
        return;
    }
    const qint64 now = imd3AutoTuneNowMs();
    const qint64 candidateElapsed = now - m_autoTuneCandidateStartedMs;
    if (m_autoTunePhase == AutoTunePhase::RecalibratingWinner) {
        if (candidateElapsed > kImd3AutoTuneCalibrationTimeoutMs) {
            failImd3AutoTune(QStringLiteral(
                "IMD3 auto-tune winner recalibration timed out; baseline tuning restored."));
        }
        return;
    }
    if (candidateElapsed > kImd3AutoTuneCandidateTimeoutMs) {
        failImd3AutoTune(QStringLiteral(
            "IMD3 auto-tune timed out on %1 (%2/%3); baseline tuning restored.")
            .arg(imd3AutoTuneCandidateName())
            .arg(m_autoTuneIndex + 1)
            .arg(kImd3AutoTuneCandidateCount));
        return;
    }
    if (m_autoTunePhase == AutoTunePhase::AwaitingCalibration
        && candidateElapsed > kImd3AutoTuneCalibrationTimeoutMs) {
        failImd3AutoTune(QStringLiteral(
            "IMD3 auto-tune calibration timed out on %1 (%2/%3); baseline tuning restored.")
            .arg(imd3AutoTuneCandidateName())
            .arg(m_autoTuneIndex + 1)
            .arg(kImd3AutoTuneCandidateCount));
        return;
    }
    if (m_autoTunePhase == AutoTunePhase::Collecting) {
        if (m_autoTuneCollectStartedMs <= 0) {
            m_autoTuneCollectStartedMs = now;
        } else if (now - m_autoTuneCollectStartedMs
                   > kImd3AutoTuneCollectionTimeoutMs) {
            failImd3AutoTune(QStringLiteral(
                "IMD3 auto-tune measurement timed out on %1 (%2/%3); baseline tuning restored.")
                .arg(imd3AutoTuneCandidateName())
                .arg(m_autoTuneIndex + 1)
                .arg(kImd3AutoTuneCandidateCount));
        }
    }
}

#ifdef NEREUS_BUILD_TESTS
void PureSignal::setBestCorrectionSnapshotCallbacksForTest(
    std::function<bool()> capture,
    std::function<bool()> restore,
    std::function<void()> clear)
{
    m_bestCaptureForTest = std::move(capture);
    m_bestRestoreForTest = std::move(restore);
    m_bestClearForTest = std::move(clear);
}

void PureSignal::clearBestCorrectionSnapshotCallbacksForTest()
{
    m_bestCaptureForTest = {};
    m_bestRestoreForTest = {};
    m_bestClearForTest = {};
}

void PureSignal::setImd3AutoTuneConditionsForTest(bool twoToneActive, bool mox)
{
    m_autoTuneTestTwoToneActive = twoToneActive;
    m_autoTuneTestMox = mox;
}

void PureSignal::setImd3AutoTuneNowForTest(qint64 nowMs)
{
    m_autoTuneTestNowMs = nowMs;
}

void PureSignal::clearImd3AutoTuneTestOverrides()
{
    m_autoTuneTestTwoToneActive.reset();
    m_autoTuneTestMox.reset();
    m_autoTuneTestNowMs.reset();
}
#endif

} // namespace NereusSDR
