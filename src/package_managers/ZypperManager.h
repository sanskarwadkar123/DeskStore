
#pragma once

#include "../core/PackageManager.h"

class ZypperManager : public PackageManager
{
public:
    ZypperManager() = default;

    ~ZypperManager() override = default;

    // Package manager information
    QString name() const override;

    bool isAvailable() const override;

    // Package detection
    bool isInstalled(
        const QString &packageName
    ) const override;

    QStringList installedPackages() const override;

    // Installation command
    PackageCommand installCommand(
        const QStringList &packages
    ) const override;

    // Removal command
    PackageCommand removeCommand(
        const QStringList &packages
    ) const override;

    // Repository metadata refresh
    PackageCommand updateCommand() const override;
};
