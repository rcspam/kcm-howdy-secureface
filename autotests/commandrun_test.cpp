/*
    SPDX-License-Identifier: GPL-3.0-or-later
*/

#include <QElapsedTimer>
#include <QTest>

#include "commandrun.h"

using CommandRun::Outcome;

class CommandRunTest : public QObject
{
    Q_OBJECT

    static CommandRun::Result shell(const char *script, const QByteArray &input = {}, int timeoutMs = 10000)
    {
        return CommandRun::run(QStringLiteral("/bin/sh"), { QStringLiteral("-c"), QString::fromLatin1(script) }, input, timeoutMs);
    }

private Q_SLOTS:
    void success()
    {
        QCOMPARE(shell("echo Scan complete").outcome, Outcome::Success);
        QCOMPARE(shell("exit 0").outcome, Outcome::Success);
    }

    void passesTheModelName()
    {
        QCOMPARE(shell("sleep 0.2; read name; test \"$name\" = 'with glasses'", "with glasses").outcome, Outcome::Success);
        // a command that never reads it is fine too
        QCOMPARE(shell("exit 0", "with glasses").outcome, Outcome::Success);
    }

    void missingCommand()
    {
        QCOMPARE(CommandRun::run(QStringLiteral("/nonexistent/howdy"), {}, {}, 1000).outcome, Outcome::NotStarted);
    }

    // a scan cut by the timeout used to be reported as a success
    void timeoutIsNotASuccess()
    {
        QElapsedTimer timer;
        timer.start();
        QCOMPARE(shell("echo hi; exec sleep 20", {}, 300).outcome, Outcome::TimedOut);
        QVERIFY(timer.elapsed() < 5000);
    }

    void crashIsNotASuccess()
    {
        QCOMPARE(shell("kill -9 $$").outcome, Outcome::Failed);
    }

    void tellsHowdysReason()
    {
        const auto result = shell("echo 'Adding face model'; echo; echo 'No face detected, aborting'; exit 1");
        QCOMPARE(result.outcome, Outcome::Failed);
        QCOMPARE(result.reason, QStringLiteral("No face detected, aborting"));
        // no newline at the end, no output at all
        QCOMPARE(shell("printf oops; exit 1").reason, QStringLiteral("oops"));
        QCOMPARE(shell("exit 1").reason, QString());
        // warnings of OpenCV do not hide it
        QCOMPARE(shell("echo 'No face'; echo '[ WARN:0] VIDEOIO' >&2; exit 1").reason, QStringLiteral("No face"));
    }

    void tellsPythonsError()
    {
        const auto result = shell("echo 'Please look straight into the camera';"
                                  "printf 'Traceback (most recent call last):\\n  File x\\nImportError: no dlib\\n' >&2; exit 1");
        QCOMPARE(result.reason, QStringLiteral("ImportError: no dlib"));
    }
};

QTEST_GUILESS_MAIN(CommandRunTest)

#include "commandrun_test.moc"
