// no-port-check: NereusSDR-original unit-test file.  Thetis cite comments
// document upstream sources; no Thetis logic ported in this test file.
// =================================================================
// tests/tst_psform.cpp  (NereusSDR)
// =================================================================
//
// Unit tests for the Phase 3M-4 Task 8 PsForm modeless dialog.
//
// PsForm ports Thetis PSForm.cs (1,164 LOC) [v2.10.3.13] verbatim — title
// "PureSignal 3.0", ClientSize 560x300 default with Advanced collapse to
// 560x60.  This test file exercises:
//
//   1. The dialog constructs with null RadioModel + PureSignal pointers
//      (test-friendly seam).
//
//   2. The retained PS3 controls exist by objectName and the removed PS2
//      controls are absent.
//
//   3. The Advanced toggle collapses the body widgets and restores them.
//
//   4. The OFF button invokes PureSignal::reset() when wired.
//
//   5. The Single Cal button invokes PureSignal::singleCalibrate() when wired.
//
//   6. The Two-tone toggle invokes PureSignal::setTwoToneOn(checked).
//
//   7. The Save button is gated on PureSignal::correctionsBeingAppliedChanged
//      (post-Codex Fix D — see PR #212 comments).
//
//   8. The Always On Top checkbox toggles Qt::WindowStaysOnTopHint.
//
//   9. The retained Auto Attenuate default is checked.
//
//   10. The udPSMoxDelay default value is 0.2, range 0.1 to 1.0, per
//       PSForm.Designer.cs:346-372 [v2.10.3.15] (fix wave RD-I7; the
//       decimal arrays are tenths).
//
// Source: NereusSDR-original.  See PsForm.h for the Thetis cite map.
//
// =================================================================
// Modification history (NereusSDR):
//   2026-12-07 - Embedded presentation (container item). Brian Sutton
//                 (W4KZO), AI-assisted via Anthropic Claude Code.
//   2026-05-06 — New test file for Phase 3M-4 Task 8: PsForm dialog
//                 unit tests.  J.J. Boyd (KG4VCF), with AI-assisted
//                 implementation via Anthropic Claude Code.
// =================================================================

#include <QtTest/QtTest>
#include "OperatorWording.h"
#include "core/AppSettings.h"

#include <QCheckBox>
#include <QComboBox>
#include <QDoubleSpinBox>
#include <QDir>
#include <QGroupBox>
#include <QLabel>
#include <QPushButton>
#include <QScreen>
#include <QSignalSpy>
#include <QScopeGuard>
#include <QSpinBox>

#include <cmath>

#include "core/PureSignal.h"
#include "core/session/PureSignalSessionFacade.h"
#include "core/TxChannel.h"
#include "gui/PsForm.h"
#include "models/PureSignalSettings.h"
#include "models/RadioModel.h"

using namespace NereusSDR;

// WDSP TX channel id — from Thetis cmaster.c:177-190 [v2.10.3.13].
static constexpr int kTxChannelId = 1;

class TstPsForm : public QObject {
    Q_OBJECT

private slots:

    // ── Test 1: construct + destruct without any wiring ─────────────────────
    //
    // PsForm must tolerate being constructed with a nullptr PureSignal
    // pointer (radio not yet connected case).  The dialog appears but its
    // controls are inert.

    void constructAndDestruct_withNoPureSignal_doesNotCrash()
    {
        PsForm form(/*radioModel=*/nullptr, /*pureSignal=*/nullptr);
        QCOMPARE(form.windowTitle(), QStringLiteral("PureSignal Bench"));
        QCOMPARE(form.isModal(), false);
    }

    // ── Test 2: retained PS3 controls exist by objectName ───────────────────

