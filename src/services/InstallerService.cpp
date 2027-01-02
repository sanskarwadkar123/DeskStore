
#include "InstallerService.h"

// Constructor
InstallerService::InstallerService(QObject *parent)
    : QObject(parent)
{
}

// Prepare installation
InstallationPlan InstallerService::prepareInstall(
    const DesktopEnvironment &environment,
    const QString &distribution,
    const PackageManager &manager) const
{
    return prepareOperation(
        InstallOperation::Install,
        environment,
        distribution,
        manager
    );
}

// Prepare removal
InstallationPlan InstallerService::prepareRemove(
    const DesktopEnvironment &environment,
    const QString &distribution,
    const PackageManager &manager) const
{
    return prepareOperation(
        InstallOperation::Remove,
        environment,
        distribution,
        manager
    );
}

// Common operation planning
InstallationPlan InstallerService::prepareOperation(
    InstallOperation operation,
    const DesktopEnvironment &environment,
    const QString &distribution,
    const PackageManager &manager) const
{
    InstallationPlan plan;

    plan.operation = operation;
    plan.environmentId = environment.id;
    plan.environmentName = environment.name;
    plan.distribution = distribution.trimmed().toLower();
    plan.packageManager = manager.name();
    plan.requiresPrivileges = true;

    // Validate desktop environment
    if (!environment.isValid())
    {
        plan.errorMessage =
            "Invalid desktop environment.";

        return plan;
    }

    // Validate distribution
    if (plan.distribution.isEmpty())
    {
        plan.errorMessage =
            "Distribution name is empty.";

        return plan;
    }

    // Check distribution compatibility
    if (!environment.supportsDistribution(
            plan.distribution))
    {
        plan.errorMessage =
            "Desktop environment is not supported "
            "on this distribution.";

        return plan;
    }

    // Identify expected package manager
    QString expectedManager;

    const QString distro = plan.distribution;

    if (distro == "ubuntu" ||
        distro == "debian" ||
        distro == "linuxmint" ||
        distro == "zorin" ||
        distro == "pop")
    {
        expectedManager = "APT";
    }
    else if (distro == "arch" ||
             distro == "endeavouros" ||
             distro == "manjaro" ||
             distro == "cachyos")
    {
        expectedManager = "Pacman";
    }
    else if (distro == "fedora" ||
             distro == "rhel" ||
             distro == "rocky" ||
             distro == "almalinux")
    {
        expectedManager = "DNF";
    }
    else if (distro == "opensuse" || distro == "opensuse-plasma5" ||
             distro == "opensuse-leap" ||
             distro == "opensuse-tumbleweed")
    {
        expectedManager = "Zypper";
    }
    else
    {
        plan.errorMessage =
            "Unsupported Linux distribution.";

        return plan;
    }

    // Prevent package manager mismatch
    if (manager.name().compare(
            expectedManager,
            Qt::CaseInsensitive) != 0)
    {
        plan.errorMessage =
            "Package manager does not match "
            "the selected distribution.";

        return plan;
    }

    // Get required packages
    plan.packages =
        environment.packagesForDistribution(
            plan.distribution
        );

    // Check whether packages are available in catalog
    if (plan.packages.isEmpty())
    {
        plan.errorMessage =
            "No packages defined for this distribution.";

        return plan;
    }

    // Remove duplicate package names
    plan.packages.removeDuplicates();

    // Generate package manager command
    switch (operation)
    {
        case InstallOperation::Install:

            plan.command =
                manager.installCommand(plan.packages);

            break;

        case InstallOperation::Remove:

            plan.command =
                manager.removeCommand(plan.packages);

            break;

        default:

            plan.errorMessage =
                "Unsupported installation operation.";

            return plan;
    }

    // Validate generated command
    if (plan.command.program.isEmpty() ||
        plan.command.arguments.isEmpty())
    {
        plan.errorMessage =
            "Failed to generate a valid "
            "package manager command.";

        return plan;
    }

    // Planning completed successfully
    plan.valid = true;
    plan.errorMessage.clear();

    return plan;
}
