#include <QGuiApplication>
#include <QQmlApplicationEngine>
#include <QQmlContext>
#include <QQuickStyle>
#include <QDebug>
#include <QVariant>
#include <QEventLoop>
#include <QTimer>
#include <QElapsedTimer>

#include "core/SystemDetector.h"
#include "models/DesktopEnvironment.h"
#include "models/EnvironmentCatalog.h"
#include "package_managers/AptManager.h"
#include "package_managers/PacmanManager.h"
#include "package_managers/DnfManager.h"
#include "package_managers/ZypperManager.h"
#include "core/PackageManagerFactory.h"
#include "services/PrivilegeService.h"
#include "services/InstallerService.h"
#include "core/SessionManager.h"
#include "core/EnvironmentManager.h"
#include "services/OperationExecutor.h"




static int backendChecks = 0;
static int backendFailures = 0;

static void recordBackendCheck(bool condition)
{
    ++backendChecks;
    if (!condition)
        ++backendFailures;
}

class TestRunner
{
public:
    explicit TestRunner(const QString &name) : m_name(name)
    {
        qDebug().noquote() << "\n===== " + m_name + " Tests =====";
    }

    void check(const QString &name, bool condition)
    {
        recordBackendCheck(condition);
        ++m_total;
        if (condition) ++m_passed;
        qDebug().noquote() << (condition ? "[PASS]" : "[FAIL]") << name;
    }

    void summary() const
    {
        qDebug().noquote() << "\n===== " + m_name + " Test Summary =====";
        qDebug() << "Total tests:" << m_total;
        qDebug() << "Passed:" << m_passed;
        qDebug() << "Failed:" << m_total - m_passed;
        qDebug() << "========================================";
    }

private:
    QString m_name;
    int m_total = 0;
    int m_passed = 0;
};

static void testAsynchronousExecution()
{
    TestRunner test("Asynchronous Execution");
    using State = OperationExecutor::OperationState;
    using Mode = OperationExecutor::TestMode;
    int startedCount = 0, finishedCount = 0, cancelledCount = 0, outputCount = 0;
    bool reportedSuccess = false, liveOutputReceived = false, reentrantStartRejected = false;
    OperationExecutor executor;
    QObject::connect(&executor, &OperationExecutor::operationStarted, [&]() { ++startedCount; });
    QObject::connect(&executor, &OperationExecutor::operationFinished, [&](bool success) {
        ++finishedCount;
        reportedSuccess = success;
        reentrantStartRejected = !executor.startTestOperation(Mode::Success);
    });
    QObject::connect(&executor, &OperationExecutor::operationCancelled, [&]() { ++cancelledCount; });
    QObject::connect(&executor, &OperationExecutor::outputReceived, [&](const QString &text) {
        ++outputCount;
        if (executor.state() == State::Running && text.contains("Progress:"))
            liveOutputReceived = true;
    });
    auto resetCounters = [&]() {
        startedCount = finishedCount = cancelledCount = outputCount = 0;
        reportedSuccess = liveOutputReceived = reentrantStartRejected = false;
    };
    auto waitUntil = [&](auto condition, int timeoutMs) {
        if (condition()) return true;
        QEventLoop loop;
        QTimer pollingTimer, timeoutTimer;
        pollingTimer.setInterval(20);
        timeoutTimer.setSingleShot(true);
        QObject::connect(&pollingTimer, &QTimer::timeout, &loop, [&]() {
            if (condition()) loop.quit();
        });
        QObject::connect(&timeoutTimer, &QTimer::timeout, &loop, &QEventLoop::quit);
        pollingTimer.start();
        timeoutTimer.start(timeoutMs);
        loop.exec();
        return condition();
    };
    // Successful execution
    resetCounters();
    QElapsedTimer elapsed;
    elapsed.start();
    const bool successStarted = executor.startTestOperation(Mode::Success);
    test.check("01. Success operation accepted", successStarted);
    test.check("02. Process starts asynchronously", successStarted && elapsed.elapsed() < 1500);
    test.check("03. Executor reports busy", executor.isBusy());
    test.check("04. Concurrent operation rejected", !executor.startTestOperation(Mode::Failure));
    test.check("05. Reset rejected while busy", !executor.reset());
    test.check("06. Success operation finishes before timeout", waitUntil([&]() { return !executor.isBusy(); }, 15000));
    test.check("07. Final state is Completed", executor.state() == State::Completed);
    test.check("08. Started signal emitted exactly once", startedCount == 1);
    test.check("09. Finished signal emitted exactly once", finishedCount == 1);
    test.check("10. Successful result reported", reportedSuccess);
    test.check("11. Live output received", liveOutputReceived);
    test.check("12. Multiple output notifications received", outputCount > 1);
    test.check("13. Final progress captured", executor.output().contains("Progress: 100%"));
    test.check("14. Success has no error", executor.lastError().isEmpty());
    test.check("15. Reentrant operation rejected", reentrantStartRejected);
    // Failed execution
    resetCounters();
    test.check("16. Failure operation accepted", executor.startTestOperation(Mode::Failure));
    test.check("17. Failed operation finishes before timeout", waitUntil([&]() { return !executor.isBusy(); }, 15000));
    test.check("18. Final state is Failed", executor.state() == State::Failed);
    test.check("19. Non-zero exit code recorded", executor.lastError().contains("code 1"));
    test.check("20. Standard error captured", executor.output().contains("Simulated operation failure."));
    test.check("21. Failure result reported exactly once", finishedCount == 1 && !reportedSuccess);
    // Cancellation
    resetCounters();
    test.check("22. Slow operation accepted", executor.startTestOperation(Mode::Slow));
    test.check("23. Slow operation enters Running state", waitUntil([&]() { return executor.state() == State::Running; }, 5000));
    test.check("24. Slow operation produces live progress", waitUntil([&]() { return executor.output().contains("Progress: 20%"); }, 5000));
    test.check("25. Cancellation request accepted", executor.cancelOperation());
    test.check("26. Duplicate cancellation rejected", !executor.cancelOperation());
    test.check("27. Cancellation finishes before timeout", waitUntil([&]() { return !executor.isBusy(); }, 5000));
    test.check("28. Final state is Cancelled", executor.state() == State::Cancelled);
    test.check("29. Cancelled signal emitted exactly once", cancelledCount == 1);
    test.check("30. Cancelled operation reports unsuccessful", finishedCount == 1 && !reportedSuccess);
    test.check("31. Cancellation message recorded", executor.output().contains("Operation cancelled by user."));
    test.check("32. Intentional cancellation has no error", executor.lastError().isEmpty());
    test.check("33. Executor is no longer busy", !executor.isBusy());
    // Reset and validation
    test.check("34. Executor resets successfully", executor.reset());
    test.check("35. Reset restores Idle state", executor.state() == State::Idle);
    test.check("36. Reset clears output and errors", executor.output().isEmpty() && executor.lastError().isEmpty());
    test.check("37. Cancellation while idle rejected", !executor.cancelOperation());
    resetCounters();
    test.check("38. Invalid test mode rejected", !executor.startTestOperation(static_cast<Mode>(999)));
    test.check("39. Invalid mode reports correct error", executor.state() == State::Failed && executor.lastError().contains("Invalid test operation mode."));
    test.check("40. Invalid mode never starts a process", startedCount == 0 && finishedCount == 1 && !reportedSuccess);
    test.summary();
}

