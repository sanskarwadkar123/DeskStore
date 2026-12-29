
#include "AptManager.h"

#include <QRegularExpression>

// APT package name validation
static bool isValidAptPackage(const QString &package)
{
    static const QRegularExpression pattern(
        "\\A[a-z0-9][a-z0-9+.-]+\\z"
    );

    return pattern.match(package).hasMatch()
        && !package.endsWith('+')
        && !package.endsWith('-');
}

// Package manager name
QString AptManager::name() const
{
    return "APT";
}

// Check APT availability
bool AptManager::isAvailable() const
{
    return isLinuxPlatform()
        && !findExecutable("apt-get").isEmpty()
        && !findExecutable("dpkg-query").isEmpty();
}

// Check whether a package is installed
bool AptManager::isInstalled(
    const QString &packageName
) const
{
    if (!isAvailable())
        return false;

    if (!isValidAptPackage(packageName))
        return false;

    PackageQueryResult result = runQuery(
        "dpkg-query",
        {
            "-W",
            "-f=${Status}",
            "--",
            packageName
        }
    );

    return result.success
        && result.output == "install ok installed";
}

// Get all installed packages
QStringList AptManager::installedPackages() const
{
    if (!isAvailable())
        return {};

    PackageQueryResult result = runQuery(
        "dpkg-query",
        {
            "-W",
            "-f=${Package}\t${Status}\n"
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
        const QStringList fields = line.split('\t');

        if (fields.size() != 2)
            continue;

        const QString packageName =
            fields.at(0).trimmed();

        const QString status =
            fields.at(1).trimmed();

        if (status == "install ok installed")
        {
            packages.append(packageName);
        }
    }

    packages.removeDuplicates();
    packages.sort();

    return packages;
}

// Prepare installation command
PackageCommand AptManager::installCommand(
    const QStringList &packages
) const
{
    if (!validatePackages(packages))
        return {};

    for (const QString &package : packages)
    {
        if (!isValidAptPackage(package))
            return {};
    }

    PackageCommand command;

    command.program = "apt-get";
    command.arguments = {"install", "--"};

    command.arguments.append(packages);

    return command;
}

// Prepare removal command
PackageCommand AptManager::removeCommand(
    const QStringList &packages
) const
{
    if (!validatePackages(packages))
        return {};

    for (const QString &package : packages)
    {
        if (!isValidAptPackage(package))
            return {};
    }

    PackageCommand command;

    command.program = "apt-get";
    command.arguments = {"remove", "--"};

    command.arguments.append(packages);

    return command;
}

// Prepare package database refresh command
PackageCommand AptManager::updateCommand() const
{
    PackageCommand command;

    command.program = "apt-get";
    command.arguments = {"update"};

    return command;
}
