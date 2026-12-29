
#include "DnfManager.h"

// Package manager name
QString DnfManager::name() const
{
    return "DNF";
}

// Check DNF and RPM availability
bool DnfManager::isAvailable() const
{
    return isLinuxPlatform()
        && !findExecutable("dnf").isEmpty()
        && !findExecutable("rpm").isEmpty();
}

// Check whether a package is installed
bool DnfManager::isInstalled(
    const QString &packageName
) const
{
    if (!isAvailable())
        return false;

    if (!isValidPackageName(packageName))
        return false;

    PackageQueryResult result = runQuery(
        "rpm",
        {
            "-q",
            "--queryformat",
            "%{NAME}\n",
            "--",
            packageName
        }
    );

    if (!result.success)
        return false;

    return result.output.split(
        '\n',
        Qt::SkipEmptyParts
    ).contains(packageName);
}

// Get all installed packages
QStringList DnfManager::installedPackages() const
{
    if (!isAvailable())
        return {};

    PackageQueryResult result = runQuery(
        "rpm",
        {
            "-qa",
            "--queryformat",
            "%{NAME}\n"
        }
    );

    if (!result.success)
        return {};

    QStringList packages;

    const QStringList lines = result.output.split(
        '\n',
        Qt::SkipEmptyParts
    );

    for (const QString &line : lines)
    {
        const QString packageName = line.trimmed();

        if (isValidPackageName(packageName))
        {
            packages.append(packageName);
        }
    }

    packages.removeDuplicates();
    packages.sort();

    return packages;
}

// Prepare installation command
PackageCommand DnfManager::installCommand(
    const QStringList &packages
) const
{
    if (!validatePackages(packages))
        return {};

    PackageCommand command;

    command.program = "dnf";

    command.arguments = {
        "install",
        "--"
    };

    command.arguments.append(packages);

    return command;
}

// Prepare removal command
PackageCommand DnfManager::removeCommand(
    const QStringList &packages
) const
{
    if (!validatePackages(packages))
        return {};

    PackageCommand command;

    command.program = "dnf";

    command.arguments = {
        "remove",
        "--"
    };

    command.arguments.append(packages);

    return command;
}

// Refresh repository metadata
PackageCommand DnfManager::updateCommand() const
{
    PackageCommand command;

    command.program = "dnf";

    command.arguments = {
        "makecache",
        "--refresh"
    };

    return command;
}
