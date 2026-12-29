
#include "PacmanManager.h"

#include <QRegularExpression>

// Arch Linux package name validation
static bool isValidPacmanPackage(
    const QString &package
)
{
    static const QRegularExpression pattern(
        "\\A[a-zA-Z0-9_][a-zA-Z0-9@._+-]*\\z"
    );

    return pattern.match(package).hasMatch();
}

// Package manager name
QString PacmanManager::name() const
{
    return "Pacman";
}

// Check Pacman availability
bool PacmanManager::isAvailable() const
{
    return isLinuxPlatform()
        && !findExecutable("pacman").isEmpty();
}

// Check whether a package is installed
bool PacmanManager::isInstalled(
    const QString &packageName
) const
{
    if (!isAvailable())
        return false;

    if (!isValidPacmanPackage(packageName))
        return false;

    PackageQueryResult result = runQuery(
        "pacman",
        {
            "-Q",
            "--",
            packageName
        }
    );

    return result.success;
}

// Get all installed packages
QStringList PacmanManager::installedPackages() const
{
    if (!isAvailable())
        return {};

    PackageQueryResult result = runQuery(
        "pacman",
        {"-Qq"}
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

        if (isValidPacmanPackage(packageName))
        {
            packages.append(packageName);
        }
    }

    packages.removeDuplicates();
    packages.sort();

    return packages;
}

QStringList PacmanManager::groupMembers(const QString &group) const
{
    if (!isAvailable() || !isValidPacmanPackage(group)) return {};
    const auto result = runQuery("pacman", {"-Sgq", "--", group});
    if (!result.success) return {};
    QStringList packages;
    for (const auto &line : result.output.split('\n', Qt::SkipEmptyParts)) {
        const auto name = line.trimmed();
        if (!isValidPacmanPackage(name)) return {};
        packages.append(name);
    }
    packages.removeDuplicates();
    return packages;
}

// Prepare installation command
PackageCommand PacmanManager::installCommand(
    const QStringList &packages
) const
{
    if (packages.isEmpty())
        return {};

    for (const QString &package : packages)
    {
        if (!isValidPacmanPackage(package))
            return {};
    }

    PackageCommand command;

    command.program = "pacman";

    command.arguments = {
        "-S",
        "--needed",
        "--"
    };

    command.arguments.append(packages);

    return command;
}

// Prepare removal command
PackageCommand PacmanManager::removeCommand(
    const QStringList &packages
) const
{
    if (packages.isEmpty())
        return {};

    for (const QString &package : packages)
    {
        if (!isValidPacmanPackage(package))
            return {};
    }

    PackageCommand command;

    command.program = "pacman";
    command.arguments = {"-R", "--"};

    command.arguments.append(packages);

    return command;
}

// Prepare full system upgrade command
PackageCommand PacmanManager::updateCommand() const
{
    PackageCommand command;

    command.program = "pacman";
    command.arguments = {"-Syu"};

    return command;
}
