// no-port-check: test file. Verifies the status-tile PA display smoothing
// (PaReadingSmoother / PaRowDisplay, adapted from J.J. Boyd's upstream PR
// #918 / WD5Y #915) and that RadioModel telemetry stays raw.
#include <QtTest/QtTest>
#include <QSignalSpy>

#include "core/AppSettings.h"
#include "core/CalibrationController.h"
#include "core/ConnectionState.h"
#include "core/HpsdrModel.h"
#include "core/PaTelemetryScaling.h"
#include "gui/widgets/PaReadingSmoother.h"
#include "gui/widgets/PaRowDisplay.h"
#include "models/RadioModel.h"

using namespace NereusSDR;

class TstPaReadingSmoother : public QObject {
    Q_OBJECT

private slots:
    void initTestCase() { AppSettings::instance().clear(); }
    void init()         { AppSettings::instance().clear(); }

    void firstSampleExactAndTimeWeightedResponse()
    {
        PaReadingSmoother s;
        constexpr qint64 kMs = 1000LL * 1000;
        const qint64 t0 = 1000 * kMs;

        QVERIFY(!s.initialized());
        QCOMPARE(s.smooth(10.0, t0), 10.0);
        QVERIFY(s.initialized());

        // One time constant (250 ms), with the sparse-frame snap disabled so
        // the single 250 ms step exercises the EMA itself.
        const double afterTau = s.smooth(20.0, t0 + 250 * kMs,
                                         PaReadingSmoother::kDefaultTimeConstantNs, 0);
        const double expected = 10.0 + (1.0 - std::exp(-1.0)) * 10.0;
        QVERIFY2(qAbs(afterTau - expected) < 1e-9,
                 qPrintable(QString::number(afterTau, 'f', 9)));

        // A steady input reads true (no bias).
        const double atTau = afterTau;
        const double steady = s.smooth(20.0, t0 + 500 * kMs);
        QVERIFY(steady > atTau);
        const double settled = s.smooth(20.0, t0 + 10000 * kMs);
        QVERIFY2(qAbs(settled - 20.0) < 1e-9,
                 qPrintable(QString::number(settled, 'f', 9)));
    }

    void sparseFramesSnapAndResetIsInstant()
    {
        PaReadingSmoother s;
        constexpr qint64 kMs = 1000LL * 1000;
        const qint64 t0 = 1000 * kMs;
        s.smooth(10.0, t0);
        s.smooth(20.0, t0 + 10 * kMs);

        // A gap longer than 50 ms has no dense stream to average (RX frames
        // are ~200 ms apart): snap so unkey never leaves a stale keyed value.
        QCOMPARE(s.smooth(3.0, t0 + 10 * kMs + 51 * kMs), 3.0);
        QCOMPARE(s.smooth(7.0, t0 + 10 * kMs + 102 * kMs), 7.0);

        s.reset();
        QVERIFY(!s.initialized());
        QCOMPARE(s.smooth(42.0, 1 * kMs), 42.0);
    }

    // From J.J. Boyd's PR #918 (codex/wd5y-pa-tile): the per-window display
    // paces dense telemetry at 10 Hz and paints the latest sample.
    void burstPaintsLatestAndKeepsTheMinimumInterval()
    {
        QList<qint64> paints;
        QList<PaRowDisplay::Sample> rows;
        QElapsedTimer clock;
        clock.start();
        PaRowDisplay display(this, [&](const PaRowDisplay::Sample& row) {
            paints.append(clock.elapsed());
            rows.append(row);
        });
        display.submit({12.0, 1.0, {}, false});
        QCOMPARE(rows.size(), 1);
        QCOMPARE(rows.first().volts, std::optional<double>(12.0));
        QCOMPARE(rows.first().amps, std::optional<double>(1.0));
        for (int i = 0; i < 100; ++i) {
            display.submit({13.8, 2.5, {}, false});
        }
        QCOMPARE(paints.size(), 1);
        QTRY_COMPARE(paints.size(), 2);
        QCOMPARE(rows.last().volts, std::optional<double>(13.8));
        QCOMPARE(rows.last().amps, std::optional<double>(2.5));
        // A change right after the timer fires still has to wait.
        display.submit({13.6, 0.0, {}, false});
        QCOMPARE(paints.size(), 2);
        QTRY_COMPARE(paints.size(), 3);
        QCOMPARE(rows.last().volts, std::optional<double>(13.6));
        QCOMPARE(rows.last().amps, std::optional<double>(0.0));
        QVERIFY(paints[1] - paints[0] >= 99);
        QVERIFY(paints[2] - paints[1] >= 99);
    }