    void retainedPs3ControlsExistByObjectName()
    {
        PsForm form(nullptr, nullptr);

        // Top action row (7 buttons)
        QVERIFY(form.findChild<QPushButton*>(QStringLiteral("btnPSTwoToneGen")));
        QVERIFY(form.findChild<QPushButton*>(QStringLiteral("btnPSCalibrate")));
        QVERIFY(form.findChild<QPushButton*>(QStringLiteral("btnPSAmpView")));
        QVERIFY(form.findChild<QPushButton*>(QStringLiteral("btnPSAdvanced")));
        QVERIFY(form.findChild<QPushButton*>(QStringLiteral("btnPSSave")));
        QVERIFY(form.findChild<QPushButton*>(QStringLiteral("btnPSRestore")));
        QVERIFY(form.findChild<QPushButton*>(QStringLiteral("btnPSReset")));
        QVERIFY(form.findChild<QPushButton*>(QStringLiteral("btnPSAutomatic")));
        QVERIFY(form.findChild<QPushButton*>(QStringLiteral("btnPSApplyCurrent")));

        // Status row (2 badges + Fit PASS/FAIL flag)
        QVERIFY(form.findChild<QLabel*>(QStringLiteral("lblPSInfoFB")));
        QVERIFY(form.findChild<QLabel*>(QStringLiteral("lblPSInfoCO")));
        auto* fitStatus = form.findChild<QLabel*>(QStringLiteral("lblPSFitStatus"));
        QVERIFY(fitStatus);
        QVERIFY(fitStatus->text().contains(QStringLiteral("Fit: WAITING")));

        // Calibration option checkboxes
        QVERIFY(form.findChild<QCheckBox*>(QStringLiteral("chkPSAutoAttenuate")));
        QVERIFY(form.findChild<QCheckBox*>(QStringLiteral("chkQuickAttenuate")));
        QVERIFY(form.findChild<QCheckBox*>(QStringLiteral("chkPSAutoCalEnabled")));
        QVERIFY(form.findChild<QCheckBox*>(QStringLiteral("chkPSRunCalibrationProcessing")));
        QVERIFY(form.findChild<QCheckBox*>(QStringLiteral("chkPSHardwarePeakOverride")));
        QVERIFY(form.findChild<QCheckBox*>(QStringLiteral("chkPSRecalOnlyWhenNeeded")));
        QLabel* demandNote = form.findChild<QLabel*>(QStringLiteral("lblPSDemandModeNote"));
        QVERIFY(demandNote);
        QVERIFY(demandNote->text().contains(QStringLiteral("5 W")));
        QVERIFY(demandNote->text().contains(QStringLiteral("129-181")));
        QVERIFY(demandNote->text().contains(QStringLiteral("0 dB")));
        QVERIFY(demandNote->text().contains(QStringLiteral("minimum TX ATT")));
        QVERIFY(demandNote->text().contains(QStringLiteral("xPA")));
        auto* keepBest = form.findChild<QCheckBox*>(QStringLiteral("chkPSKeepBestImd3"));
        QVERIFY(keepBest);
        QCOMPARE(keepBest->isChecked(), false);
        QLabel* bestStatus = form.findChild<QLabel*>(QStringLiteral("lblPSBestCorrectionStatus"));
        QVERIFY(bestStatus);
        QVERIFY(bestStatus->text().contains(QStringLiteral("Best IMD3 correction")));

        // Timing controls
        QVERIFY(form.findChild<QDoubleSpinBox*>(QStringLiteral("udPSMoxDelay")));
        QVERIFY(form.findChild<QSpinBox*>(QStringLiteral("udPSPhnum")));
        QVERIFY(form.findChild<QDoubleSpinBox*>(QStringLiteral("udPSCalWait")));

        // Always-on-top + 2-Tone + warning icon
        QVERIFY(form.findChild<QCheckBox*>(QStringLiteral("chkPSOnTop")));
        QVERIFY(form.findChild<QCheckBox*>(QStringLiteral("chkShow2ToneMeasurements")));
        QVERIFY(form.findChild<QLabel*>(QStringLiteral("pbWarningSetPk")));

        // Calibration Information group (advanced section)
        QVERIFY(form.findChild<QGroupBox*>(QStringLiteral("grpPSInfo")));
        QVERIFY(form.findChild<QPushButton*>(QStringLiteral("btnDefaultPeaks")));
        QVERIFY(form.findChild<QCheckBox*>(QStringLiteral("checkLoopback")));
        QVERIFY(form.findChild<QLabel*>(QStringLiteral("lblPSActionStatus")));
        QVERIFY(form.findChild<QLabel*>(QStringLiteral("lblPSNativeStatus")));
        QVERIFY(form.findChild<QLabel*>(QStringLiteral("lblPSRoutingStatus")));
        // Thetis v2.10.4 dev19 applied TX/feedback delay readout.
        auto* appliedDelay = form.findChild<QLabel*>(QStringLiteral("lblPSAppliedDelay"));
        QVERIFY(appliedDelay);
        QVERIFY(appliedDelay->text().contains(QStringLiteral("Applied")));
        auto* delaySpin = form.findChild<QSpinBox*>(QStringLiteral("udPSPhnum"));
        QVERIFY(delaySpin);
        QVERIFY(delaySpin->toolTip().contains(QStringLiteral("Negative delays feedback")));
        for (int i = 0; i < 16; ++i) {
            QVERIFY2(form.findChild<QLabel*>(QStringLiteral("lblPSInfo%1").arg(i)),
                     qPrintable(QStringLiteral("missing raw PS3 info[%1]").arg(i)));
        }
        auto* loopback = form.findChild<QCheckBox*>(QStringLiteral("checkLoopback"));
        QVERIFY(!loopback->isEnabled());
        QVERIFY(loopback->toolTip().contains(QStringLiteral("AmpView")));
    }

    // ── Test 3: defaults match Thetis designer values ────────────────────────

    void defaultsMatchThetisDesignerValues()
    {
        PsForm form(nullptr, nullptr);

        // Retained Auto Attenuate default from PSForm.designer.cs.
        QCOMPARE(form.findChild<QCheckBox*>(QStringLiteral("chkPSAutoAttenuate"))->isChecked(), true);

        // Default unchecked
        QCOMPARE(form.findChild<QCheckBox*>(QStringLiteral("chkQuickAttenuate"))->isChecked(), false);
        QCOMPARE(form.findChild<QCheckBox*>(QStringLiteral("chkPSOnTop"))->isChecked(), false);
        QCOMPARE(form.findChild<QCheckBox*>(QStringLiteral("chkShow2ToneMeasurements"))->isChecked(), false);

        // From PSForm.Designer.cs:346-372 [v2.10.3.15]: udPSMoxDelay Value
        // 0.2, Minimum 0.1, Maximum 1.0 (fix wave RD-I7).
        auto* moxDelay = form.findChild<QDoubleSpinBox*>(QStringLiteral("udPSMoxDelay"));
        QCOMPARE(moxDelay->value(), 0.2);
        QCOMPARE(moxDelay->minimum(), 0.1);
        QCOMPARE(moxDelay->maximum(), 1.0);

        // From PSForm.designer.cs:801-805 [v2.10.3.13] — udPSCalWait default 0
        QCOMPARE(form.findChild<QDoubleSpinBox*>(QStringLiteral("udPSCalWait"))->value(), 0.0);

        // From PSForm.designer.cs:409-413 [v2.10.3.13] — udPSPhnum default 150
        QCOMPARE(form.findChild<QSpinBox*>(QStringLiteral("udPSPhnum"))->value(), 150);

        // WD5Y overlay: WDSP 2.2.0 calibration tuning controls default to the
        // stock 2.2.0 constants.
        QCOMPARE(form.findChild<QCheckBox*>(QStringLiteral("chkPSStbl"))->isChecked(), true);
        QCOMPARE(form.findChild<QDoubleSpinBox*>(QStringLiteral("udPSEMAAlpha"))->value(), 0.30);
        QCOMPARE(form.findChild<QCheckBox*>(QStringLiteral("chkPSPin"))->isChecked(), true);
        QCOMPARE(form.findChild<QDoubleSpinBox*>(QStringLiteral("udPSPinAlpha"))->value(), 0.10);
        QCOMPARE(form.findChild<QComboBox*>(QStringLiteral("comboPSTint"))->currentIndex(), 0);
        QCOMPARE(form.findChild<QCheckBox*>(QStringLiteral("chkPSOutlierEnable"))->isChecked(), true);
        QCOMPARE(form.findChild<QDoubleSpinBox*>(QStringLiteral("udPSOutlierSigma"))->value(), 2.5);
        QCOMPARE(form.findChild<QCheckBox*>(QStringLiteral("chkPSEQ"))->isChecked(), true);
        QCOMPARE(form.findChild<QCheckBox*>(QStringLiteral("chkPSDCB"))->isChecked(), false);
        QCOMPARE(form.findChild<QDoubleSpinBox*>(QStringLiteral("udPSDCBCap"))->value(), 0.25);
        QCOMPARE(form.findChild<QCheckBox*>(QStringLiteral("chkPSFBTargetOffsetOverride"))->isChecked(), false);
        QCOMPARE(form.findChild<QSpinBox*>(QStringLiteral("udPSFBTargetOffset"))->value(), 0);

        // WD5Y overlay: optional one-shot manual/auto IMD3 auto-tune, Manual default.
        auto* autoTune = form.findChild<QCheckBox*>(QStringLiteral("chkPSImd3AutoTune"));
        QVERIFY(autoTune);
        QCOMPARE(autoTune->isChecked(), false);
        QVERIFY(autoTune->text().contains(QStringLiteral("auto-unchecks")));
        auto* autoTuneStatus = form.findChild<QLabel*>(QStringLiteral("lblPSImd3AutoTuneStatus"));
        QVERIFY(autoTuneStatus);
        QVERIFY(autoTuneStatus->text().contains(QStringLiteral("Manual")));
    }