static void testOperationExecutor()
{
    TestRunner test("OperationExecutor");

    using State = OperationExecutor::OperationState;

    OperationExecutor executor;

    // Test 1: Initial state
    test.check(
        "Initial state is Idle",
        executor.state() == State::Idle
    );

    // Test 2: Initial busy status
    test.check(
        "Initially not busy",
        !executor.isBusy()
    );

    // Test 3: Initial output
    test.check(
        "Initial output is empty",
        executor.output().isEmpty()
    );

    // Test 4: Initial error
    test.check(
        "Initial error is empty",
        executor.lastError().isEmpty()
    );

    // Test 5: Cancel while idle
    test.check(
        "Cannot cancel idle operation",
        !executor.cancelOperation()
    );

    // Test 6: Reset while idle
    test.check(
        "Can reset idle executor",
        executor.reset()
    );

    // Create invalid installation plan
    InstallationPlan invalidPlan;

    invalidPlan.valid = false;
    invalidPlan.errorMessage = "Test invalid plan.";

    // Test 7: Reject invalid plan
    test.check(
        "Invalid plan rejected",
        !executor.startOperation(invalidPlan)
    );

    // Test 8: Failed state
    test.check(
        "Invalid plan sets Failed state",
        executor.state() == State::Failed
    );

    // Test 9: Error message
    test.check(
        "Invalid plan error preserved",
        executor.lastError() == "Test invalid plan."
    );

    // Test 10: Error output
    test.check(
        "Invalid plan produces error output",
        executor.output().contains("Test invalid plan.")
    );

    // Test 11: Busy status after failure
    test.check(
        "Executor not busy after failure",
        !executor.isBusy()
    );

    // Test 12: Reset after failure
    test.check(
        "Reset clears previous failure",
        executor.reset()
        && executor.state() == State::Idle
        && executor.output().isEmpty()
        && executor.lastError().isEmpty()
    );

    // Create a synthetic installation plan
    InstallationPlan validPlan;

    validPlan.valid = true;
    validPlan.operation = InstallOperation::Install;
    validPlan.environmentId = "kde-plasma";
    validPlan.environmentName = "KDE Plasma";
    validPlan.distribution = "ubuntu";
    validPlan.packageManager = "APT";
    validPlan.packages = QStringList{
        "kde-plasma-desktop"
    };

    validPlan.command.program = "apt-get";

    validPlan.command.arguments = QStringList{
        "install",
        "--",
        "kde-plasma-desktop"
    };

    validPlan.requiresPrivileges = true;

    // Test 13: Empty environment ID
    InstallationPlan missingId = validPlan;
    missingId.environmentId.clear();

    test.check(
        "Empty environment ID rejected",
        !executor.startOperation(missingId)
        && executor.lastError() == "Environment ID is empty."
    );

    // Test 14: Empty environment name
    InstallationPlan missingName = validPlan;
    missingName.environmentName.clear();

    test.check(
        "Empty environment name rejected",
        !executor.startOperation(missingName)
        && executor.lastError() == "Environment name is empty."
    );

    // Test 15: Empty package list
    InstallationPlan missingPackages = validPlan;
    missingPackages.packages.clear();

    test.check(
        "Empty package list rejected",
        !executor.startOperation(missingPackages)
        && executor.lastError() == "No packages specified."
    );

    // Test 16: Empty command program
    InstallationPlan missingProgram = validPlan;
    missingProgram.command.program.clear();

    test.check(
        "Empty command program rejected",
        !executor.startOperation(missingProgram)
        && executor.lastError() == "Command program is empty."
    );

    // Test 17: Empty command arguments
    InstallationPlan missingArguments = validPlan;
    missingArguments.command.arguments.clear();

    test.check(
        "Empty command arguments rejected",
        !executor.startOperation(missingArguments)
        && executor.lastError() == "Command arguments are empty."
    );

    // Test 18: Missing privilege requirement
    InstallationPlan noPrivileges = validPlan;
    noPrivileges.requiresPrivileges = false;

    test.check(
        "Missing privilege requirement rejected",
        !executor.startOperation(noPrivileges)
        && executor.lastError().contains(
            "require administrative authorization"
        )
    );

    // Monitor lifecycle signals
    int startedCount = 0;
    int finishedCount = 0;
    bool reportedSuccess = true;

    QObject::connect(
        &executor,
        &OperationExecutor::operationStarted,
        &executor,
        [&startedCount]()
        {
            ++startedCount;
        }
    );

    QObject::connect(
        &executor,
        &OperationExecutor::operationFinished,
        &executor,
        [&finishedCount, &reportedSuccess](bool success)
        {
            ++finishedCount;
            reportedSuccess = success;
        }
    );

    // Test 19: Execution safety lock
    test.check(
        "Valid plan blocked by execution safety lock",
        !executor.startOperation(validPlan)
        && executor.state() == State::Failed
        && executor.lastError().contains(
            "Package execution is disabled"
        )
        && executor.output().contains(
            "Basic operation plan validation passed."
        )
    );

    // Test 20: Lifecycle signal verification
    test.check(
        "Blocked operation reports failure without starting",
        startedCount == 0
        && finishedCount == 1
        && !reportedSuccess
        && !executor.isBusy()
    );

    test.summary();
}




