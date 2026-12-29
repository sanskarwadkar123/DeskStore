
#include "PackageManager.h"

#include <QtGlobal>
#include <QStandardPaths>
#include <QRegularExpression>
#include <QProcess>
#include <QProcessEnvironment>

// Check Linux platform
bool PackageManager::isLinuxPlatform()
{
#ifdef Q_OS_LINUX
    return true;
#else
    return false;
#endif
}

// Locate an executable
QString PackageManager::findExecutable(
    const QString &program
)
{
    if (!isLinuxPlatform())
        return {};

    return QStandardPaths::findExecutable(program);
}

// Validate individual package name
bool PackageManager::isValidPackageName(
    const QString &packageName
)
{
    static const QRegularExpression pattern(
        "\\A[a-zA-Z0-9][a-zA-Z0-9._+-]*\\z"
    );

    return pattern.match(packageName).hasMatch();
}

// Validate package list
bool PackageManager::validatePackages(
    const QStringList &packages
)
{
    if (packages.isEmpty())
        return false;

    for (const QString &package : packages)
    {
        if (!isValidPackageName(package))
            return false;
    }

    return true;
}

// Execute an unprivileged package query
PackageQueryResult PackageManager::runQuery(
    const QString &program,
    const QStringList &arguments,
    int timeoutMs
)
{
    PackageQueryResult result;

    if (!isLinuxPlatform())
    {
        result.error = "Unsupported operating system.";
        return result;
    }

    QString executable = findExecutable(program);

    if (executable.isEmpty())
    {
        result.error = "Executable not found: " + program;
        return result;
    }

    QProcess process;

    QProcessEnvironment environment =
        QProcessEnvironment::systemEnvironment();

    environment.insert("LC_ALL", "C");

    process.setProcessEnvironment(environment);

    process.setProgram(executable);
    process.setArguments(arguments);

    process.start();

    if (!process.waitForStarted(3000))
    {
        result.error = process.errorString();
        return result;
    }

    if (!process.waitForFinished(timeoutMs))
    {
        process.kill();
        process.waitForFinished(3000);

        result.error = "Package query timed out.";
        return result;
    }

    result.exitCode = process.exitCode();

    result.output = QString::fromUtf8(
        process.readAllStandardOutput()
    ).trimmed();

    result.error = QString::fromUtf8(
        process.readAllStandardError()
    ).trimmed();

    result.success =
        process.exitStatus() == QProcess::NormalExit
        && result.exitCode == 0;

    return result;
}