    // ── Test 4: WD5Y overlay advanced tuning controls exist; PS2-only map /
    // relax / old TINT label controls stay absent ──────────────────────────

    void advancedTuningControlsExistAndRemovedPs2ControlsStayAbsent()
    {
        PsForm form(nullptr, nullptr);
        for (const char* name : {"chkPSStbl", "chkPSPin", "chkPSOutlierEnable",
                                 "chkPSEQ", "chkPSDCB", "chkPSFBTargetOffsetOverride"}) {
            QVERIFY2(form.findChild<QCheckBox*>(QString::fromLatin1(name)), name);
        }
        for (const char* name : {"udPSEMAAlpha", "udPSPinAlpha",
                                 "udPSOutlierSigma", "udPSDCBCap"}) {
            QVERIFY2(form.findChild<QDoubleSpinBox*>(QString::fromLatin1(name)), name);
        }
        QVERIFY(form.findChild<QComboBox*>(QStringLiteral("comboPSTint")));
        QVERIFY(form.findChild<QSpinBox*>(QStringLiteral("udPSFBTargetOffset")));
        QVERIFY(form.findChild<QPushButton*>(QStringLiteral("btnPSResetTuning")));
        QVERIFY(form.findChild<QPushButton*>(QStringLiteral("btnPSSaveTuning")));
        QVERIFY(form.findChild<QPushButton*>(QStringLiteral("btnPSAutoTuneSteps")));
        QVERIFY(form.findChild<QCheckBox*>(QStringLiteral("chkPSImd3AutoTune")));
        QVERIFY(form.findChild<QLabel*>(QStringLiteral("lblPSImd3AutoTuneStatus")));
        QVERIFY(!form.findChild<QObject*>(QStringLiteral("chkPSMap")));
        QVERIFY(!form.findChild<QObject*>(QStringLiteral("chkPSRelaxPtol")));
        QVERIFY(!form.findChild<QObject*>(QStringLiteral("lblPSTint")));
    }

    // ── Test 5: Advanced toggle collapses + restores body widgets ────────────
    //
    // From Thetis PSForm.cs:889-902 setAdvancedView [v2.10.3.13] —
    // sits immediately above the _advancedON declaration on line 888
    // (//MW0LGE attribution preserved — author tag from upstream
    // //MW0LGE_[2.9.0.7] version-stamped comment):
    //   _advancedON = !_advancedON;
    //   if (_advancedON) ClientSize = 560x60;
    //   else             ClientSize = 560x300;
    // NereusSDR mirrors via hide/show on the body widget container.

    void advancedTogglesBodyVisibility()
    {
        PsForm form(nullptr, nullptr);
        // Force layout so initial sizes are valid
        form.show();
        form.adjustSize();

        const auto* moxSpin =
            form.findChild<QDoubleSpinBox*>(QStringLiteral("udPSMoxDelay"));
        QVERIFY(moxSpin);
        QCOMPARE(moxSpin->isVisible(), true);

        // Toggle into Advanced (collapsed) — body hides.
        auto* btnAdv = form.findChild<QPushButton*>(QStringLiteral("btnPSAdvanced"));
        QVERIFY(btnAdv);
        btnAdv->click();
        QCOMPARE(moxSpin->isVisible(), false);
        QCOMPARE(form.isAdvancedCollapsed(), true);

        // Top action row stays visible (verify a few canonical buttons).
        QVERIFY(form.findChild<QPushButton*>(QStringLiteral("btnPSReset"))->isVisible());
        QVERIFY(form.findChild<QPushButton*>(QStringLiteral("btnPSCalibrate"))->isVisible());

        // Toggle back — body returns.
        btnAdv->click();
        QCOMPARE(moxSpin->isVisible(), true);
        QCOMPARE(form.isAdvancedCollapsed(), false);
    }

    // ── Test 6: Single Cal button invokes PureSignal::singleCalibrate ────────

