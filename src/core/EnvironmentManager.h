
#pragma once

#include <QObject>
#include <QString>
#include <QVariantList>
#include <QVariantMap>
#include <memory>

#include "SystemDetector.h"
#include "PackageManager.h"
#include "PackageManagerFactory.h"
#include "SessionManager.h"

#include "../models/DesktopEnvironment.h"
#include "../models/EnvironmentCatalog.h"

#include "../services/InstallerService.h"
#include "../services/PrivilegeService.h"

class OperationExecutor;

class EnvironmentManager : public QObject
{
    Q_OBJECT
    Q_PROPERTY(QStringList applicableEnvironmentIds READ applicableEnvironmentIds NOTIFY installationStateChanged)

public:

    void setOperationExecutor(OperationExecutor *executor);
    Q_INVOKABLE QString executionBlockReason(const QString &environmentId) const;
    Q_INVOKABLE bool executeInstall(const QString &environmentId);
    Q_INVOKABLE bool executeRemove(const QString &environmentId);
    explicit EnvironmentManager(
        QObject *parent = nullptr
    );

    // Initialize backend
    bool initialize(
        const QString &catalogPath =
            ":/data/environments.json"
    );

    // System information
    Q_INVOKABLE bool isLinux() const;

    Q_INVOKABLE QString distribution() const;
    Q_INVOKABLE QString distributionProfile() const;

    Q_INVOKABLE QString packageManagerName() const;

    Q_INVOKABLE bool isPackageManagerAvailable() const;

    // Desktop environment catalog
    Q_INVOKABLE QVariantList allEnvironments() const;

    Q_INVOKABLE QVariantList compatibleEnvironments() const;

    Q_INVOKABLE QVariantMap environmentDetails(
        const QString &environmentId
    ) const;

    Q_INVOKABLE int environmentCount() const;

    // Installation status
    Q_INVOKABLE QString installationStatus(
        const QString &environmentId
    ) const;
    QStringList applicableEnvironmentIds() const { return m_applicableEnvironmentIds; }
    Q_INVOKABLE void refreshInstallationState();

    // Installation planning
    Q_INVOKABLE QVariantMap prepareInstall(
        const QString &environmentId
    ) const;

    Q_INVOKABLE QVariantMap prepareRemove(
        const QString &environmentId
    ) const;

    // Session information
    Q_INVOKABLE QVariantList availableSessions() const;
    Q_INVOKABLE QVariantList sessionsForEnvironment(const QString &environmentId) const;
    Q_INVOKABLE QVariantMap applySession(const QString &sessionId) const;
    Q_INVOKABLE QVariantMap applyEnvironmentSession(const QString &environmentId, const QString &sessionId) const;

    Q_INVOKABLE QString currentDesktop() const;

    Q_INVOKABLE QString currentSessionType() const;

    // Privilege information
    Q_INVOKABLE QString privilegeStatus() const;

    Q_INVOKABLE QString lastError() const;

signals:
    void installationStateChanged();

private:
    SystemDetector m_systemDetector;

    EnvironmentCatalog m_catalog;

    std::unique_ptr<PackageManager> m_packageManager;

    InstallerService m_installerService;

    SessionManager m_sessionManager;

    PrivilegeService m_privilegeService;

    QString m_lastError;

    bool m_initialized = false;
    QStringList m_applicableEnvironmentIds;
    OperationExecutor *m_executor = nullptr;
    bool executeOperation(const QString &environmentId, InstallOperation operation);

    QVariantMap environmentToMap(
        const DesktopEnvironment &environment
    ) const;

    QVariantMap planToMap(
        const InstallationPlan &plan
    ) const;

    QVariantMap errorResult(
        const QString &message
    ) const;
};
