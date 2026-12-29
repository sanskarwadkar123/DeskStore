
#include "DesktopEnvironment.h"

// Check whether desktop environment data is valid
bool DesktopEnvironment::isValid() const
{
    return !id.trimmed().isEmpty()
        && !name.trimmed().isEmpty()
        && !description.trimmed().isEmpty();
}

// Check whether a distribution is supported
bool DesktopEnvironment::supportsDistribution(
    const QString &distribution
) const
{
    return supportedDistros.contains(
        distribution.trimmed().toLower(),
        Qt::CaseInsensitive
    );
}

// Return packages for a specific distribution
QStringList DesktopEnvironment::packagesForDistribution(
    const QString &distribution
) const
{
    QString distro = distribution.trimmed().toLower();

    if (!supportsDistribution(distro))
        return {};

    return packages.value(distro);
}
