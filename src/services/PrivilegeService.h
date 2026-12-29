
#pragma once

#include <QObject>
#include <QString>

class PrivilegeService : public QObject
{
    Q_OBJECT

public:
    explicit PrivilegeService(
        QObject *parent = nullptr
    );

    // Check whether the platform is supported
    Q_INVOKABLE bool isSupported() const;

    // Check whether pkexec is available
    Q_INVOKABLE bool isPolkitAvailable() const;

    // Check whether DeskStore is running as root
    Q_INVOKABLE bool isRunningAsRoot() const;

    // Return the path to pkexec
    Q_INVOKABLE QString polkitExecutable() const;

    // Check whether the trusted helper is available
    Q_INVOKABLE bool isHelperAvailable() const;

    // Return the current privilege status
    Q_INVOKABLE QString statusMessage() const;
};