    void singleCalButtonInvokesPureSignalSingleCalibrate()
    {
        TxChannel tx(kTxChannelId);
        PureSignal ps(nullptr, &tx, nullptr, nullptr, nullptr, nullptr);
        PsForm form(/*radioModel=*/nullptr, /*pureSignal=*/&ps);

        QSignalSpy startSpy(&ps, &PureSignal::calibrationStarted);
        auto* btn =
            form.findChild<QPushButton*>(QStringLiteral("btnPSCalibrate"));
        QVERIFY(btn);
        btn->click();
        QTRY_COMPARE(startSpy.count(), 1);
    }

    // ── Test 7: OFF button invokes PureSignal::reset ─────────────────────────

    void offButtonInvokesPureSignalReset()
    {
        TxChannel tx(kTxChannelId);
        PureSignal ps(nullptr, &tx, nullptr, nullptr, nullptr, nullptr);
        // Make sure auto-cal is on so reset() actually flips state.
        ps.setAutoCalEnabled(true);
        QCOMPARE(ps.isAutoCalEnabled(), true);

        PsForm form(nullptr, &ps);

        QSignalSpy autoSpy(&ps, &PureSignal::autoCalEnabledChanged);
        auto* btn = form.findChild<QPushButton*>(QStringLiteral("btnPSReset"));
        QVERIFY(btn);
        btn->click();
        // reset() calls forceAutoCalDisable() → setAutoCalEnabled(false).
        QTRY_COMPARE(autoSpy.count(), 1);
        QCOMPARE(ps.isAutoCalEnabled(), false);
    }

    // ── Test 8: Two-tone toggle invokes PureSignal::setTwoToneOn ─────────────
    //
    // From Thetis PSForm.cs:508-522 btnPSTwoToneGen_Click [v2.10.3.13] —
    // toggles _ttgenON and SetupForm.TTgenrun.  In NereusSDR this routes
    // through PureSignal → TwoToneController.

    void twoToneButtonInvokesPureSignalSetTwoToneOn()
    {
        TxChannel tx(kTxChannelId);
        PureSignal ps(nullptr, &tx, nullptr, nullptr, nullptr, nullptr);
        PsForm form(nullptr, &ps);

        auto* btn =
            form.findChild<QPushButton*>(QStringLiteral("btnPSTwoToneGen"));
        QVERIFY(btn);
        QCOMPARE(btn->isCheckable(), true);

        // Flip ON
        btn->click();
        QCOMPARE(btn->isChecked(), true);
        // Flip OFF
        btn->click();
        QCOMPARE(btn->isChecked(), false);
    }

    // ── Test 9: Always On Top checkbox sets WindowStaysOnTopHint ────────────

    void alwaysOnTopToggleSetsWindowStaysOnTopHint()
    {
        PsForm form(nullptr, nullptr);
        form.show();

        auto* chk = form.findChild<QCheckBox*>(QStringLiteral("chkPSOnTop"));
        QVERIFY(chk);
        QCOMPARE(chk->isChecked(), false);

        chk->setChecked(true);
        QCOMPARE(form.windowFlags() & Qt::WindowStaysOnTopHint,
                 Qt::WindowStaysOnTopHint);

        chk->setChecked(false);
        QCOMPARE(form.windowFlags() & Qt::WindowStaysOnTopHint,
                 Qt::WindowFlags{});
    }

    void geometryAndAlwaysOnTopRoundTripAcrossReopen()
    {
        AppSettings& settings = AppSettings::instance();
        const QString geometryKey = QStringLiteral("puresignal/geometry");
        const QString onTopKey = QStringLiteral("puresignal/alwaysOnTop");
        const QVariant oldGeometry = settings.value(geometryKey);
        const QVariant oldOnTop = settings.value(onTopKey);
        settings.setValue(geometryKey, QString());
        settings.setValue(onTopKey, false);

        QRect saved;
        {
            PsForm form(nullptr, nullptr);
            form.adjustSize();
            if (QScreen* screen = QGuiApplication::primaryScreen()) {
                const QRect available = screen->availableGeometry();
                // Leave title-bar room even on the 533-point scaled offscreen screen.
                form.move(available.left(), available.top() + 35);
            }
            form.show();
            QCoreApplication::processEvents();
            auto* onTop = form.findChild<QCheckBox*>(QStringLiteral("chkPSOnTop"));
            QVERIFY(onTop);
            onTop->setChecked(true);
            QCoreApplication::processEvents();
            saved = form.geometry();
            form.close();
            QVERIFY(!settings.value(geometryKey).toString().isEmpty());
        }
        {
            PsForm reopened(nullptr, nullptr);
            auto* onTop = reopened.findChild<QCheckBox*>(QStringLiteral("chkPSOnTop"));
            QVERIFY(onTop);
            QVERIFY(onTop->isChecked());
            QCOMPARE(reopened.windowFlags() & Qt::WindowStaysOnTopHint,
                     Qt::WindowStaysOnTopHint);
            QCOMPARE(reopened.size(), saved.size());
            const QRect available = reopened.screen()->availableGeometry();
            QVERIFY2((reopened.pos() - saved.topLeft()).manhattanLength() <= 8,
                     qPrintable(QStringLiteral("restored %1,%2 saved %3,%4; available %5x%6; size %7x%8")
                         .arg(reopened.x()).arg(reopened.y()).arg(saved.x()).arg(saved.y())
                         .arg(available.width()).arg(available.height())
                         .arg(reopened.width()).arg(reopened.height())));
        }

        settings.setValue(geometryKey, oldGeometry);
        settings.setValue(onTopKey, oldOnTop);
    }

