
#pragma once

#include <QObject>
#include <QString>

class SystemDetector : public QObject
{
    Q_OBJECT

public:
    explicit SystemDetector(QObject *parent = nullptr);

    // General system information
    Q_INVOKABLE QString operatingSystem() const;
    Q_INVOKABLE QString architecture() const;
    Q_INVOKABLE bool isLinux() const;

    // Linux-specific information
    Q_INVOKABLE QString distribution() const;
    Q_INVOKABLE QString distributionProfile() const;
    QString distributionBlockReason() const;
    Q_INVOKABLE QString distributionVersion() const;
    Q_INVOKABLE QString packageManager() const;
    Q_INVOKABLE QString desktopEnvironment() const;
    Q_INVOKABLE QString sessionType() const;
};
