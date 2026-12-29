
#include "SystemDetector.h"
#include "DistributionProfile.h"

#include <QSysInfo>
#include <QtGlobal>
#include <QStandardPaths>

SystemDetector::SystemDetector(QObject *parent)
    : QObject(parent)
{
}

QString SystemDetector::operatingSystem() const
{
    return QSysInfo::prettyProductName();
}

QString SystemDetector::architecture() const
{
    return QSysInfo::currentCpuArchitecture();
}

bool SystemDetector::isLinux() const
{
#ifdef Q_OS_LINUX
    return true;
#else
    return false;
#endif
}

QString SystemDetector::distribution() const
{
    if (!isLinux())
        return "N/A";

    const auto detected = DistributionProfile::detect();
    return detected.id.isEmpty() ? QSysInfo::productType() : detected.id;
}

QString SystemDetector::distributionProfile() const
{
    return DistributionProfile::detect().profile;
}

QString SystemDetector::distributionBlockReason() const
{
    return DistributionProfile::detect().blockedReason;
}

QString SystemDetector::distributionVersion() const
{
    if (!isLinux())
        return "N/A";

    return QSysInfo::productVersion();
}

QString SystemDetector::packageManager() const
{
    if (!isLinux())
        return "Unsupported";

    const auto detected = DistributionProfile::detect();
    if (detected.manager.isEmpty()) return "Unknown";
    const auto program = detected.manager == "apt" ? QString("apt-get") : detected.manager;
    return QStandardPaths::findExecutable(program).isEmpty() ? "Unknown" : detected.manager;
}

QString SystemDetector::desktopEnvironment() const
{
    if (!isLinux())
        return "N/A";

    QString desktop = qEnvironmentVariable(
        "XDG_CURRENT_DESKTOP"
    );

    if (desktop.isEmpty())
        desktop = qEnvironmentVariable("DESKTOP_SESSION");

    if (desktop.isEmpty())
        return "Unknown";

    return desktop;
}

QString SystemDetector::sessionType() const
{
    if (!isLinux())
        return "N/A";

    QString session = qEnvironmentVariable(
        "XDG_SESSION_TYPE"
    );

    if (session.isEmpty())
        return "Unknown";

    return session;
}
