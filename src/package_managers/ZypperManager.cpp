
#include "ZypperManager.h"

// Package manager name
QString ZypperManager::name() const
{
    return "Zypper";
}

// Check Zypper and RPM availability
bool ZypperManager::isAvailable() const
{
    return isLinuxPlatform()
        && !findExecutable("zypper").isEmpty()
        && !findExecutable("rpm").isEmpty();
}

// Check whether a package is installed
bool ZypperManager::isInstalled(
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
QStringList ZypperManager::installedPackages() const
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
PackageCommand ZypperManager::installCommand(
    const QStringList &packages
) const
{
    if (!validatePackages(packages))
        return {};

    // Reject Zypper action suffixes
    for (const QString &package : packages)
    {
        if (package.endsWith('+') ||
            package.endsWith('-'))
        {
            return {};
        }
    }

    PackageCommand command;

    command.program = "zypper";

    command.arguments = {
        "install",
        "--"
    };

    command.arguments.append(packages);

    return command;
}

// Prepare removal command
PackageCommand ZypperManager::removeCommand(
    const QStringList &packages
) const
{
    if (!validatePackages(packages))
        return {};

    for (const QString &package : packages)
    {
        if (package.endsWith('+') ||
            package.endsWith('-'))
        {
            return {};
        }
    }

    PackageCommand command;

    command.program = "zypper";

    command.arguments = {
        "remove",
        "--"
    };

    command.arguments.append(packages);

    return command;
}

// Refresh repositories
PackageCommand ZypperManager::updateCommand() const
{
    PackageCommand command;

    command.program = "zypper";
    command.arguments = {"refresh"};

    return command;
}
