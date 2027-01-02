// no-port-check: NereusSDR-original unit test for the start/exit script runner.

#include <QtTest/QtTest>
#include <QDir>
#include <QFile>
#include <QTemporaryDir>

#include "core/AppSettings.h"
#include "gui/ScriptRunner.h"

using namespace NereusSDR;

class TstScriptRunner : public QObject {
    Q_OBJECT
private slots:
    void init() { AppSettings::instance().clear(); }
    void stopScriptRunsOncePerAppExit();
};

void TstScriptRunner::stopScriptRunsOncePerAppExit()
{
    QTemporaryDir dir;
    QVERIFY(dir.isValid());
    const QString marker = QDir::toNativeSeparators(dir.filePath(QStringLiteral("stop-ran.txt")));
    const QString script = dir.filePath(QStringLiteral("stop-test.bat"));

    QFile bat(script);
    QVERIFY(bat.open(QIODevice::WriteOnly | QIODevice::Truncate));
    const QByteArray body = "@echo off\r\necho run>>\"" + marker.toUtf8() + "\"\r\n";
    QCOMPARE(bat.write(body), body.size());
    bat.close();

    AppSettings::instance().setValue(QStringLiteral("Scripts/StopEnabled"), true);
    AppSettings::instance().setValue(QStringLiteral("Scripts/StopPath"), script);

    ScriptRunner& runner = ScriptRunner::instance();
    runner.runStopScript();
    // The second attempt models closeEvent followed by aboutToQuit: the exit
    // script must not run twice and must not wait again.
    runner.runStopScript();

    QFile ran(marker);
    QVERIFY2(ran.open(QIODevice::ReadOnly), qPrintable(marker));
    QCOMPARE(ran.readAll().trimmed(), QByteArrayLiteral("run"));
}

QTEST_MAIN(TstScriptRunner)
#include "tst_script_runner.moc"
