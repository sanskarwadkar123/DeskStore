
#include "PrivilegeService.h"
#include "PackageOperationPolicy.h"

#include <QtGlobal>
#include <QFileInfo>

#ifdef Q_OS_LINUX
#include <unistd.h>
#endif

// Constructor
PrivilegeService::PrivilegeService(QObject *parent)
    : QObject(parent)
{
}

// Check whether Linux is running
bool PrivilegeService::isSupported() const
{
#ifdef Q_OS_LINUX
    return true;
#else
    return false;
#endif
}

// Return the fixed pkexec executable path
QString PrivilegeService::polkitExecutable() const
{
    if (!isSupported())
        return {};

    const QString path = "/usr/bin/pkexec";

    if (PackageOperationPolicy::trustedExecutable(path))
    {
        return path;
    }

    return {};
}

// Check whether pkexec is available
bool PrivilegeService::isPolkitAvailable() const
{
    return !polkitExecutable().isEmpty();
}

// Check whether DeskStore is running as root
bool PrivilegeService::isRunningAsRoot() const
{
#ifdef Q_OS_LINUX
    return geteuid() == 0;
#else
    return false;
#endif
}

// Check whether the privileged helper is installed
bool PrivilegeService::isHelperAvailable() const
{
    if (!isSupported())
        return false;

    return PackageOperationPolicy::trustedExecutable(PackageOperationPolicy::helperPath);
}

// Return privilege status
QString PrivilegeService::statusMessage() const
{
    if (!isSupported())
    {
        return "Administrative operations are "
               "only supported on Linux.";
    }

    if (isRunningAsRoot())
    {
        return "Warning: DeskStore should not "
               "be run as root.";
    }

    if (!isPolkitAvailable())
    {
        return "Polkit executable is unavailable.";
    }

    if (!isHelperAvailable())
    {
        return "DeskStore privileged helper "
               "is not installed.";
    }

    return "Privilege components detected. "
           "Authorization is required.";
}
