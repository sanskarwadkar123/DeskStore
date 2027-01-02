#pragma once

#include <QString>
#include <QStringList>
#include <QByteArray>
#include "../core/PackageManager.h"

namespace PackageOperationPolicy
{
    QStringList targets(const QString &distribution, const QString &id);
    bool validTarget(const QString &name);
    bool archGroup(const QString &distribution, const QString &target);
    QStringList newlyInstalled(const QStringList &requested, const QStringList &before,
                               const QStringList &after);
    QStringList removable(const QStringList &owned, const QStringList &installed);
    PackageCommand installCommand(const QString &distribution, const QStringList &packages);
    PackageCommand removeCommand(const QString &distribution, const QStringList &packages);
    bool transactionSucceeded(const QString &program, int exitCode);
    QString installationStatus(const QStringList &required, const QStringList &installed);
    bool trustedExecutable(const QString &path);
    inline const QString helperPath = QStringLiteral("/usr/libexec/deskstore-helper");
    inline const QByteArray authorizedMarker = "DESKSTORE_AUTHORIZED_V1";
}
