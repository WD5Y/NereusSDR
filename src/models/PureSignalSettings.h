// no-port-check: NereusSDR-original accepted-value model for normal PS3
// configuration. DSP algorithms and operational commands are not stored here.

#pragma once

#include "core/NereusCoreExport.h"
#include <QObject>
#include <QByteArray>
#include <QString>
#include <QVariant>

#include <functional>
#include <utility>

namespace NereusSDR {

struct PureSignalSettingsValues {
    bool autoCalEnabled{false};
    bool runCalibrationProcessing{true};
    bool autoAttenuate{true};
    bool quickAttenuate{false};
    // Fix wave RD-I7: Thetis udPSMoxDelay, Value 0.2, Minimum 0.1,
    // Maximum 1.0. From Thetis PSForm.Designer.cs:346-372 [v2.10.3.15].
    double moxDelaySeconds{0.2};
    double loopDelaySeconds{0.0};
    double requestedTxDelayNs{150.0};
    bool hardwarePeakOverrideEnabled{false};
    double hardwarePeakOverride{0.0};

    // WD5Y overlay PureSignal 3.0 fine-tuning (WDSP 2.2.0 calcc options).
    // Defaults reproduce stock WDSP 2.2.0 calibration; the UI only changes
    // behavior when the operator tunes them.
    bool stabilize{true};
    double emaAlpha{0.30};
    bool pinEnabled{true};
    double pinAlpha{0.10};
    int tintIndex{0};                 // 0: 16x256, 1: 8x512, 2: 4x1024
    bool outlierEnabled{true};
    double outlierSigma{2.5};
    bool eqEnabled{true};
    bool dcbEnabled{false};
    double dcbCap{0.25};
    // Auto-Attenuate feedback target offset: extra attenuation in dB relative
    // to stock target 152.293.  Per-radio opt-in override preserving the
    // Yurij (EU2AV) Anvelina Pro 3 experiment; otherwise the stock 0 dB
    // default applies on every model, matching Thetis.
    bool feedbackTargetOffsetOverrideEnabled{false};
    int feedbackTargetOffsetDb{0};
    // WD5Y overlay: manual/auto IMD3 tuning. Off = Manual, the operator owns
    // every tuning control. On = optional two-tone bench auto-tune sweep.
    bool imd3AutoTuneEnabled{false};
    // WD5Y overlay: opt-in PS-A demand mode.  When on, PS-A keeps the
    // applied correction and only runs a Single-Cal measurement when a
    // deterministic trigger changes (missing correction, TX band, TX step
    // attenuation, or calibration settings).  Default false = stock PS-A.
    bool recalibrateOnlyWhenNeeded{false};
    // WD5Y overlay: keep the best measured two-tone IMD3 correction in memory
    // for the current band/TX-ATT/xPA condition and restore it if a later
    // calibration measures worse.  Off preserves stock behavior.
    bool keepBestImd3Correction{false};

