// tests/tst_general_setup_options.cpp  (NereusSDR)
//
// Phase 3M-0 Task 13 — Options group box on Setup → General.
// no-port-check: test fixture — no Thetis attribution required.
//
// Verifies grpGeneralOptions contains chkPreventTXonDifferentBandToRX per
// Thetis setup.designer.cs:9050-9059 [v2.10.3.13].
// Note: tooltip is NereusSDR-original — Thetis has no tooltip on this control.

#include <QtTest>
#include <QGroupBox>
#include <QCheckBox>
#include <QScopeGuard>
#include "core/AppSettings.h"
#include "core/platform/ProcessPriority.h"
#include "gui/setup/GeneralOptionsPage.h"

using namespace NereusSDR;

class TestGeneralSetupOptions : public QObject
{
    Q_OBJECT
private slots:
    void preventTxOnDifferentBand_present_unchecked();
    void highPriorityOption_presentPersistsAndApplies();
};

void TestGeneralSetupOptions::preventTxOnDifferentBand_present_unchecked()
{
    // From Thetis setup.designer.cs:9050-9059 [v2.10.3.13]
    GeneralOptionsPage page(/*model=*/nullptr);
    auto* group = page.findChild<QGroupBox*>("grpGeneralOptions");
    QVERIFY2(group, "grpGeneralOptions not found");

    auto* chk = group->findChild<QCheckBox*>("chkPreventTXonDifferentBandToRX");
    QVERIFY2(chk, "chkPreventTXonDifferentBandToRX not found");
    QCOMPARE(chk->text(), QString("Prevent TX'ing on a different band to the RX band"));
    QCOMPARE(chk->isChecked(), false);
    // Tooltip is NereusSDR-original — Thetis has no tooltip on this control.
    QVERIFY2(!chk->toolTip().isEmpty(), "chkPreventTXonDifferentBandToRX must have a tooltip");
}

void TestGeneralSetupOptions::highPriorityOption_presentPersistsAndApplies()
{
    AppSettings& settings = AppSettings::instance();
    const QString key = QStringLiteral("GeneralHighPriority");
    const bool hadKey = settings.contains(key);
    const QVariant oldValue = settings.value(key);
    const auto cleanup = qScopeGuard([&settings, &key, hadKey, oldValue] {
        NereusSDR::setHighProcessPriority(false);
        if (hadKey) {
            settings.setValue(key, oldValue);
        } else {
            settings.remove(key);
        }
    });
    settings.setValue(key, QStringLiteral("False"));

    GeneralOptionsPage page(/*model=*/nullptr);
    auto* group = page.findChild<QGroupBox*>("grpGeneralOptions");
    QVERIFY2(group, "grpGeneralOptions not found");
    auto* chk = group->findChild<QCheckBox*>("chkGeneralHighPriority");
    QVERIFY2(chk, "chkGeneralHighPriority not found in General Options");
    QCOMPARE(chk->property("nereusSetupId").toString(),
             QStringLiteral("general.options.highPriority"));
    QVERIFY(!chk->isChecked());
    QVERIFY2(chk->toolTip().contains(QStringLiteral("CPU"))
                 && chk->toolTip().contains(QStringLiteral("GPU")),
             "high priority option tooltip must name both CPU and GPU");

    chk->setChecked(true);
    QCOMPARE(settings.value(key).toString(), QStringLiteral("True"));
#ifdef Q_OS_WIN
    const NereusSDR::ProcessPriorityStatus status =
        NereusSDR::queryProcessPriorityStatus();
    QVERIFY2(status.cpuHigh, qPrintable(status.detail));
    if (status.gpuSupported) {
        QVERIFY2(status.gpuHigh, qPrintable(status.detail));
    }
#endif

    chk->setChecked(false);
    QCOMPARE(settings.value(key).toString(), QStringLiteral("False"));
#ifdef Q_OS_WIN
    const NereusSDR::ProcessPriorityStatus cleared =
        NereusSDR::queryProcessPriorityStatus();
    QVERIFY2(!cleared.cpuHigh, qPrintable(cleared.detail));
    if (cleared.gpuSupported) {
        QVERIFY2(!cleared.gpuHigh, qPrintable(cleared.detail));
    }
#endif
}

QTEST_MAIN(TestGeneralSetupOptions)
#include "tst_general_setup_options.moc"