static void testEnvironmentManager()
{
    EnvironmentManager manager;
    int passed = 0, total = 0;
    auto check = [&](const QString &name, bool condition) {
        recordBackendCheck(condition);
        ++total;
        if (condition) ++passed;
        qDebug().noquote() << (condition ? "[PASS]" : "[FAIL]") << name;
    };
    qDebug() << "\n===== EnvironmentManager Tests =====";
    check("Initial environment count", manager.environmentCount() == 0);
    check("Initial catalog is empty", manager.allEnvironments().isEmpty());
    check("Reject install before initialization", !manager.prepareInstall("kde-plasma").value("valid").toBool());
    check("Reject missing catalog", !manager.initialize(":/invalid.json"));
    check("Catalog error reported", !manager.lastError().isEmpty());
    check("Initialize valid catalog", manager.initialize());
    check("Initialization error cleared", manager.lastError().isEmpty());
    check("Correct environment count", manager.environmentCount() == 3);
    check("Retrieve all environments", manager.allEnvironments().size() == 3);
    QVariantMap kde = manager.environmentDetails("kde-plasma");
    check("Valid KDE environment", kde.value("valid").toBool());
    check("Correct KDE name", kde.value("name").toString() == "KDE Plasma");
    check("Correct KDE ID", kde.value("id").toString() == "kde-plasma");
    check("Reject unknown environment", !manager.environmentDetails("invalid").value("valid").toBool());
    check("Unknown installation status", manager.installationStatus("invalid") == "Unknown");
#ifndef Q_OS_LINUX
    check("Windows platform detection", !manager.isLinux());
    check("Distribution unavailable", manager.distribution() == "N/A");
    check("Unsupported package manager", manager.packageManagerName() == "Unsupported");
    check("Package manager unavailable", !manager.isPackageManagerAvailable());
    check("No compatible environments", manager.compatibleEnvironments().isEmpty());
    check("KDE compatibility on Windows", !kde.value("compatible").toBool());
    check("Unsupported installation status", manager.installationStatus("kde-plasma") == "Unsupported");
    check("Reject installation on Windows", !manager.prepareInstall("kde-plasma").value("valid").toBool());
    check("Reject removal on Windows", !manager.prepareRemove("kde-plasma").value("valid").toBool());
    check("No Linux desktop sessions", manager.availableSessions().isEmpty());
    check("Privilege operations unsupported", manager.privilegeStatus() == "Administrative operations are only supported on Linux.");
#endif
    qDebug() << "\n===== EnvironmentManager Test Summary =====";
    qDebug() << "Total tests:" << total;
    qDebug() << "Passed:" << passed;
    qDebug() << "Failed:" << total - passed;
    qDebug() << "====================================";
}