    bool isValid(QString* reason = nullptr) const;
    bool operator==(const PureSignalSettingsValues&) const = default;
};

class NEREUS_CORE_EXPORT PureSignalSettings final : public QObject {
    Q_OBJECT
    Q_PROPERTY(bool autoCalEnabled READ autoCalEnabled WRITE setAutoCalEnabled
               NOTIFY autoCalEnabledChanged)
    Q_PROPERTY(bool runCalibrationProcessing READ runCalibrationProcessing
               WRITE setRunCalibrationProcessing
               NOTIFY runCalibrationProcessingChanged)
    Q_PROPERTY(bool autoAttenuate READ autoAttenuate WRITE setAutoAttenuate
               NOTIFY autoAttenuateChanged)
    Q_PROPERTY(bool quickAttenuate READ quickAttenuate WRITE setQuickAttenuate
               NOTIFY quickAttenuateChanged)
    Q_PROPERTY(double moxDelaySeconds READ moxDelaySeconds WRITE setMoxDelaySeconds
               NOTIFY moxDelaySecondsChanged)
    Q_PROPERTY(double loopDelaySeconds READ loopDelaySeconds WRITE setLoopDelaySeconds
               NOTIFY loopDelaySecondsChanged)
    Q_PROPERTY(double requestedTxDelayNs READ requestedTxDelayNs WRITE setRequestedTxDelayNs
               NOTIFY requestedTxDelayNsChanged)
    Q_PROPERTY(bool hardwarePeakOverrideEnabled READ hardwarePeakOverrideEnabled
               WRITE setHardwarePeakOverrideEnabled
               NOTIFY hardwarePeakOverrideEnabledChanged)
    Q_PROPERTY(double hardwarePeakOverride READ hardwarePeakOverride
               WRITE setHardwarePeakOverride NOTIFY hardwarePeakOverrideChanged)
    Q_PROPERTY(bool stabilize READ stabilize WRITE setStabilize NOTIFY stabilizeChanged)
    Q_PROPERTY(double emaAlpha READ emaAlpha WRITE setEmaAlpha NOTIFY emaAlphaChanged)
    Q_PROPERTY(bool pinEnabled READ pinEnabled WRITE setPinEnabled NOTIFY pinEnabledChanged)
    Q_PROPERTY(double pinAlpha READ pinAlpha WRITE setPinAlpha NOTIFY pinAlphaChanged)
    Q_PROPERTY(int tintIndex READ tintIndex WRITE setTintIndex NOTIFY tintIndexChanged)
    Q_PROPERTY(bool outlierEnabled READ outlierEnabled WRITE setOutlierEnabled
               NOTIFY outlierEnabledChanged)
    Q_PROPERTY(double outlierSigma READ outlierSigma WRITE setOutlierSigma
               NOTIFY outlierSigmaChanged)
    Q_PROPERTY(bool eqEnabled READ eqEnabled WRITE setEqEnabled NOTIFY eqEnabledChanged)
    Q_PROPERTY(bool dcbEnabled READ dcbEnabled WRITE setDcbEnabled NOTIFY dcbEnabledChanged)
    Q_PROPERTY(double dcbCap READ dcbCap WRITE setDcbCap NOTIFY dcbCapChanged)
    Q_PROPERTY(bool feedbackTargetOffsetOverrideEnabled READ feedbackTargetOffsetOverrideEnabled
               WRITE setFeedbackTargetOffsetOverrideEnabled
               NOTIFY feedbackTargetOffsetOverrideEnabledChanged)
    Q_PROPERTY(int feedbackTargetOffsetDb READ feedbackTargetOffsetDb
               WRITE setFeedbackTargetOffsetDb NOTIFY feedbackTargetOffsetDbChanged)
    Q_PROPERTY(bool imd3AutoTuneEnabled READ imd3AutoTuneEnabled
               WRITE setImd3AutoTuneEnabled NOTIFY imd3AutoTuneEnabledChanged)
    Q_PROPERTY(bool recalibrateOnlyWhenNeeded READ recalibrateOnlyWhenNeeded
               WRITE setRecalibrateOnlyWhenNeeded NOTIFY recalibrateOnlyWhenNeededChanged)
    Q_PROPERTY(bool keepBestImd3Correction READ keepBestImd3Correction
               WRITE setKeepBestImd3Correction NOTIFY keepBestImd3CorrectionChanged)
    Q_PROPERTY(QString lastLoadError READ lastLoadError NOTIFY lastLoadErrorChanged)

public:
    using EditGate = std::function<bool(QString* reason)>;

    explicit PureSignalSettings(QObject* parent = nullptr);

    PureSignalSettingsValues values() const noexcept { return m_values; }
    bool apply(const PureSignalSettingsValues& requested);
    void initializeAutoCalPreference(bool enabled);
    void setEditGate(EditGate gate) { m_editGate = std::move(gate); }
    bool applyStationDiagnostic(const QByteArray& propertyName,
                                const QVariant& value);

