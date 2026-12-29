
#pragma once

#include "../core/PackageManager.h"

class AptManager : public PackageManager
{
public:
    AptManager() = default;

    ~AptManager() override = default;

    // Package manager information
    QString name() const override;

    bool isAvailable() const override;

    // Package detection
    bool isInstalled(
        const QString &packageName
    ) const override;

    QStringList installedPackages() const override;

    // Prepare installation command
    PackageCommand installCommand(
        const QStringList &packages
    ) const override;

    // Prepare removal command
    PackageCommand removeCommand(
        const QStringList &packages
    ) const override;

    // Prepare package database refresh command
    PackageCommand updateCommand() const override;
};
