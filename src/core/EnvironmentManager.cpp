
#include "EnvironmentManager.h"
#include "../services/OperationExecutor.h"
#include "../services/PackageOperationPolicy.h"
#include "../package_managers/PacmanManager.h"

// Constructor
EnvironmentManager::EnvironmentManager(QObject *parent)
    : QObject(parent)
{
}

void EnvironmentManager::setOperationExecutor(OperationExecutor *executor)
{
    if (m_executor) disconnect(m_executor, nullptr, this, nullptr);
    m_executor = executor;
    if (m_executor) connect(m_executor, &OperationExecutor::operationFinished,
                            this, &EnvironmentManager::refreshInstallationState);
}

QString EnvironmentManager::executionBlockReason(const QString &environmentId) const
{
    if (!m_initialized || !isLinux() || !m_executor)
        return "Real package operations require a supported Linux system.";
    const auto profileReason = m_systemDetector.distributionBlockReason();
    if (!profileReason.isEmpty()) return profileReason;
    if (!isPackageManagerAvailable()) return "The native package manager is unavailable.";
    const auto expected = PackageOperationPolicy::targets(distributionProfile(), environmentId);
    const auto environment = m_catalog.findById(environmentId);
    if (expected.isEmpty() || expected != environment.packagesForDistribution(distributionProfile()))
        return "This environment is not enabled for trusted execution on this distribution.";
    return m_executor->realOperationBlockReason();
}

bool EnvironmentManager::executeOperation(const QString &environmentId, InstallOperation operation)
{
    if (!m_executor || m_executor->isBusy() || !executionBlockReason(environmentId).isEmpty())
        return false;
    const auto environment = m_catalog.findById(environmentId);
    const auto plan = operation == InstallOperation::Install
        ? m_installerService.prepareInstall(environment, distributionProfile(), *m_packageManager)
        : m_installerService.prepareRemove(environment, distributionProfile(), *m_packageManager);
    return m_executor->startOperation(plan);
}

bool EnvironmentManager::executeInstall(const QString &environmentId)
{
    return executeOperation(environmentId, InstallOperation::Install);
}

bool EnvironmentManager::executeRemove(const QString &environmentId)
{
    return executeOperation(environmentId, InstallOperation::Remove);
}

// Initialize backend components
bool EnvironmentManager::initialize(
    const QString &catalogPath)
{
    m_initialized = false;
    m_applicableEnvironmentIds.clear();
    emit installationStateChanged();
    m_lastError.clear();
    m_packageManager.reset();

    // Load desktop environment catalog
    if (!m_catalog.load(catalogPath))
    {
        m_lastError = m_catalog.lastError();
        return false;
    }

    // Detect native package manager
    m_packageManager =
        PackageManagerFactory::detect(
            m_systemDetector
        );

    m_initialized = true;
    refreshInstallationState();

    return true;
}

// Check operating system
bool EnvironmentManager::isLinux() const
{
    return m_systemDetector.isLinux();
}

// Detect Linux distribution
QString EnvironmentManager::distribution() const
{
    return m_systemDetector.distribution();
}

QString EnvironmentManager::distributionProfile() const
{
    return m_systemDetector.distributionProfile();
}

// Return detected package manager
QString EnvironmentManager::packageManagerName() const
{
    if (!m_packageManager)
        return "Unsupported";

    return m_packageManager->name();
}

// Check package manager availability
bool EnvironmentManager::isPackageManagerAvailable() const
{
    return m_packageManager &&
           m_packageManager->isAvailable();
}

// Convert desktop environment into QVariantMap
QVariantMap EnvironmentManager::environmentToMap(
    const DesktopEnvironment &environment) const
{
    QVariantMap result;

    result["id"] = environment.id;
    result["name"] = environment.name;
    result["description"] = environment.description;
    result["category"] = environment.category;
    result["icon"] = environment.icon;
    result["screenshot"] = environment.screenshot;
    result["website"] = environment.website;
    result["sessionTypes"] = environment.sessionTypes;
    result["supportedDistros"] =
        environment.supportedDistros;

    result["compatible"] =
        isLinux() &&
        environment.supportsDistribution(
            distributionProfile()
        );

    result["packages"] =
        environment.packagesForDistribution(
            distributionProfile()
        );

    return result;
}

