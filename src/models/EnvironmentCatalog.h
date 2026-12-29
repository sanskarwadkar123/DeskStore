
#pragma once

#include <QString>
#include <QList>

#include "DesktopEnvironment.h"

class EnvironmentCatalog
{
public:
    // Load desktop environments from JSON
    bool load(const QString &filePath);

    // Return all desktop environments
    QList<DesktopEnvironment> all() const;

    // Find a desktop environment by ID
    DesktopEnvironment findById(
        const QString &id
    ) const;

    // Filter environments by Linux distribution
    QList<DesktopEnvironment> forDistribution(
        const QString &distribution
    ) const;

    // Return total number of environments
    int count() const;

    // Return last error message
    QString lastError() const;

private:
    // Store loaded desktop environments
    QList<DesktopEnvironment> m_environments;

    // Store loading errors
    QString m_lastError;
};