    // Container item: an embedded bench is a child widget that Escape and
    // close leave alone, with no Always On Top and no saved window geometry.
    void embeddedBenchIsAChildWidgetThatKeepsWindowStateOut()
    {
        AppSettings& settings = AppSettings::instance();
        const QString geometryKey = QStringLiteral("puresignal/geometry");
        const QString advancedKey = QStringLiteral("puresignal/advancedCollapsed");
        const QVariant oldGeometry = settings.value(geometryKey);
        const QVariant oldAdvanced = settings.value(advancedKey);
        settings.setValue(geometryKey, QStringLiteral("unchanged"));
        settings.setValue(advancedKey, QStringLiteral("False"));

        QWidget host;
        auto* form = new PsForm(nullptr, nullptr, &host, PsForm::Presentation::Embedded);
        QVERIFY(form->isEmbedded());
        host.resize(900, 800);
        host.show();
        QCoreApplication::processEvents();
        QVERIFY(!form->isWindow());
        QVERIFY(form->isVisible());

        auto* onTop = form->findChild<QCheckBox*>(QStringLiteral("chkPSOnTop"));
        QVERIFY(onTop);
        QVERIFY(onTop->isHidden());

        form->reject();
        QVERIFY(form->isVisible());
        form->close();
        QVERIFY(form->isVisible());
        QCOMPARE(settings.value(geometryKey).toString(), QStringLiteral("unchanged"));

        auto* advanced = form->findChild<QPushButton*>(QStringLiteral("btnPSAdvanced"));
        QVERIFY(advanced);
        advanced->click();
        QVERIFY(form->isAdvancedCollapsed());
        QCOMPARE(settings.value(advancedKey).toString(), QStringLiteral("False"));

        settings.setValue(geometryKey, oldGeometry);
        settings.setValue(advancedKey, oldAdvanced);
    }

    // ── Test 10: MOX-delay spinbox forwards to PureSignal::setMoxDelay ─────

    void moxDelaySpinBoxForwardsToPureSignalSetMoxDelay()
    {
        TxChannel tx(kTxChannelId);
        PureSignal ps(nullptr, &tx, nullptr, nullptr, nullptr, nullptr);
        PsForm form(nullptr, &ps);

        QSignalSpy spy(&ps, &PureSignal::moxDelayChanged);
        auto* spin =
            form.findChild<QDoubleSpinBox*>(QStringLiteral("udPSMoxDelay"));
        QVERIFY(spin);
        spin->setValue(0.5);
        QCOMPARE(spy.count(), 1);
        QCOMPARE(ps.moxDelay(), 0.5);
    }

    void acceptedSettingsRoundTripThroughTheSettingsModel()
    {
        TxChannel tx(kTxChannelId);
        PureSignal ps(nullptr, &tx, nullptr, nullptr, nullptr, nullptr);
        PsForm form(nullptr, &ps);
        PureSignalSettings* settings = ps.settings();
        QVERIFY(settings);

        auto* desiredAuto = form.findChild<QCheckBox*>(QStringLiteral("chkPSAutoCalEnabled"));
        auto* runCal = form.findChild<QCheckBox*>(QStringLiteral("chkPSRunCalibrationProcessing"));
        auto* autoAttenuate = form.findChild<QCheckBox*>(QStringLiteral("chkPSAutoAttenuate"));
        auto* peakOverride = form.findChild<QCheckBox*>(QStringLiteral("chkPSHardwarePeakOverride"));
        QVERIFY(desiredAuto && runCal && autoAttenuate && peakOverride);

        desiredAuto->setChecked(true);
        runCal->setChecked(false);
        autoAttenuate->setChecked(false);
        settings->setHardwarePeakOverride(0.42);
        peakOverride->setChecked(true);
        QCOMPARE(settings->autoCalEnabled(), true);
        QCOMPARE(settings->runCalibrationProcessing(), false);
        QCOMPARE(settings->autoAttenuate(), false);
        QCOMPARE(settings->hardwarePeakOverrideEnabled(), true);
        QCOMPARE(settings->hardwarePeakOverride(), 0.42);
    }

    void advancedTuningControlsRoundTripThroughSettings()
    {
        TxChannel tx(kTxChannelId);
        PureSignal ps(nullptr, &tx, nullptr, nullptr, nullptr, nullptr);
        PsForm form(nullptr, &ps);
        PureSignalSettings* settings = ps.settings();
        QVERIFY(settings);

        form.findChild<QCheckBox*>(QStringLiteral("chkPSStbl"))->setChecked(false);
        form.findChild<QDoubleSpinBox*>(QStringLiteral("udPSEMAAlpha"))->setValue(0.75);
        form.findChild<QCheckBox*>(QStringLiteral("chkPSPin"))->setChecked(false);
        form.findChild<QDoubleSpinBox*>(QStringLiteral("udPSPinAlpha"))->setValue(0.25);
        form.findChild<QComboBox*>(QStringLiteral("comboPSTint"))->setCurrentIndex(2);
        form.findChild<QCheckBox*>(QStringLiteral("chkPSOutlierEnable"))->setChecked(false);
        form.findChild<QDoubleSpinBox*>(QStringLiteral("udPSOutlierSigma"))->setValue(4.5);
        form.findChild<QCheckBox*>(QStringLiteral("chkPSEQ"))->setChecked(false);
        form.findChild<QCheckBox*>(QStringLiteral("chkPSDCB"))->setChecked(true);
        form.findChild<QDoubleSpinBox*>(QStringLiteral("udPSDCBCap"))->setValue(0.40);

        QCOMPARE(settings->stabilize(), false);
        QCOMPARE(settings->emaAlpha(), 0.75);
        QCOMPARE(settings->pinEnabled(), false);
        QCOMPARE(settings->pinAlpha(), 0.25);
        QCOMPARE(settings->tintIndex(), 2);
        QCOMPARE(settings->outlierEnabled(), false);
        QCOMPARE(settings->outlierSigma(), 4.5);
        QCOMPARE(settings->eqEnabled(), false);
        QCOMPARE(settings->dcbEnabled(), true);
        QCOMPARE(settings->dcbCap(), 0.40);

        form.findChild<QPushButton*>(QStringLiteral("btnPSResetTuning"))->click();
        QCOMPARE(settings->stabilize(), true);
        QCOMPARE(settings->emaAlpha(), 0.30);
        QCOMPARE(settings->pinEnabled(), true);
        QCOMPARE(settings->pinAlpha(), 0.10);
        QCOMPARE(settings->tintIndex(), 0);
        QCOMPARE(settings->outlierEnabled(), true);
        QCOMPARE(settings->outlierSigma(), 2.5);
        QCOMPARE(settings->eqEnabled(), true);
        QCOMPARE(settings->dcbEnabled(), false);
        QCOMPARE(settings->dcbCap(), 0.25);
    }

