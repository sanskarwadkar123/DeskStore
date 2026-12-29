
#pragma once

#include <QString>
#include <QStringList>
#include <QMap>

class DesktopEnvironment
{
public:
    // Basic information
    QString id;
    QString name;
    QString description;
    QString category;

    // Visual information
    QString icon;
    QString screenshot;

    // Official website
    QString website;

    // Compatibility
    QStringList sessionTypes;
    QStringList supportedDistros;

    // Distribution-specific packages
    QMap<QString, QStringList> packages;

    // Utility functions
    bool isValid() const;

    bool supportsDistribution(
        const QString &distribution
    ) const;

    QStringList packagesForDistribution(
        const QString &distribution
    ) const;
};