static void testSessionManager()
{
    SessionManager manager;
    int passed = 0, total = 0;
    auto check = [&](const QString &name, bool condition) {
        recordBackendCheck(condition);
        ++total;
        if (condition) ++passed;
        qDebug().noquote() << (condition ? "[PASS]" : "[FAIL]") << name;
    };
    qDebug() << "\n===== SessionManager Tests =====";
    DesktopSession session;
    session.id = "plasma";
    session.name = "KDE Plasma";
    session.description = "Plasma Desktop";
    session.type = "Wayland";
    session.executable = "startplasma-wayland";
    session.filePath = "/usr/share/wayland-sessions/plasma.desktop";
    check("Valid Wayland session", session.isValid());
    auto x11 = session;
    x11.type = "X11";
    check("Valid X11 session", x11.isValid());
    check("Reject empty session", !DesktopSession{}.isValid());
    auto missingId = session;
    missingId.id.clear();
    check("Reject missing session ID", !missingId.isValid());
    auto missingName = session;
    missingName.name.clear();
    check("Reject missing session name", !missingName.isValid());
    auto invalidType = session;
    invalidType.type = "Unknown";
    check("Reject invalid session type", !invalidType.isValid());
#ifndef Q_OS_LINUX
    check("Windows platform detection", !manager.isSupported());
    check("Current desktop on Windows", manager.currentDesktop() == "N/A");
    check("Current session on Windows", manager.currentSession() == "N/A");
    check("Current session type on Windows", manager.currentSessionType() == "N/A");
    check("Installed sessions on Windows", manager.installedSessions().isEmpty());
    check("Available sessions on Windows", manager.availableSessions().isEmpty());
    check("Session count on Windows", manager.sessionCount() == 0);
    check("Wayland unavailable on Windows", !manager.hasWaylandSessions());
    check("X11 unavailable on Windows", !manager.hasX11Sessions());
#endif
    qDebug() << "\n===== SessionManager Test Summary =====";
    qDebug() << "Total tests:" << total;
    qDebug() << "Passed:" << passed;
    qDebug() << "Failed:" << total - passed;
    qDebug() << "====================================\n";
}

