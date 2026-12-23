/*
    SPDX-License-Identifier: GPL-3.0-or-later
*/

#pragma once

#include <QProcess>
#include <QString>
#include <QStringList>

// Runs the howdy command for the root helper and tells how it really ended.
namespace CommandRun
{

enum class Outcome {
    Success,
    NotStarted,
    TimedOut,
    Failed,
};

struct Result {
    Outcome outcome;
    // what the command said about a failure, may be empty
    QString reason;
};

inline QString lastLine(const QString &text)
{
    const QStringList lines = text.split(QLatin1Char('\n'));
    for (auto line = lines.crbegin(); line != lines.crend(); ++line) {
        const QString trimmed = line->trimmed();
        if (!trimmed.isEmpty()) {
            return trimmed;
        }
    }
    return {};
}

// Howdy prints its errors on the standard output. When Python itself fails,
// the last line there is only the step before, the error ends the traceback.
inline QString failureReason(const QString &output, const QString &errors)
{
    if (errors.contains(QLatin1String("Traceback (most recent call last)"))) {
        return lastLine(errors);
    }
    const QString reason = lastLine(output);
    return reason.isEmpty() ? lastLine(errors) : reason;
}

inline Result run(const QString &command, const QStringList &arguments, const QByteArray &input, int timeoutMs)
{
    QProcess process;
    process.start(command, arguments);
    if (!process.waitForStarted()) {
        return { Outcome::NotStarted, {} };
    }
    // read when the command asks for it, or never
    process.write(input);
    process.closeWriteChannel();

    if (!process.waitForFinished(timeoutMs) && process.state() != QProcess::NotRunning) {
        process.kill();
        process.waitForFinished();
        return { Outcome::TimedOut, {} };
    }
    if (process.exitStatus() != QProcess::NormalExit || process.exitCode() != 0) {
        return { Outcome::Failed, failureReason(QString::fromLocal8Bit(process.readAllStandardOutput()),
                                                QString::fromLocal8Bit(process.readAllStandardError())) };
    }
    return { Outcome::Success, {} };
}

}