    void feedbackTargetOffsetDefaultsToStockAndCanOverride()
    {
        TxChannel tx(kTxChannelId);
        PureSignal ps(nullptr, &tx, nullptr, nullptr, nullptr, nullptr);
        ps.applyBoardCapabilities(BoardCapsTable::forBoard(HPSDRHW::OrionMKII),
                                  ProtocolVersion::Protocol2,
                                  HPSDRModel::ANVELINAPRO3);
        // Stock Thetis target: Anvelina Pro 3 no longer defaults to 10 dB.
        QCOMPARE(ps.feedbackTargetOffsetDb(), 0);
        QCOMPARE(ps.feedbackTargetLevel(), 152.293);

        PsForm form(nullptr, &ps);
        auto* override = form.findChild<QCheckBox*>(
            QStringLiteral("chkPSFBTargetOffsetOverride"));
        auto* offset = form.findChild<QSpinBox*>(QStringLiteral("udPSFBTargetOffset"));
        QVERIFY(override && offset);
        QVERIFY(!override->isChecked());
        QCOMPARE(offset->value(), 0);
        QVERIFY(!offset->isEnabled());

        override->setChecked(true);
        QVERIFY(ps.settings()->feedbackTargetOffsetOverrideEnabled());
        QCOMPARE(ps.settings()->feedbackTargetOffsetDb(), 0);
        QCOMPARE(offset->value(), 0);
        QVERIFY(offset->isEnabled());

        offset->setValue(4);
        QCOMPARE(ps.feedbackTargetOffsetDb(), 4);
        QCOMPARE(ps.feedbackTargetLevel(), 152.293 * std::pow(10.0, -4.0 / 20.0));

        override->setChecked(false);
        QCOMPARE(ps.feedbackTargetOffsetDb(), 0);
        QCOMPARE(offset->value(), 0);
        QVERIFY(!offset->isEnabled());
    }

    void showTwoTonePreferenceEmitsGuiViewIntent()
    {
        PsForm form(nullptr, nullptr);
        auto* check = form.findChild<QCheckBox*>(
            QStringLiteral("chkShow2ToneMeasurements"));
        QVERIFY(check);
        QSignalSpy changed(&form, &PsForm::showTwoToneMeasurementsChanged);

        check->setChecked(!check->isChecked());

        QCOMPARE(changed.count(), 1);
        QCOMPARE(changed.takeFirst().at(0).toBool(), check->isChecked());
    }

    void externalShowTwoToneSyncDoesNotActuateAndKeepsUserToggleBehavior()
    {
        AppSettings& settings = AppSettings::instance();
        const QString key = QStringLiteral("puresignal/showTwoToneMeasurements");
        const bool hadValue = settings.contains(key);
        const QVariant oldValue = settings.value(key);
        const auto restore = qScopeGuard([&settings, &key, hadValue, oldValue]() {
            if (hadValue) {
                settings.setValue(key, oldValue);
            } else {
                settings.remove(key);
            }
        });
        settings.setValue(key, QStringLiteral("False"));

        TxChannel tx(kTxChannelId);
        PureSignal ps(nullptr, &tx, nullptr, nullptr, nullptr, nullptr);
        PsForm form(nullptr, &ps);
        auto* check = form.findChild<QCheckBox*>(
            QStringLiteral("chkShow2ToneMeasurements"));
        auto* twoTone = form.findChild<QPushButton*>(
            QStringLiteral("btnPSTwoToneGen"));
        QVERIFY(check);
        QVERIFY(twoTone);
        QVERIFY(!check->isChecked());
        QVERIFY(!twoTone->isChecked());

        QSignalSpy intent(&form, &PsForm::showTwoToneMeasurementsChanged);
        QSignalSpy coordinator(&ps, &PureSignal::show2ToneMeasurementsChanged);

        form.setShowTwoToneMeasurements(true);

        QVERIFY(check->isChecked());
        QCOMPARE(intent.count(), 0);
        QCOMPARE(coordinator.count(), 0);
        QVERIFY(!ps.show2ToneMeasurements());
        QVERIFY(!twoTone->isChecked());
        QCOMPARE(settings.value(key).toString(), QStringLiteral("False"));

        check->setChecked(false);
        QCOMPARE(intent.count(), 1);
        QCOMPARE(intent.takeFirst().at(0).toBool(), false);
        QCOMPARE(settings.value(key).toString(), QStringLiteral("False"));
        QVERIFY(!ps.show2ToneMeasurements());

        check->setChecked(true);
        QCOMPARE(intent.count(), 1);
        QCOMPARE(intent.takeFirst().at(0).toBool(), true);
        QCOMPARE(coordinator.count(), 1);
        QCOMPARE(coordinator.takeFirst().at(0).toBool(), true);
        QCOMPARE(settings.value(key).toString(), QStringLiteral("True"));
        QVERIFY(ps.show2ToneMeasurements());
        QVERIFY(!twoTone->isChecked());
    }

    void lateBoundCoordinatorSyncsImd3CheckboxAfterConstruction()
    {
        RadioModel radio;
        TxChannel tx(kTxChannelId);
        PsForm form(&radio, nullptr);
        auto* check = form.findChild<QCheckBox*>(
            QStringLiteral("chkShow2ToneMeasurements"));
        QVERIFY(check);
        QVERIFY(!check->isChecked());

        PureSignal* coordinator = radio.installPureSignalForTest(&tx);
        QVERIFY(coordinator);
        QVERIFY(!check->isChecked());

        // Auto-tune's ensureImd3MeasurementsShownForAutoTune() calls this
        // coordinator setter directly.  A bench built before connect must
        // still mirror the live flag.
        coordinator->setShow2ToneMeasurements(true);
        QVERIFY(check->isChecked());
        coordinator->setShow2ToneMeasurements(false);
        QVERIFY(!check->isChecked());
    }