static void testInstallerService()
{
    InstallerService installer;

    AptManager apt;
    PacmanManager pacman;
    DnfManager dnf;
    ZypperManager zypper;

    int passed = 0;
    int total = 0;

    auto check = [&](const QString &name, bool condition)
    {
        recordBackendCheck(condition);
        total++;

        if (condition)
            passed++;

        qDebug().noquote()
            << (condition ? "[PASS]" : "[FAIL]")
            << name;
    };

    qDebug() << "\n===== InstallerService Tests =====";

    // Create a test desktop environment
    DesktopEnvironment kde;

    kde.id = "kde-plasma";
    kde.name = "KDE Plasma";
    kde.description = "Modern desktop environment.";

    kde.supportedDistros = {
        "ubuntu",
        "debian",
        "arch",
        "fedora",
        "opensuse"
    };

    kde.packages["ubuntu"] = {"kde-plasma-desktop"};
    kde.packages["debian"] = {"kde-plasma-desktop"};
    kde.packages["arch"] = {"plasma-meta"};
    kde.packages["fedora"] = {"plasma-desktop"};
    kde.packages["opensuse"] = {"plasma6-desktop"};

    // Test 1: APT installation
    auto aptInstall =
        installer.prepareInstall(kde, "ubuntu", apt);

    check("Prepare APT installation",
          aptInstall.valid &&
          aptInstall.command.program == "apt-get" &&
          aptInstall.command.arguments ==
              QStringList{
                  "install", "--", "kde-plasma-desktop"
              });

    // Test 2: APT removal
    auto aptRemove =
        installer.prepareRemove(kde, "ubuntu", apt);

    check("Prepare APT removal",
          aptRemove.valid &&
          aptRemove.operation == InstallOperation::Remove &&
          aptRemove.command.program == "apt-get" &&
          aptRemove.command.arguments ==
              QStringList{
                  "remove", "--", "kde-plasma-desktop"
              });

    // Test 3: Pacman installation
    auto pacmanInstall =
        installer.prepareInstall(kde, "arch", pacman);

    check("Prepare Pacman installation",
          pacmanInstall.valid &&
          pacmanInstall.command.program == "pacman" &&
          pacmanInstall.command.arguments ==
              QStringList{
                  "-S", "--needed", "--", "plasma-meta"
              });

    // Test 4: Pacman removal
    auto pacmanRemove =
        installer.prepareRemove(kde, "arch", pacman);

    check("Prepare Pacman removal",
          pacmanRemove.valid &&
          pacmanRemove.command.program == "pacman" &&
          pacmanRemove.command.arguments ==
              QStringList{"-R", "--", "plasma-meta"});

    // Test 5: DNF installation
    auto dnfInstall =
        installer.prepareInstall(kde, "fedora", dnf);

    check("Prepare DNF installation",
          dnfInstall.valid &&
          dnfInstall.command.program == "dnf" &&
          dnfInstall.command.arguments ==
              QStringList{
                  "install", "--", "plasma-desktop"
              });

    // Test 6: Zypper installation
    auto zypperInstall =
        installer.prepareInstall(kde, "opensuse", zypper);

    check("Prepare Zypper installation",
          zypperInstall.valid &&
          zypperInstall.command.program == "zypper" &&
          zypperInstall.command.arguments ==
              QStringList{
                  "install", "--", "plasma6-desktop"
              });

    // Test 7: Invalid desktop environment
    DesktopEnvironment invalidEnvironment;

    auto invalidPlan =
        installer.prepareInstall(
            invalidEnvironment, "ubuntu", apt
        );

    check("Reject invalid desktop environment",
          !invalidPlan.valid &&
          !invalidPlan.errorMessage.isEmpty());

    // Test 8: Unsupported distribution
    auto unsupported =
        installer.prepareInstall(kde, "windows", apt);

    check("Reject unsupported distribution",
          !unsupported.valid &&
          !unsupported.errorMessage.isEmpty());

    // Test 9: Empty distribution
    auto emptyDistribution =
        installer.prepareInstall(kde, "", apt);

    check("Reject empty distribution",
          !emptyDistribution.valid);

    // Test 10: Package manager mismatch
    auto mismatch =
        installer.prepareInstall(kde, "ubuntu", pacman);

    check("Reject package manager mismatch",
          !mismatch.valid &&
          mismatch.command.program.isEmpty());

    // Test 11: Missing packages
    DesktopEnvironment missingPackages = kde;

    missingPackages.packages.remove("ubuntu");

    auto missingPlan =
        installer.prepareInstall(
            missingPackages, "ubuntu", apt
        );

    check("Reject missing package definitions",
          !missingPlan.valid);

    // Test 12: Invalid package names
    DesktopEnvironment invalidPackages = kde;

    invalidPackages.packages["ubuntu"] = {
        "--help"
    };

    auto invalidPackagePlan =
        installer.prepareInstall(
            invalidPackages, "ubuntu", apt
        );

    check("Reject invalid package names",
          !invalidPackagePlan.valid &&
          invalidPackagePlan.command.program.isEmpty());

    // Test 13: Duplicate package handling
    DesktopEnvironment duplicatePackages = kde;

    duplicatePackages.packages["ubuntu"] = {
        "kde-plasma-desktop",
        "kde-plasma-desktop"
    };

    auto duplicatePlan =
        installer.prepareInstall(
            duplicatePackages, "ubuntu", apt
        );

    check("Remove duplicate package names",
          duplicatePlan.valid &&
          duplicatePlan.packages.size() == 1);

    // Test 14: Distribution normalization
    auto normalized =
        installer.prepareInstall(
            kde, "  UBUNTU  ", apt
        );

    check("Normalize distribution name",
          normalized.valid &&
          normalized.distribution == "ubuntu");

    // Test 15: Administrative privilege requirement
    check("Installation requires privileges",
          aptInstall.valid &&
          aptInstall.requiresPrivileges &&
          aptRemove.valid &&
          aptRemove.requiresPrivileges);

    qDebug() << "\n===== InstallerService Test Summary =====";
    qDebug() << "Total tests:" << total;
    qDebug() << "Passed:" << passed;
    qDebug() << "Failed:" << total - passed;
    qDebug() << "=========================================\n";
}


//test functions for backend components
static void testPrivilegeService()
{
    PrivilegeService privilege;

    int passed = 0;
    int total = 0;

    auto check = [&](const QString &name, bool condition)
    {
        recordBackendCheck(condition);
        total++;

        if (condition)
            passed++;

        qDebug().noquote()
            << (condition ? "[PASS]" : "[FAIL]")
            << name;
    };

    qDebug() << "\n===== PrivilegeService Tests =====";

    // Check status message
    check("Status message is not empty",
          !privilege.statusMessage().isEmpty());

#ifndef Q_OS_LINUX

    // Windows platform rejection
    check("Unsupported platform detection",
          !privilege.isSupported());

    // Polkit availability
    check("Polkit unavailable on Windows",
          !privilege.isPolkitAvailable());

    // Root detection
    check("Root privileges unavailable on Windows",
          !privilege.isRunningAsRoot());

    // Executable path validation
    check("Empty Polkit executable path",
          privilege.polkitExecutable().isEmpty());

    // Privileged helper detection
    check("Privileged helper unavailable on Windows",
          !privilege.isHelperAvailable());

    // Status message validation
    check("Correct unsupported platform message",
          privilege.statusMessage() ==
          "Administrative operations are only supported on Linux.");

#endif

    qDebug() << "\n===== PrivilegeService Test Summary =====";
    qDebug() << "Total tests:" << total;
    qDebug() << "Passed:" << passed;
    qDebug() << "Failed:" << total - passed;
    qDebug() << "=========================================\n";
}





