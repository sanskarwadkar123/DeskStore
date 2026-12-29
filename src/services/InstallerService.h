
#pragma once

#include <QObject>
#include <QString>
#include <QStringList>

#include "../core/PackageManager.h"
#include "../models/DesktopEnvironment.h"

enum class InstallOperation
{
    Install,
    Remove
};

struct InstallationPlan
{
    bool valid = false;

    InstallOperation operation =
        InstallOperation::Install;

    QString environmentId;
    QString environmentName;

    QString distribution;
    QString packageManager;

    QStringList packages;

    PackageCommand command;

    QString errorMessage;

    bool requiresPrivileges = true;
};

class InstallerService : public QObject
{
    Q_OBJECT

public:
    explicit InstallerService(
        QObject *parent = nullptr
    );

    InstallationPlan prepareInstall(
        const DesktopEnvironment &environment,
        const QString &distribution,
        const PackageManager &manager
    ) const;

    InstallationPlan prepareRemove(
        const DesktopEnvironment &environment,
        const QString &distribution,
        const PackageManager &manager
    ) const;

private:
    InstallationPlan prepareOperation(
        InstallOperation operation,
        const DesktopEnvironment &environment,
        const QString &distribution,
        const PackageManager &manager
    ) const;
};
