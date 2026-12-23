/*
    SPDX-FileCopyrightText: 2023-2024 Anton Golubev <golubevan@altlinux.org>

    SPDX-License-Identifier: GPL-3.0-or-later
*/

#include "auth_helper.h"
#include "config.h"

#include <QFile>
#include <QSaveFile>
#include <KAuth/HelperSupport>
#include <KLocalizedString>
#include <pwd.h>

#include "commandrun.h"
#include "helpertimeouts.h"
#include "iniedit.h"

KAuth::ActionReply AuthHelper::addfacemodel(const QVariantMap &args)
{
    QString modelName = args[QStringLiteral("modelName")].toString();
    QStringList params{ QStringLiteral("add") };

    if (modelName.length() == 0) {
        params.append(QStringLiteral("-y"));
    }

    return invokeForCallingUser(params, modelName);
}

KAuth::ActionReply AuthHelper::removefacemodel(const QVariantMap &args)
{
    // a number and nothing else, howdy would take "--" or "-h" for an option
    bool validId = false;
    const uint modelID = args[QStringLiteral("modelID")].toUInt(&validId);
    if (!validId) {
        return error(i18n("Invalid face model"));
    }
    QStringList params{ QStringLiteral("remove"), QString::number(modelID), QStringLiteral("-y") };
    return invokeForCallingUser(params);
}

KAuth::ActionReply AuthHelper::addotherfacemodel(const QVariantMap &args)
{
    QString userName = args[QStringLiteral("userName")].toString();
    QString modelName = args[QStringLiteral("modelName")].toString();
    QStringList params{ QStringLiteral("add") };

    if (modelName.length() == 0) {
        params.append(QStringLiteral("-y"));
    }

    return invokeForUser(userName, params, modelName);
}

KAuth::ActionReply AuthHelper::removeotherfacemodel(const QVariantMap &args)
{
    QString userName = args[QStringLiteral("userName")].toString();
    // a number and nothing else, howdy would take "--" or "-h" for an option
    bool validId = false;
    const uint modelID = args[QStringLiteral("modelID")].toUInt(&validId);
    if (!validId) {
        return error(i18n("Invalid face model"));
    }
    QStringList params{ QStringLiteral("remove"), QString::number(modelID), QStringLiteral("-y") };
    return invokeForUser(userName, params);
}

KAuth::ActionReply AuthHelper::saveconfig(const QVariantMap &args)
{
    if (KAuth::HelperSupport::isStopped()) {
        return KAuth::ActionReply::HelperErrorReply();
    }
    KAuth::ActionReply errorReply = KAuth::ActionReply::HelperErrorReply();

    IniEdit::Changes changes;

    for (auto i = args.constBegin() ; i != args.constEnd() ; ++i)
    {
        QStringList lst = i.key().split(QLatin1Char('/'));
        if (lst.size() != 2)
        {
            errorReply.setErrorDescription(i18n("Invalid key format: %1", i.key()));
            return errorReply;
        }

        const QByteArray value = i.value().toString().toUtf8();
        // a line break would let a value add settings of its own
        if (value.contains('\n') || value.contains('\r') || i.key().contains(QLatin1Char('\n')))
        {
            errorReply.setErrorDescription(i18n("Invalid key format: %1", i.key()));
            return errorReply;
        }

        changes[lst[0].toUtf8()][lst[1].toUtf8()] = value;
    }

    // The file is read again here: only the changed values are written, over
    // whatever it holds by now
    QFile current(QStringLiteral(HOWDY_CONFIG_FILE));
    if (!current.open(QIODevice::ReadOnly)) {
        errorReply.setErrorDescription(i18n("Failed to write configuration file on disk"));
        return errorReply;
    }
    const QByteArray before = current.readAll();
    current.close();

    const QByteArray after = IniEdit::withValues(before, changes);
    if (after == before) {
        return KAuth::ActionReply::SuccessReply();
    }

    // replaces the file in one step and keeps its permissions
    QSaveFile file(QStringLiteral(HOWDY_CONFIG_FILE));
    if (!file.open(QIODevice::WriteOnly) || file.write(after) != after.size() || !file.commit()) {
        errorReply.setErrorDescription(i18n("Failed to write configuration file on disk"));
        return errorReply;
    }

    return KAuth::ActionReply::SuccessReply();
}

KAuth::ActionReply AuthHelper::error(QString errorText) {
    auto errorReplyAction = KAuth::ActionReply::HelperErrorReply();
    errorReplyAction.setErrorDescription(errorText);
    return errorReplyAction;
}

KAuth::ActionReply AuthHelper::invokeForUser(QString userName, QStringList params, QString message)
{
    if (KAuth::HelperSupport::isStopped()) {
        return KAuth::ActionReply::HelperErrorReply();
    }

    params.append(QStringLiteral("--user"));
    params.append(userName);

    // Absolute path: the helper is started by D-Bus with an almost empty
    // environment, and a PATH lookup as root is not wanted anyway.
    const auto result = CommandRun::run(QStringLiteral(HOWDY_COMMAND), params, message.toUtf8(), HelperTimeouts::HOWDY_MS);

    switch (result.outcome) {
    case CommandRun::Outcome::Success:
        return KAuth::ActionReply::SuccessReply();
    case CommandRun::Outcome::NotStarted:
        return error(i18n("Howdy is not installed correctly"));
    case CommandRun::Outcome::TimedOut:
        return error(i18n("Howdy took too long and was stopped"));
    case CommandRun::Outcome::Failed:
        break;
    }
    return error(result.reason.isEmpty() ? i18n("Howdy stopped without giving a reason") : result.reason);
}

KAuth::ActionReply AuthHelper::invokeForCallingUser(QStringList params, QString message)
{
    int uid = KAuth::HelperSupport::callerUid();

    auto pw = getpwuid(uid);
    QString userName;
    if (!pw || strlen(pw->pw_name) == 0) {
        return error(i18n("Unable to get user data"));
    } else {
        userName = QLatin1String(pw->pw_name);
    }

    return invokeForUser(userName, params, message);
}

KAUTH_HELPER_MAIN("org.kde.kcontrol.kcmhowdy", AuthHelper)