    // From J.J. Boyd's PR #918: source/availability changes clear at once
    // and cancel a pending paint.
    void sourceChangesCancelPendingPaints()
    {
        QList<PaRowDisplay::Sample> rows;
        PaRowDisplay display(this, [&](const PaRowDisplay::Sample& row) { rows.append(row); });
        display.submit({50.0, 2.5, {}, false});
        display.submit({51.0, 3.0, {}, false});
        display.submit({13.8, {}, {}, true});
        QCOMPARE(rows.size(), 2);
        QVERIFY(rows.last().supply);
        QCOMPARE(rows.last().volts, std::optional<double>(13.8));
        QVERIFY(!rows.last().amps);
        display.submit({13.6, {}, {}, true});
        display.submit({});
        QVERIFY(!rows.last().volts);
        display.submit({{}, {}, 42.5, false});
        QCOMPARE(rows.last().celsius, std::optional<double>(42.5));
        display.submit({{}, {}, 44.0, false});
        display.reset();
        display.submit({{}, {}, 35.0, false});
        QCOMPARE(rows.last().celsius, std::optional<double>(35.0));
        const auto count = rows.size();
        QTest::qWait(150);
        QCOMPARE(rows.size(), count);
    }

    // The model keeps raw telemetry for logs, Core telemetry, calibration
    // and protection; smoothing belongs to the status tile's display copy.
    void radioModelKeepsRawTelemetry()
    {
        RadioModel model;
        model.setBoardForTest(HPSDRHW::Saturn);
        model.setHpsdrModelForTest(HPSDRModel::ANAN_G2);
        model.setConnectionStateForTest(ConnectionState::Connected);
        auto& cal = model.calibrationControllerMutable();
        cal.setPaCurrentSensitivity(100.0);
        cal.setPaCurrentOffset(330.0);

        constexpr qint64 kMs = 1000LL * 1000;
        const qint64 t0 = 1000 * kMs;
        model.setPaTelemetryNowNsForTest(t0);
        model.handlePaTelemetryForTest(0, 0, 0, 558, 1000, 0);

        const double a0 = convertToAmps(HPSDRModel::ANAN_G2, 1000.0, 330.0, 100.0);
        RadioModel::PaReadings readings = model.paReadings();
        QVERIFY(readings.paCurrentAmps);
        QVERIFY2(qAbs(*readings.paCurrentAmps - a0) < 1e-6,
                 qPrintable(QString::number(*readings.paCurrentAmps, 'f', 6)));

        // Dense keyed stream: the model reports the new raw sample at once.
        QSignalSpy changed(&model, &RadioModel::paReadingsChanged);
        model.setPaTelemetryNowNsForTest(t0 + 1 * kMs);
        model.handlePaTelemetryForTest(0, 0, 0, 600, 1200, 0);
        const double a1Raw = convertToAmps(HPSDRModel::ANAN_G2, 1200.0, 330.0, 100.0);
        readings = model.paReadings();
        QVERIFY(readings.paCurrentAmps);
        QVERIFY2(qAbs(*readings.paCurrentAmps - a1Raw) < 1e-6,
                 qPrintable(QString::number(*readings.paCurrentAmps, 'f', 6)));
        QVERIFY(changed.count() >= 1);
        changed.clear();

        // Calibration edits change the conversion immediately, with no EMA
        // state to reset.
        cal.setPaCurrentSensitivity(50.0);
        model.setPaTelemetryNowNsForTest(t0 + 63 * kMs);
        model.handlePaTelemetryForTest(0, 0, 0, 540, 800, 0);
        readings = model.paReadings();
        QVERIFY(readings.paCurrentAmps);
        const double calibrated = convertToAmps(HPSDRModel::ANAN_G2, 800.0, 330.0, 50.0);
        QVERIFY2(qAbs(*readings.paCurrentAmps - calibrated) < 1e-6,
                 qPrintable(QString::number(*readings.paCurrentAmps, 'f', 6)));
    }
};

QTEST_GUILESS_MAIN(TstPaReadingSmoother)
#include "tst_pa_reading_smoother.moc"