// Return all desktop environments
QVariantList EnvironmentManager::allEnvironments() const
{
    QVariantList result;

    if (!m_initialized)
        return result;

    const auto environments = m_catalog.all();

    for (const DesktopEnvironment &environment :
         environments)
    {
        result.append(
            environmentToMap(environment)
        );
    }

    return result;
}

// Return compatible desktop environments
QVariantList
EnvironmentManager::compatibleEnvironments() const
{
    QVariantList result;

    if (!m_initialized || !isLinux())
        return result;

    const auto environments =
        m_catalog.forDistribution(
            distributionProfile()
        );

    for (const DesktopEnvironment &environment :
         environments)
    {
        result.append(
            environmentToMap(environment)
        );
    }

    return result;
}

// Return selected environment details
QVariantMap EnvironmentManager::environmentDetails(
    const QString &environmentId) const
{
    if (!m_initialized)
    {
        return errorResult(
            "EnvironmentManager is not initialized."
        );
    }

    DesktopEnvironment environment =
        m_catalog.findById(environmentId);

    if (!environment.isValid())
    {
        return errorResult(
            "Desktop environment not found."
        );
    }

    QVariantMap result =
        environmentToMap(environment);

    result["valid"] = true;

    return result;
}

// Count available desktop environments
int EnvironmentManager::environmentCount() const
{
    if (!m_initialized)
        return 0;

    return m_catalog.count();
}

// Detect installation status
QString EnvironmentManager::installationStatus(
    const QString &environmentId) const
{
    if (!m_initialized)
        return "Unknown";

    DesktopEnvironment environment =
        m_catalog.findById(environmentId);

    if (!environment.isValid())
        return "Unknown";

    if (!isLinux())
        return "Unsupported";

    if (!environment.supportsDistribution(
            distributionProfile()))
    {
        return "Unsupported";
    }

    if (!isPackageManagerAvailable())
        return "Unknown";

    QStringList packages =
        environment.packagesForDistribution(
            distributionProfile()
        );

    if (packages.isEmpty())
        return "Unknown";

    packages.removeDuplicates();

    if (m_packageManager->name() == "Pacman") {
        const auto *manager = dynamic_cast<const PacmanManager *>(m_packageManager.get());
        QStringList resolved;
        for (const auto &package : packages) {
            if (PackageOperationPolicy::archGroup(distributionProfile(), package)) {
                const auto group = manager ? manager->groupMembers(package) : QStringList{};
                if (group.isEmpty()) return "Unknown";
                resolved.append(group);
            } else resolved.append(package);
        }
        resolved.removeDuplicates();
        packages = resolved;
    }

    // Retrieve installed package list
    const QStringList installed =
        m_packageManager->installedPackages();

    return PackageOperationPolicy::installationStatus(packages, installed);
}

void EnvironmentManager::refreshInstallationState()
{
    QStringList ids;
    if (m_initialized && isLinux()) {
        const auto sessions = m_sessionManager.installedSessions();
        for (const auto &environment : m_catalog.all()) {
            if (SessionManager::canApplyEnvironment(installationStatus(environment.id), sessions, environment.id))
                ids.append(environment.id);
        }
    }
    m_applicableEnvironmentIds = ids;
    emit installationStateChanged();
}

