
#pragma once

#include "../core/PackageManager.h"

class PacmanManager : public PackageManager
{
public:
    PacmanManager() = default;

    ~PacmanManager() override = default;

    // Package manager information
    QString name() const override;

    bool isAvailable() const override;

    // Package detection
    bool isInstalled(
        const QString &packageName
    ) const override;

    QStringList installedPackages() const override;
    QStringList groupMembers(const QString &group) const;

    // Prepare installation command
    PackageCommand installCommand(
        const QStringList &packages
    ) const override;

    // Prepare removal command
    PackageCommand removeCommand(
        const QStringList &packages
    ) const override;

    // Prepare safe system update command
    PackageCommand updateCommand() const override;
};
