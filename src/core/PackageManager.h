
#pragma once

#include <QString>
#include <QStringList>

// Represents a command without executing it
struct PackageCommand
{
    QString program;
    QStringList arguments;
};

// Represents the result of a package query
struct PackageQueryResult
{
    bool success = false;
    int exitCode = -1;

    QString output;
    QString error;
};

class PackageManager
{
public:
    virtual ~PackageManager() = default;

    // Package manager information
    virtual QString name() const = 0;

    virtual bool isAvailable() const = 0;

    // Package detection
    virtual bool isInstalled(
        const QString &packageName
    ) const = 0;

    virtual QStringList installedPackages() const = 0;

    // Prepare installation command
    virtual PackageCommand installCommand(
        const QStringList &packages
    ) const = 0;

    // Prepare removal command
    virtual PackageCommand removeCommand(
        const QStringList &packages
    ) const = 0;

    // Prepare database refresh command
    virtual PackageCommand updateCommand() const = 0;

protected:
    // Shared utilities
    static bool isLinuxPlatform();

    static QString findExecutable(
        const QString &program
    );

    static bool isValidPackageName(
        const QString &packageName
    );

    static bool validatePackages(
        const QStringList &packages
    );

    static PackageQueryResult runQuery(
        const QString &program,
        const QStringList &arguments,
        int timeoutMs = 10000
    );
};