// Convert installation plan into QVariantMap
QVariantMap EnvironmentManager::planToMap(
    const InstallationPlan &plan) const
{
    QVariantMap result;

    result["valid"] = plan.valid;

    result["operation"] =
        plan.operation == InstallOperation::Install
            ? "Install"
            : "Remove";

    result["environmentId"] = plan.environmentId;
    result["environmentName"] = plan.environmentName;
    result["distribution"] = distribution();
    result["packageProfile"] = plan.distribution;
    result["packageManager"] = plan.packageManager;
    result["packages"] = plan.packages;

    result["program"] = plan.command.program;
    result["arguments"] = plan.command.arguments;

    result["requiresPrivileges"] =
        plan.requiresPrivileges;

    result["errorMessage"] = plan.errorMessage;

    return result;
}

// Generate error response
QVariantMap EnvironmentManager::errorResult(
    const QString &message) const
{
    QVariantMap result;

    result["valid"] = false;
    result["errorMessage"] = message;

    return result;
}

// Prepare desktop environment installation
QVariantMap EnvironmentManager::prepareInstall(
    const QString &environmentId) const
{
    if (!m_initialized)
    {
        return errorResult(
            "EnvironmentManager is not initialized."
        );
    }

    DesktopEnvironment environment =
        m_catalog.findById(environmentId);

    if (!environment.isValid())
    {
        return errorResult(
            "Desktop environment not found."
        );
    }

    if (!isLinux())
    {
        return errorResult(
            "Installation is only supported on Linux."
        );
    }

    if (!isPackageManagerAvailable())
    {
        return errorResult(
            "No supported package manager available."
        );
    }

    InstallationPlan plan =
        m_installerService.prepareInstall(
            environment,
            distributionProfile(),
            *m_packageManager
        );

    return planToMap(plan);
}

// Prepare desktop environment removal
QVariantMap EnvironmentManager::prepareRemove(
    const QString &environmentId) const
{
    if (!m_initialized)
    {
        return errorResult(
            "EnvironmentManager is not initialized."
        );
    }

    DesktopEnvironment environment =
        m_catalog.findById(environmentId);

    if (!environment.isValid())
    {
        return errorResult(
            "Desktop environment not found."
        );
    }

    if (!isLinux())
    {
        return errorResult(
            "Removal is only supported on Linux."
        );
    }

    if (!isPackageManagerAvailable())
    {
        return errorResult(
            "No supported package manager available."
        );
    }

    InstallationPlan plan =
        m_installerService.prepareRemove(
            environment,
            distributionProfile(),
            *m_packageManager
        );

    return planToMap(plan);
}

// Retrieve available desktop sessions
QVariantList EnvironmentManager::availableSessions() const
{
    return m_sessionManager.availableSessions();
}

QVariantList EnvironmentManager::sessionsForEnvironment(const QString &environmentId) const
{
    if (installationStatus(environmentId) != "Installed") return {};
    QVariantList matches;
    for (const auto &entry : availableSessions())
        if (SessionManager::matchesEnvironment(environmentId, entry.toMap().value("id").toString())) matches.append(entry);
    return matches;
}

QVariantMap EnvironmentManager::applyEnvironmentSession(const QString &environmentId, const QString &sessionId) const
{
    if (!SessionManager::matchesEnvironment(environmentId, sessionId)
        || !SessionManager::canApplyEnvironment(installationStatus(environmentId), m_sessionManager.installedSessions(), environmentId))
        return {{"success", false}, {"message", "The desktop is not fully installed or has no usable login session."}};
    return applySession(sessionId);
}

QVariantMap EnvironmentManager::applySession(const QString &sessionId) const
{
    if (!m_executor || m_executor->isBusy())
        return {{"success", false}, {"message", "Wait for the current package operation to finish."}};
    return m_sessionManager.applySession(sessionId);
}

// Detect current desktop environment
QString EnvironmentManager::currentDesktop() const
{
    return m_sessionManager.currentDesktop();
}

// Detect current session type
QString EnvironmentManager::currentSessionType() const
{
    return m_sessionManager.currentSessionType();
}

// Retrieve privilege information
QString EnvironmentManager::privilegeStatus() const
{
    return m_privilegeService.statusMessage();
}

// Retrieve last initialization error
QString EnvironmentManager::lastError() const
{
    return m_lastError;
}
