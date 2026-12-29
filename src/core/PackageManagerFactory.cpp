
#include "PackageManagerFactory.h"

#include "../package_managers/AptManager.h"
#include "../package_managers/PacmanManager.h"
#include "../package_managers/DnfManager.h"
#include "../package_managers/ZypperManager.h"

// Create a specific package manager
std::unique_ptr<PackageManager>
PackageManagerFactory::create(
    const QString &managerName
)
{
    const QString name =
        managerName.trimmed().toLower();

    if (name == "apt")
    {
        return std::make_unique<AptManager>();
    }

    if (name == "pacman")
    {
        return std::make_unique<PacmanManager>();
    }

    if (name == "dnf")
    {
        return std::make_unique<DnfManager>();
    }

    if (name == "zypper")
    {
        return std::make_unique<ZypperManager>();
    }

    return nullptr;
}

// Automatically detect the package manager
std::unique_ptr<PackageManager>
PackageManagerFactory::detect(
    const SystemDetector &systemDetector
)
{
    // Reject unsupported operating systems
    if (!systemDetector.isLinux())
    {
        return nullptr;
    }

    auto manager = create(systemDetector.packageManager());

    // Verify package manager availability
    if (!manager || !manager->isAvailable())
    {
        return nullptr;
    }

    return manager;
}

// Return all supported package managers
QStringList PackageManagerFactory::supportedManagers()
{
    return {
        "APT",
        "Pacman",
        "DNF",
        "Zypper"
    };
}

// Check whether a package manager is supported
bool PackageManagerFactory::isSupported(
    const QString &managerName
)
{
    return supportedManagers().contains(
        managerName.trimmed(),
        Qt::CaseInsensitive
    );
}