// Test functions for backend components
static void testPackageManagerFactory()
{
    int passed = 0;
    int total = 0;

    auto check = [&](const QString &name, bool condition)
    {
        recordBackendCheck(condition);
        total++;

        if (condition)
            passed++;

        qDebug().noquote()
            << (condition ? "[PASS]" : "[FAIL]")
            << name;
    };

    qDebug() << "\n===== PackageManagerFactory Tests =====";

    // Test APT creation
    auto apt = PackageManagerFactory::create("APT");

    check("Create APT manager",
          apt && apt->name() == "APT");

    // Test Pacman creation
    auto pacman = PackageManagerFactory::create("Pacman");

    check("Create Pacman manager",
          pacman && pacman->name() == "Pacman");

    // Test DNF creation
    auto dnf = PackageManagerFactory::create("DNF");

    check("Create DNF manager",
          dnf && dnf->name() == "DNF");

    // Test Zypper creation
    auto zypper = PackageManagerFactory::create("Zypper");

    check("Create Zypper manager",
          zypper && zypper->name() == "Zypper");

    // Test case-insensitive creation
    auto lowercase = PackageManagerFactory::create("apt");

    check("Lowercase manager name",
          lowercase && lowercase->name() == "APT");

    auto uppercase = PackageManagerFactory::create("PACMAN");

    check("Uppercase manager name",
          uppercase && uppercase->name() == "Pacman");

    // Test whitespace handling
    auto whitespace =
        PackageManagerFactory::create("  dnf  ");

    check("Whitespace handling",
          whitespace && whitespace->name() == "DNF");

    // Test unsupported managers
    check("Reject unsupported manager",
          PackageManagerFactory::create("unknown")
              == nullptr);

    check("Reject empty manager name",
          PackageManagerFactory::create("")
              == nullptr);

    // Test supported managers list
    QStringList supported =
        PackageManagerFactory::supportedManagers();

    check("Supported manager count",
          supported.size() == 4);

    check("All supported managers listed",
          supported.contains("APT") &&
          supported.contains("Pacman") &&
          supported.contains("DNF") &&
          supported.contains("Zypper"));

    // Test isSupported function
    check("Recognize supported manager",
          PackageManagerFactory::isSupported("APT"));

    check("Case-insensitive support check",
          PackageManagerFactory::isSupported("zYpPeR"));

    check("Reject unsupported manager check",
          !PackageManagerFactory::isSupported("unknown"));

    // Test automatic detection on Windows
#ifndef Q_OS_LINUX

    SystemDetector detector;

    auto detected =
        PackageManagerFactory::detect(detector);

    check("Reject automatic detection on Windows",
          detected == nullptr);

#endif

    qDebug() << "\n===== Factory Test Summary =====";
    qDebug() << "Total tests:" << total;
    qDebug() << "Passed:" << passed;
    qDebug() << "Failed:" << total - passed;
    qDebug() << "================================\n";
}

// Zypper Manager Tests
static void testZypperManager()
{
    ZypperManager zypper;

    int passed = 0;
    int total = 0;

    auto check = [&](const QString &name, bool condition)
    {
        recordBackendCheck(condition);
        total++;

        if (condition)
            passed++;

        qDebug().noquote()
            << (condition ? "[PASS]" : "[FAIL]")
            << name;
    };

    qDebug() << "\n===== Zypper Manager Tests =====";

    check("Package manager name",
          zypper.name() == "Zypper");

#ifndef Q_OS_LINUX
    check("Zypper unavailable on Windows",
          !zypper.isAvailable());
#endif

    PackageCommand install =
        zypper.installCommand({"plasma6-desktop"});

    check("Single package installation",
          install.program == "zypper" &&
          install.arguments == QStringList{
              "install", "--", "plasma6-desktop"
          });

    PackageCommand multiple =
        zypper.installCommand({
            "gnome-shell", "xfce4-session"
        });

    check("Multiple package installation",
          multiple.program == "zypper" &&
          multiple.arguments == QStringList{
              "install", "--",
              "gnome-shell", "xfce4-session"
          });

    PackageCommand remove =
        zypper.removeCommand({"plasma6-desktop"});

    check("Package removal",
          remove.program == "zypper" &&
          remove.arguments == QStringList{
              "remove", "--", "plasma6-desktop"
          });

    PackageCommand update =
        zypper.updateCommand();

    check("Repository refresh",
          update.program == "zypper" &&
          update.arguments == QStringList{
              "refresh"
          });

    check("Reject empty package list",
          zypper.installCommand({})
              .program.isEmpty());

    check("Reject invalid package name",
          zypper.installCommand({"invalid package"})
              .program.isEmpty());

    check("Reject command option injection",
          zypper.installCommand({"--no-gpg-checks"})
              .program.isEmpty());

    check("Reject shell command injection",
          zypper.installCommand({"plasma;whoami"})
              .program.isEmpty());

    check("Reject Zypper action suffix",
          zypper.installCommand({"gnome-shell-"})
              .program.isEmpty() &&
          zypper.removeCommand({"gnome-shell+"})
              .program.isEmpty());

#ifndef Q_OS_LINUX
    check("Installed package query on Windows",
          !zypper.isInstalled("plasma6-desktop"));

    check("Installed package list on Windows",
          zypper.installedPackages().isEmpty());
#endif

    qDebug() << "\n===== Zypper Test Summary =====";
    qDebug() << "Total tests:" << total;
    qDebug() << "Passed:" << passed;
    qDebug() << "Failed:" << total - passed;
    qDebug() << "===============================\n";
}