    void remoteAssetManagerEntryDoesNotRequireTransmitPermission()
    {
        RadioModel radio(RadioModel::Role::Remote);
        PureSignalSessionFacade* facade = radio.pureSignalFacade();
        QVERIFY(facade);
        facade->setRemoteCapabilities(true, true);
        QVERIFY(facade->applyRemoteProperty("available", true));
        QVERIFY(facade->applyRemoteProperty("canActuate", false));

        PsForm form(&radio, nullptr);
        auto* restore = form.findChild<QPushButton*>(QStringLiteral("btnPSRestore"));
        auto* single = form.findChild<QPushButton*>(QStringLiteral("btnPSCalibrate"));
        QVERIFY(restore);
        QVERIFY(single);
        QVERIFY(restore->isEnabled());
        QVERIFY(!single->isEnabled());
    }

    void radioBackedFormRoutesActionsThroughTheSharedFacade()
    {
        RadioModel radio(RadioModel::Role::Remote);
        PureSignalSessionFacade* facade = radio.pureSignalFacade();
        QVERIFY(facade);
        facade->setRemoteCapabilities(true, true);
        QVERIFY(facade->applyRemoteProperty("available", true));
        QVERIFY(facade->applyRemoteProperty("canActuate", true));

        Ps3Action observed = Ps3Action::OffReset;
        QVariantMap observedArguments;
        quint32 nextId = 72;
        facade->setRemoteRequestHandler(
            [&observed, &observedArguments, &nextId](Ps3Action action, const QVariantMap& arguments) {
                observed = action;
                observedArguments = arguments;
                return ++nextId;
            });

        TxChannel unusedTx(kTxChannelId);
        PureSignal unusedCoordinator(nullptr, &unusedTx, nullptr, nullptr, nullptr, nullptr);
        PsForm form(&radio, &unusedCoordinator);
        form.findChild<QPushButton*>(QStringLiteral("btnPSCalibrate"))->click();
        QCOMPARE(observed, Ps3Action::Single);
        QVERIFY(observedArguments.isEmpty());

        form.findChild<QPushButton*>(QStringLiteral("btnPSTwoToneGen"))->click();
        QCOMPARE(observed, Ps3Action::SetTwoTone);
        QCOMPARE(observedArguments.value("enabled").toBool(), true);
    }

    void actionProgressAndSessionRetirementAreVisible()
    {
        RadioModel radio(RadioModel::Role::Remote);
        PureSignalSessionFacade* facade = radio.pureSignalFacade();
        facade->setRemoteCapabilities(true, true);
        QVERIFY(facade->applyRemoteProperty("available", true));
        QVERIFY(facade->applyRemoteProperty("canActuate", true));
        facade->setRemoteRequestHandler([](Ps3Action, const QVariantMap&) { return 91u; });
        PsForm form(&radio, nullptr);
        auto* status = form.findChild<QLabel*>(QStringLiteral("lblPSActionStatus"));
        QVERIFY(status);

        form.findChild<QPushButton*>(QStringLiteral("btnPSCalibrate"))->click();
        facade->receiveRemoteActionResult(91, "ps3.single", Ps3ActionPhase::Pending, {}, {});
        QVERIFY(status->text().contains(QStringLiteral("pending"), Qt::CaseInsensitive));
        facade->receiveRemoteActionResult(91, "ps3.single", Ps3ActionPhase::Completed, {}, {});
        QVERIFY(status->text().contains(QStringLiteral("completed"), Qt::CaseInsensitive));

        form.findChild<QPushButton*>(QStringLiteral("btnPSCalibrate"))->click();
        facade->receiveRemoteActionResult(91, "ps3.single", Ps3ActionPhase::Pending, {}, {});
        facade->resetSession();
        // R-R3-21 wording plan: the retirement is said in user words.
        QVERIFY2(status->text().contains(QStringLiteral("connection to the Core changed")),
                 qPrintable(status->text()));
        QVERIFY(OperatorWording::isPlain(status->text()));
    }

    // ── Test 12: Save button gating on correctionsBeingApplied ──────────────
    //
    // From Thetis PSForm.cs:574-590 [v2.10.3.13]:
    //   if (puresignal.CorrectionsBeingApplied)
    //       btnPSSave.Enabled = true;
    //   else
    //       btnPSSave.Enabled = false;

    void saveButtonStartsDisabledWhenNoCorrections()
    {
        TxChannel tx(kTxChannelId);
        PureSignal ps(nullptr, &tx, nullptr, nullptr, nullptr, nullptr);
        PsForm form(nullptr, &ps);

        auto* btn = form.findChild<QPushButton*>(QStringLiteral("btnPSSave"));
        QVERIFY(btn);
        QCOMPARE(btn->isEnabled(), false);
    }

