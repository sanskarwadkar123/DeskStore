
#pragma once

#include <QString>
#include <QStringList>
#include <memory>

#include "PackageManager.h"
#include "SystemDetector.h"

class PackageManagerFactory
{
public:

    // Create a specific package manager
    static std::unique_ptr<PackageManager> create(
        const QString &managerName
    );

    // Automatically detect and create
    // the system package manager
    static std::unique_ptr<PackageManager> detect(
        const SystemDetector &systemDetector
    );

    // List supported package managers
    static QStringList supportedManagers();

    // Check whether a manager is supported
    static bool isSupported(
        const QString &managerName
    );
};