// APT Manager Tests
static void testAptManager()
{
    AptManager apt;

    int passed = 0;
    int total = 0;

    auto check = [&](const QString &name, bool condition)
    {
        recordBackendCheck(condition);
        total++;

        if (condition)
            passed++;

        qDebug().noquote()
            << (condition ? "[PASS]" : "[FAIL]")
            << name;
    };

    qDebug() << "\n===== APT Manager Tests =====";

    check("Package manager name",
          apt.name() == "APT");

#ifndef Q_OS_LINUX
    check("APT unavailable on Windows",
          !apt.isAvailable());
#endif

    PackageCommand install =
        apt.installCommand({"kde-plasma-desktop"});

    check("Single package installation",
          install.program == "apt-get" &&
          install.arguments == QStringList{
              "install", "--", "kde-plasma-desktop"
          });

    PackageCommand multiple =
        apt.installCommand({"gnome-shell", "xfce4"});

    check("Multiple package installation",
          multiple.program == "apt-get" &&
          multiple.arguments == QStringList{
              "install", "--", "gnome-shell", "xfce4"
          });

    PackageCommand remove =
        apt.removeCommand({"kde-plasma-desktop"});

    check("Package removal",
          remove.program == "apt-get" &&
          remove.arguments == QStringList{
              "remove", "--", "kde-plasma-desktop"
          });

    PackageCommand update = apt.updateCommand();

    check("Package database refresh",
          update.program == "apt-get" &&
          update.arguments == QStringList{"update"});

    check("Reject empty package list",
          apt.installCommand({}).program.isEmpty());

    check("Reject invalid package name",
          apt.installCommand({"invalid package"})
              .program.isEmpty());

    check("Reject command option injection",
          apt.installCommand({"--help"})
              .program.isEmpty());

    check("Reject APT action suffix",
          apt.installCommand({"gnome-shell-"})
              .program.isEmpty() &&
          apt.removeCommand({"gnome-shell+"})
              .program.isEmpty());

#ifndef Q_OS_LINUX
    check("Installed package query on Windows",
          !apt.isInstalled("gnome-shell"));

    check("Installed package list on Windows",
          apt.installedPackages().isEmpty());
#endif

    qDebug() << "\n===== APT Test Summary =====";
    qDebug() << "Total tests:" << total;
    qDebug() << "Passed:" << passed;
    qDebug() << "Failed:" << total - passed;
    qDebug() << "============================\n";
}

// Pacman Manager Tests
static void testPacmanManager()
{
    PacmanManager pacman;

    int passed = 0;
    int total = 0;

    auto check = [&](const QString &name, bool condition)
    {
        recordBackendCheck(condition);
        total++;

        if (condition)
            passed++;

        qDebug().noquote()
            << (condition ? "[PASS]" : "[FAIL]")
            << name;
    };

    qDebug() << "\n===== Pacman Manager Tests =====";

    check("Package manager name",
          pacman.name() == "Pacman");

#ifndef Q_OS_LINUX
    check("Pacman unavailable on Windows",
          !pacman.isAvailable());
#endif

    PackageCommand install =
        pacman.installCommand({"plasma-meta"});

    check("Single package installation",
          install.program == "pacman" &&
          install.arguments == QStringList{
              "-S", "--needed", "--", "plasma-meta"
          });

    PackageCommand multiple =
        pacman.installCommand({"plasma-meta", "hyprland"});

    check("Multiple package installation",
          multiple.program == "pacman" &&
          multiple.arguments == QStringList{
              "-S", "--needed", "--",
              "plasma-meta", "hyprland"
          });

    PackageCommand remove =
        pacman.removeCommand({"plasma-meta"});

    check("Package removal",
          remove.program == "pacman" &&
          remove.arguments == QStringList{
              "-R", "--", "plasma-meta"
          });

    PackageCommand update = pacman.updateCommand();

    check("Full system upgrade command",
          update.program == "pacman" &&
          update.arguments == QStringList{"-Syu"});

    check("Reject empty package list",
          pacman.installCommand({}).program.isEmpty());

    check("Reject invalid package name",
          pacman.installCommand({"invalid package"})
              .program.isEmpty());

    check("Reject command option injection",
          pacman.installCommand({"--noconfirm"})
              .program.isEmpty());

    check("Reject shell command injection",
          pacman.installCommand({"plasma;whoami"})
              .program.isEmpty());

#ifndef Q_OS_LINUX
    check("Installed package query on Windows",
          !pacman.isInstalled("plasma-meta"));

    check("Installed package list on Windows",
          pacman.installedPackages().isEmpty());
#endif

    qDebug() << "\n===== Pacman Test Summary =====";
    qDebug() << "Total tests:" << total;
    qDebug() << "Passed:" << passed;
    qDebug() << "Failed:" << total - passed;
    qDebug() << "===============================\n";
}