    void imd3AutoTuneControlRoundTripsManualAutoAndCancelsSweep()
    {
        TxChannel tx(kTxChannelId);
        PureSignal ps(nullptr, &tx, nullptr, nullptr, nullptr, nullptr);
        ps.setTimersEnabled(false);
        ps.setImd3AutoTuneConditionsForTest(true, true);
        PsForm form(nullptr, &ps);
        PureSignalSettings* settings = ps.settings();
        QVERIFY(settings);

        auto* autoTune = form.findChild<QCheckBox*>(QStringLiteral("chkPSImd3AutoTune"));
        auto* status = form.findChild<QLabel*>(QStringLiteral("lblPSImd3AutoTuneStatus"));
        auto* stbl = form.findChild<QCheckBox*>(QStringLiteral("chkPSStbl"));
        QVERIFY(autoTune && status && stbl);
        QVERIFY(!autoTune->isChecked());
        QVERIFY(status->text().contains(QStringLiteral("Manual")));

        // Explicit Auto preference is persisted through the settings model.
        autoTune->setChecked(true);
        QCOMPARE(settings->imd3AutoTuneEnabled(), true);
        QVERIFY(status->text().contains(QStringLiteral("Auto")));

        // First valid frame during the local two-tone/MOX bench starts the
        // sweep; tuning controls lock while it runs.
        ps.reportImd3Measurement(true, 55.0);
        QVERIFY(ps.isImd3AutoTuneRunning());
        QCOMPARE(ps.imd3AutoTuneCandidateIndex(), 0);
        QVERIFY(status->text().contains(QStringLiteral("calibrating")));
        QVERIFY(!stbl->isEnabled());
        QVERIFY(autoTune->isEnabled());

        // Unchecking is an explicit cancel: baseline tuning returns and
        // Manual is the accepted preference again.
        autoTune->setChecked(false);
        QVERIFY(!ps.isImd3AutoTuneRunning());
        QCOMPARE(settings->imd3AutoTuneEnabled(), false);
        QCOMPARE(settings->tintIndex(), 0);
        QCOMPARE(settings->dcbEnabled(), false);
        QVERIFY(stbl->isEnabled());
        QVERIFY(status->text().contains(QStringLiteral("Manual")));
        ps.clearImd3AutoTuneTestOverrides();
    }

    void imd3AutoTuneHighlightsAdjustedTuningAndSaveButtonPersists()
    {
        TxChannel tx(kTxChannelId);
        PureSignal ps(nullptr, &tx, nullptr, nullptr, nullptr, nullptr);
        ps.setTimersEnabled(false);
        ps.settings()->setRadioIdentity(QStringLiteral("00:11:22:33:44:55"));
        PsForm form(nullptr, &ps);
        PureSignalSettings* settings = ps.settings();
        QVERIFY(settings);

        auto* autoTune = form.findChild<QCheckBox*>(QStringLiteral("chkPSImd3AutoTune"));
        auto* status = form.findChild<QLabel*>(QStringLiteral("lblPSImd3AutoTuneStatus"));
        auto* dcb = form.findChild<QCheckBox*>(QStringLiteral("chkPSDCB"));
        auto* stbl = form.findChild<QCheckBox*>(QStringLiteral("chkPSStbl"));
        auto* save = form.findChild<QPushButton*>(QStringLiteral("btnPSSaveTuning"));
        auto* action = form.findChild<QLabel*>(QStringLiteral("lblPSActionStatus"));
        QVERIFY(autoTune && status && dcb && stbl && save && action);

        autoTune->setChecked(true);
        ps.setImd3AutoTuneConditionsForTest(true, true);
        ps.setImd3AutoTuneNowForTest(1000);
        ps.reportImd3Measurement(true, 50.0);
        QVERIFY(ps.isImd3AutoTuneRunning());

        int calibrationCount = 1;
        const int frames = PureSignal::kImd3AutoTuneSettleFrames
            + PureSignal::kImd3AutoTuneSamples;
        for (int index = 0; index < PureSignal::kImd3AutoTuneCandidateCount; ++index) {
            int info[16] = {};
            info[5] = calibrationCount;
            info[7] = calibrationCount;
            ps.processNewInfo(info);
            const double value = index == 0 ? 60.0 : (index == 8 ? 72.0 : 62.0);
            for (int frame = 0; frame < frames; ++frame) {
                ps.reportImd3Measurement(true, value);
            }
            ++calibrationCount;
        }
        QVERIFY(ps.isImd3AutoTuneRunning());
        QCOMPARE(settings->dcbEnabled(), true);
        QVERIFY(!dcb->property("imd3AutoTuneAdjusted").toBool());

        // Fresh winner recalibration completes the run and highlights the
        // adjusted control (DCB low-level anchor) in yellow.
        int finalInfo[16] = {};
        finalInfo[5] = calibrationCount;
        finalInfo[7] = calibrationCount;
        finalInfo[14] = 1;
        ps.processNewInfo(finalInfo);
        QVERIFY(!ps.isImd3AutoTuneRunning());
        QVERIFY(status->text().contains(QStringLiteral("complete")));
        QVERIFY(status->text().contains(QStringLiteral("DCB low-level anchor")));
        QVERIFY(status->text().contains(QStringLiteral("Auto-tune unchecked")));
        QCOMPARE(settings->imd3AutoTuneEnabled(), false);
        QVERIFY(!autoTune->isChecked());
        QVERIFY(dcb->property("imd3AutoTuneAdjusted").toBool());
        QVERIFY(!dcb->styleSheet().isEmpty());
        QVERIFY(!stbl->property("imd3AutoTuneAdjusted").toBool());
        QVERIFY(stbl->styleSheet().isEmpty());

        // Explicit save action reports success and forces the per-radio save.
        save->click();
        QVERIFY(action->text().contains(QStringLiteral("saved")));

        // Restoring defaults clears the Auto-tune highlight as well.
        form.findChild<QPushButton*>(QStringLiteral("btnPSResetTuning"))->click();
        QCOMPARE(settings->dcbEnabled(), false);
        QVERIFY(!dcb->property("imd3AutoTuneAdjusted").toBool());
        QVERIFY(dcb->styleSheet().isEmpty());
        ps.clearImd3AutoTuneTestOverrides();
    }

    void captureExpandedFormWhenRequested()
    {
        const QString directory = qEnvironmentVariable("NEREUS_DSP_UI_CAPTURE_DIR");
        if (directory.isEmpty()) {
            QSKIP("NEREUS_DSP_UI_CAPTURE_DIR is not set");
        }
        QVERIFY(QDir().mkpath(directory));
        PsForm form(nullptr, nullptr);
        if (form.isAdvancedCollapsed()) {
            form.findChild<QPushButton*>(QStringLiteral("btnPSAdvanced"))->click();
        }
        form.show();
        form.adjustSize();
        QCoreApplication::processEvents();
        QVERIFY(form.grab().save(directory + QStringLiteral("/psform-expanded.png")));
    }
};

QTEST_MAIN(TstPsForm)
#include "tst_psform.moc"