    bool autoCalEnabled() const noexcept { return m_values.autoCalEnabled; }
    bool runCalibrationProcessing() const noexcept { return m_values.runCalibrationProcessing; }
    bool autoAttenuate() const noexcept { return m_values.autoAttenuate; }
    bool quickAttenuate() const noexcept { return m_values.quickAttenuate; }
    double moxDelaySeconds() const noexcept { return m_values.moxDelaySeconds; }
    double loopDelaySeconds() const noexcept { return m_values.loopDelaySeconds; }
    double requestedTxDelayNs() const noexcept { return m_values.requestedTxDelayNs; }
    bool hardwarePeakOverrideEnabled() const noexcept {
        return m_values.hardwarePeakOverrideEnabled;
    }
    double hardwarePeakOverride() const noexcept { return m_values.hardwarePeakOverride; }
    bool stabilize() const noexcept { return m_values.stabilize; }
    double emaAlpha() const noexcept { return m_values.emaAlpha; }
    bool pinEnabled() const noexcept { return m_values.pinEnabled; }
    double pinAlpha() const noexcept { return m_values.pinAlpha; }
    int tintIndex() const noexcept { return m_values.tintIndex; }
    bool outlierEnabled() const noexcept { return m_values.outlierEnabled; }
    double outlierSigma() const noexcept { return m_values.outlierSigma; }
    bool eqEnabled() const noexcept { return m_values.eqEnabled; }
    bool dcbEnabled() const noexcept { return m_values.dcbEnabled; }
    double dcbCap() const noexcept { return m_values.dcbCap; }
    bool feedbackTargetOffsetOverrideEnabled() const noexcept {
        return m_values.feedbackTargetOffsetOverrideEnabled;
    }
    int feedbackTargetOffsetDb() const noexcept { return m_values.feedbackTargetOffsetDb; }
    bool imd3AutoTuneEnabled() const noexcept { return m_values.imd3AutoTuneEnabled; }
    bool recalibrateOnlyWhenNeeded() const noexcept {
        return m_values.recalibrateOnlyWhenNeeded;
    }
    bool keepBestImd3Correction() const noexcept {
        return m_values.keepBestImd3Correction;
    }

    void setAutoCalEnabled(bool value);
    void setRunCalibrationProcessing(bool value);
    void setAutoAttenuate(bool value);
    void setQuickAttenuate(bool value);
    void setMoxDelaySeconds(double value);
    void setLoopDelaySeconds(double value);
    void setRequestedTxDelayNs(double value);
    void setHardwarePeakOverrideEnabled(bool value);
    void setHardwarePeakOverride(double value);
    void setStabilize(bool value);
    void setEmaAlpha(double value);
    void setPinEnabled(bool value);
    void setPinAlpha(double value);
    void setTintIndex(int value);
    void setOutlierEnabled(bool value);
    void setOutlierSigma(double value);
    void setEqEnabled(bool value);
    void setDcbEnabled(bool value);
    void setDcbCap(double value);
    void setFeedbackTargetOffsetOverrideEnabled(bool value);
    void setFeedbackTargetOffsetDb(int value);
    void setImd3AutoTuneEnabled(bool value);
    void setRecalibrateOnlyWhenNeeded(bool value);
    void setKeepBestImd3Correction(bool value);

    void setRadioIdentity(const QString& mac);
    QString radioIdentity() const { return m_radioIdentity; }
    QString settingsPrefix() const;
    bool load(const QString& mac);
    bool load();
    bool save() const;

    QString lastLoadError() const { return m_lastLoadError; }

signals:
    void autoCalEnabledChanged(bool);
    void runCalibrationProcessingChanged(bool);
    void autoAttenuateChanged(bool);
    void quickAttenuateChanged(bool);
    void moxDelaySecondsChanged(double);
    void loopDelaySecondsChanged(double);
    void requestedTxDelayNsChanged(double);
    void hardwarePeakOverrideEnabledChanged(bool);
    void hardwarePeakOverrideChanged(double);
    void stabilizeChanged(bool);
    void emaAlphaChanged(double);
    void pinEnabledChanged(bool);
    void pinAlphaChanged(double);
    void tintIndexChanged(int);
    void outlierEnabledChanged(bool);
    void outlierSigmaChanged(double);
    void eqEnabledChanged(bool);
    void dcbEnabledChanged(bool);
    void dcbCapChanged(double);
    void feedbackTargetOffsetOverrideEnabledChanged(bool);
    void feedbackTargetOffsetDbChanged(int);
    void imd3AutoTuneEnabledChanged(bool);
    void recalibrateOnlyWhenNeededChanged(bool);
    void keepBestImd3CorrectionChanged(bool);
    void configurationChanged();
    void editRejected(const QString& reason);
    void lastLoadErrorChanged(const QString& error);

private:
    void publishChanges(const PureSignalSettingsValues& before,
                        bool configurationEdit);
    void setLastLoadError(const QString& error);

    PureSignalSettingsValues m_values;
    QString m_radioIdentity;
    QString m_lastLoadError;
    EditGate m_editGate;
};

} // namespace NereusSDR