static void testDnfManager()
{
    DnfManager dnf;

    int passed = 0;
    int total = 0;

    auto check = [&](const QString &name, bool condition)
    {
        recordBackendCheck(condition);
        total++;

        if (condition)
            passed++;

        qDebug().noquote()
            << (condition ? "[PASS]" : "[FAIL]")
            << name;
    };

    qDebug() << "\n===== DNF Manager Tests =====";

    check("Package manager name",
          dnf.name() == "DNF");

#ifndef Q_OS_LINUX
    check("DNF unavailable on Windows",
          !dnf.isAvailable());
#endif

    PackageCommand install =
        dnf.installCommand({"plasma-desktop"});

    check("Single package installation",
          install.program == "dnf" &&
          install.arguments == QStringList{
              "install", "--", "plasma-desktop"
          });

    PackageCommand multiple =
        dnf.installCommand({
            "gnome-shell", "xfce4-session"
        });

    check("Multiple package installation",
          multiple.program == "dnf" &&
          multiple.arguments == QStringList{
              "install", "--",
              "gnome-shell", "xfce4-session"
          });

    PackageCommand remove =
        dnf.removeCommand({"plasma-desktop"});

    check("Package removal",
          remove.program == "dnf" &&
          remove.arguments == QStringList{
              "remove", "--", "plasma-desktop"
          });

    PackageCommand update = dnf.updateCommand();

    check("Repository metadata refresh",
          update.program == "dnf" &&
          update.arguments == QStringList{
              "makecache", "--refresh"
          });

    check("Reject empty package list",
          dnf.installCommand({}).program.isEmpty());

    check("Reject invalid package name",
          dnf.installCommand({"invalid package"})
              .program.isEmpty());

    check("Reject command option injection",
          dnf.installCommand({"--nogpgcheck"})
              .program.isEmpty());

    check("Reject shell command injection",
          dnf.installCommand({"plasma;whoami"})
              .program.isEmpty());

#ifndef Q_OS_LINUX
    check("Installed package query on Windows",
          !dnf.isInstalled("plasma-desktop"));

    check("Installed package list on Windows",
          dnf.installedPackages().isEmpty());
#endif

    qDebug() << "\n===== DNF Test Summary =====";
    qDebug() << "Total tests:" << total;
    qDebug() << "Passed:" << passed;
    qDebug() << "Failed:" << total - passed;
    qDebug() << "============================\n";
}


// Main application

int main(int argc, char *argv[])
{
    QGuiApplication app(argc, argv);

    app.setApplicationName("DeskStore");
    app.setOrganizationName("DeskStore");

    QQuickStyle::setStyle("Basic");

    // Keep the legacy Windows development startup checks, but never run them
    // automatically on real Linux systems.
    const bool testsOnly = app.arguments().contains(QStringLiteral("--backend-tests-only"));
#ifdef Q_OS_WIN
    const bool runTests = true;
#else
    const bool runTests = testsOnly;
#endif
    if (runTests) {
    testAptManager();
    testPacmanManager();
    testDnfManager();
    testZypperManager();
    testPackageManagerFactory();
    testPrivilegeService();
    testInstallerService();
    testSessionManager();
    testEnvironmentManager();
    testOperationExecutor();
    testAsynchronousExecution();
    }

    // Run the existing suite without opening the window when invoked by CTest.
    if (testsOnly)
    {
        qDebug() << "Backend tests:" << backendChecks
                 << "Failed:" << backendFailures;
        return backendFailures == 0 ? 0 : 1;
    }

    // Initialize system detector
    SystemDetector systemDetector;

    // Initialize EnvironmentManager
    EnvironmentManager environmentManager;
    OperationExecutor operationExecutor(nullptr, true);
    environmentManager.setOperationExecutor(&operationExecutor);

    if (!environmentManager.initialize())
    {
        qCritical() << "Backend initialization failed:"
                    << environmentManager.lastError();

        return -1;
    }

    // Display backend information
    qDebug() << "===== DeskStore Backend =====";

    qDebug() << "Backend initialized successfully";

    qDebug() << "Distribution:"
             << environmentManager.distribution();

    qDebug() << "Package manager:"
             << environmentManager.packageManagerName();

    qDebug() << "Total environments:"
             << environmentManager.environmentCount();

    qDebug() << "Compatible environments:"
             << environmentManager
                    .compatibleEnvironments().size();

    qDebug() << "=============================";

    // Initialize QML engine
    QQmlApplicationEngine engine;

    // Register EnvironmentManager with QML
    engine.rootContext()->setContextProperty(
        "environmentManager",
        &environmentManager
    );

    // Register SystemDetector with QML
    engine.rootContext()->setContextProperty(
        "systemDetector",
        &systemDetector
    );

    // Preserve existing Explore page compatibility
    engine.rootContext()->setContextProperty(
        "environmentCatalog",
        environmentManager.allEnvironments()
    );


    engine.rootContext()->setContextProperty(
    "operationExecutor",
    &operationExecutor
);

qDebug() << "Operation executor initialized:"
         << !operationExecutor.isBusy();

qDebug() << "OperationExecutor registered with QML";
    // Load main application window
    engine.loadFromModule("DeskStore", "Main");

    // Check if QML loaded successfully
    if (engine.rootObjects().isEmpty())
    {
        qCritical() << "Failed to load QML interface";

        return -1;
    }

    // Start application event loop
    return app.exec();
}
