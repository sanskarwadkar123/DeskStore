
#include "OperationExecutor.h"
#include "PackageOperationPolicy.h"
#include "PrivilegeService.h"
#include "../core/DistributionProfile.h"

#include <QCoreApplication>
#include <QDir>
#include <QFileInfo>
#include <QScopedValueRollback>
#include <QSysInfo>

// Constructor
OperationExecutor::OperationExecutor(QObject *parent, bool enableRealOperations)
    : QObject(parent), m_realOperationsEnabled(enableRealOperations)
{
    m_process.setProcessChannelMode(
        QProcess::SeparateChannels
    );

    connect(
        &m_process,
        &QProcess::started,
        this,
        &OperationExecutor::handleProcessStarted
    );

    connect(
        &m_process,
        &QProcess::readyReadStandardOutput,
        this,
        &OperationExecutor::handleStandardOutput
    );

    connect(
        &m_process,
        &QProcess::readyReadStandardError,
        this,
        &OperationExecutor::handleStandardError
    );

    connect(
        &m_process,
        &QProcess::finished,
        this,
        &OperationExecutor::handleProcessFinished
    );

    connect(
        &m_process,
        &QProcess::errorOccurred,
        this,
        &OperationExecutor::handleProcessError
    );

    connect(&m_process, &QProcess::stateChanged,
            this, &OperationExecutor::testCancellationChanged);
}

// Return operation state
OperationExecutor::OperationState
OperationExecutor::state() const
{
    return m_state;
}

// Check whether an operation is active
bool OperationExecutor::isBusy() const
{
    return m_finalizing
        || m_transitioning
        || m_state == OperationState::Validating
        || m_state == OperationState::AwaitingAuthorization
        || m_state == OperationState::Running
        || m_process.state() != QProcess::NotRunning;
}

// Return accumulated output
QString OperationExecutor::output() const
{
    return m_output;
}

// Return latest error
QString OperationExecutor::lastError() const
{
    return m_lastError;
}

bool OperationExecutor::canCancelTestOperation() const
{
    return m_testOperation && !m_cancelRequested && !m_finalizing
        && !m_completionReported && !m_transitioning
        && m_state == OperationState::Running
        && m_process.state() == QProcess::Running;
}

bool OperationExecutor::testCancellationPending() const
{
    return m_testOperation && m_cancelRequested;
}

QString OperationExecutor::realOperationBlockReason() const
{
    PrivilegeService privilege;
    if (!m_realOperationsEnabled || !privilege.isSupported())
        return "Package execution is disabled. Real operations require Linux.";
    if (privilege.isRunningAsRoot()) return "Run DeskStore as your normal user, not root.";
    const auto detected = DistributionProfile::detect();
    if (detected.profile.isEmpty()) return detected.blockedReason;
    if (!privilege.isPolkitAvailable()) return "Polkit is unavailable.";
    if (!privilege.isHelperAvailable()) return "The trusted DeskStore helper is not installed.";
    return {};
}

// Update operation state
void OperationExecutor::setState(OperationState state)
{
    if (m_state == state)
        return;

    m_state = state;

    emit stateChanged();
    emit busyChanged();
    emit testCancellationChanged();
}

// Update error message
void OperationExecutor::setError(const QString &error)
{
    if (m_lastError == error)
        return;

    m_lastError = error;

    emit lastErrorChanged();
}

// Append process output
void OperationExecutor::appendOutput(const QString &text)
{
    if (text.isEmpty())
        return;

    m_output += text;

    emit outputChanged();
    emit outputReceived(text);
}

// Clear previous operation information
void OperationExecutor::clearOperationData()
{
    m_testOperation = false;
    m_realOperation = false;
    m_authorized = false;
    m_authorizationBuffer.clear();
    m_cancelRequested = false;
    m_completionReported = false;
    emit testCancellationChanged();

    if (!m_output.isEmpty())
    {
        m_output.clear();

        emit outputChanged();
    }

    setError(QString());
}

// Locate development test worker
QString OperationExecutor::testWorkerPath() const
{
#ifdef Q_OS_WIN

    const QString executableName =
        QStringLiteral("DeskStoreTestWorker.exe");

#else

    const QString executableName =
        QStringLiteral("DeskStoreTestWorker");

#endif

    const QDir applicationDirectory(
        QCoreApplication::applicationDirPath()
    );

    return applicationDirectory.absoluteFilePath(
        executableName
    );
}

// Convert test mode to command argument
QString OperationExecutor::testModeArgument(
    TestMode mode
) const
{
    switch (mode)
    {
        case TestMode::Success:
            return QStringLiteral("success");

        case TestMode::Failure:
            return QStringLiteral("failure");

        case TestMode::Slow:
            return QStringLiteral("slow");
    }

    return QString();
}

// Centralized operation completion
void OperationExecutor::finalizeOperation(
    OperationState finalState,
    const QString &errorMessage
)
{
    // Prevent duplicate completion
    if (m_completionReported || m_finalizing)
        return;

    m_finalizing = true;
    m_completionReported = true;

    m_testOperation = false;
    m_cancelRequested = false;
    emit testCancellationChanged();

    // Successful operation
    if (finalState == OperationState::Completed)
    {
        setError(QString());

        appendOutput(
            QStringLiteral(
                "Operation completed successfully.\n"
            )
        );
    }

    // Cancelled operation
    else if (finalState == OperationState::Cancelled)
    {
        setError(QString());

        appendOutput(
            QStringLiteral(
                "Operation cancelled by user.\n"
            )
        );
    }

    // Failed operation
    else
    {
        setError(
            errorMessage.isEmpty()
                ? QStringLiteral("Operation failed.")
                : errorMessage
        );

        appendOutput(
            QStringLiteral("Error: ") +
            m_lastError +
            QStringLiteral("\n")
        );
    }

    setState(finalState);

    if (finalState == OperationState::Cancelled)
    {
        emit operationCancelled();
    }

    emit operationFinished(
        finalState == OperationState::Completed
    );

    m_finalizing = false;

    emit busyChanged();
}

// Validate real package operation
bool OperationExecutor::startOperation(
    const InstallationPlan &plan
)
{
    if (isBusy())
        return false;

    {
        QScopedValueRollback<bool> guard(
            m_transitioning, true
        );

        clearOperationData();

        setState(OperationState::Validating);
    }

    auto fail = [this](const QString &message)
    {
        finalizeOperation(
            OperationState::Failed,
            message
        );

        return false;
    };

    if (!plan.valid)
    {
        return fail(
            plan.errorMessage.isEmpty()
                ? QStringLiteral("Invalid installation plan.")
                : plan.errorMessage
        );
    }

    if (plan.environmentId.trimmed().isEmpty())
    {
        return fail(
            QStringLiteral("Environment ID is empty.")
        );
    }

    if (plan.environmentName.trimmed().isEmpty())
    {
        return fail(
            QStringLiteral("Environment name is empty.")
        );
    }

    if (plan.packages.isEmpty())
    {
        return fail(
            QStringLiteral("No packages specified.")
        );
    }

    if (plan.command.program.trimmed().isEmpty())
    {
        return fail(
            QStringLiteral("Command program is empty.")
        );
    }

    if (plan.command.arguments.isEmpty())
    {
        return fail(
            QStringLiteral("Command arguments are empty.")
        );
    }

    if (!plan.requiresPrivileges)
    {
        return fail(
            QStringLiteral(
                "Package operations require administrative authorization."
            )
        );
    }

    appendOutput(
        QStringLiteral(
            "Basic operation plan validation passed.\n"
        )
    );

    appendOutput(
        QStringLiteral("Environment: ") +
        plan.environmentName +
        QStringLiteral("\n")
    );

    appendOutput(
        QStringLiteral("Package manager: ") +
        plan.packageManager +
        QStringLiteral("\n")
    );

    appendOutput(
        QStringLiteral("Packages: ") +
        plan.packages.join(QStringLiteral(", ")) +
        QStringLiteral("\n")
    );

    const QString blocked = realOperationBlockReason();
    if (!blocked.isEmpty()) return fail(blocked);
    const QString distribution = DistributionProfile::detect().profile;
    const auto expected = PackageOperationPolicy::targets(distribution, plan.environmentId);
    if (expected.isEmpty() || plan.distribution != distribution || expected != plan.packages)
        return fail("Operation does not match the trusted catalog for this system.");
    if (plan.operation != InstallOperation::Install && plan.operation != InstallOperation::Remove)
        return fail("Invalid operation.");

    PrivilegeService privilege;
    m_realOperation = true;
    m_process.setProgram(privilege.polkitExecutable());
    m_process.setArguments({"--disable-internal-agent", PackageOperationPolicy::helperPath,
        plan.operation == InstallOperation::Install ? "install" : "remove", plan.environmentId});
    m_process.setWorkingDirectory("/");
    m_process.setStandardInputFile(QProcess::nullDevice());
    setState(OperationState::AwaitingAuthorization);
    appendOutput("Waiting for administrative authorization.\n");
    m_process.start();
    return true;
}

// Start asynchronous test operation
bool OperationExecutor::startTestOperation(
    TestMode mode
)
{
    if (isBusy())
        return false;

    {
        QScopedValueRollback<bool> guard(
            m_transitioning, true
        );

        clearOperationData();

        setState(OperationState::Validating);
    }

    auto fail = [this](const QString &message)
    {
        finalizeOperation(
            OperationState::Failed,
            message
        );

        return false;
    };

    const QString argument =
        testModeArgument(mode);

    if (argument.isEmpty())
    {
        return fail(
            QStringLiteral("Invalid test operation mode.")
        );
    }

    const QString workerPath =
        testWorkerPath();

    const QFileInfo workerInfo(workerPath);

    if (!workerInfo.exists() ||
        !workerInfo.isFile() ||
        !workerInfo.isExecutable())
    {
        return fail(
            QStringLiteral("Test worker is unavailable: ") +
            workerPath
        );
    }

    m_testOperation = true;
    m_cancelRequested = false;

    appendOutput(
        QStringLiteral("Preparing test operation.\n")
    );

    appendOutput(
        QStringLiteral("Test mode: ") +
        argument +
        QStringLiteral("\n")
    );

    appendOutput(
        QStringLiteral("Worker: ") +
        workerPath +
        QStringLiteral("\n")
    );

    m_process.setProgram(workerPath);

    m_process.setArguments(
        QStringList{argument}
    );

    m_process.setWorkingDirectory(
        workerInfo.absolutePath()
    );

    // Start without blocking the application
    m_process.start();

    return true;
}

// Request cancellation
bool OperationExecutor::cancelOperation()
{
    if (!canCancelTestOperation())
        return false;

    m_cancelRequested = true;

    emit testCancellationChanged();

    appendOutput(
        QStringLiteral("Cancellation requested.\n")
    );

    // Only terminate the harmless test worker
    m_process.kill();

    return true;
}

// Reset executor
bool OperationExecutor::reset()
{
    if (isBusy())
        return false;

    {
        QScopedValueRollback<bool> guard(
            m_transitioning, true
        );

        clearOperationData();

        setState(OperationState::Idle);
    }

    emit busyChanged();

    return true;
}

// Handle successful process startup
void OperationExecutor::handleProcessStarted()
{
    if (m_completionReported)
        return;

    // pkexec starting is not proof that authorization has been granted.
    if (m_realOperation) return;

    setState(OperationState::Running);

    appendOutput(
        QStringLiteral("Process started.\n")
    );

    emit operationStarted();
}

// Read standard output
void OperationExecutor::handleStandardOutput()
{
    QByteArray data =
        m_process.readAllStandardOutput();

    if (m_realOperation && !m_authorized) {
        m_authorizationBuffer.append(data);
        const auto newline = m_authorizationBuffer.indexOf('\n');
        if (newline < 0 && m_authorizationBuffer.size() < 4096) return;
        if (newline >= 0 && m_authorizationBuffer.left(newline).trimmed()
                == PackageOperationPolicy::authorizedMarker) {
            m_authorized = true;
            setState(OperationState::Running);
            appendOutput("Authorization granted.\n");
            emit operationStarted();
            data = m_authorizationBuffer.mid(newline + 1);
        } else {
            data = m_authorizationBuffer;
        }
        m_authorizationBuffer.clear();
    }

    appendOutput(
        QString::fromLocal8Bit(data)
    );
}

// Read standard error
void OperationExecutor::handleStandardError()
{
    const QByteArray data =
        m_process.readAllStandardError();

    appendOutput(
        QString::fromLocal8Bit(data)
    );
}

// Handle process completion
void OperationExecutor::handleProcessFinished(
    int exitCode,
    QProcess::ExitStatus exitStatus
)
{
    if (m_completionReported || m_finalizing)
        return;

    // Read remaining process output
    handleStandardOutput();
    handleStandardError();

    if (m_realOperation && !m_authorized) {
        appendOutput(QString::fromLocal8Bit(m_authorizationBuffer));
        m_authorizationBuffer.clear();
        if (exitStatus == QProcess::NormalExit && exitCode == 126)
            finalizeOperation(OperationState::Cancelled);
        else
            finalizeOperation(OperationState::Failed, "Authorization or helper startup failed.");
        return;
    }

    // Normal successful completion takes priority
    // if the process finished before cancellation.
    if (exitStatus == QProcess::NormalExit &&
        exitCode == 0)
    {
        finalizeOperation(
            OperationState::Completed
        );

        return;
    }

    // Intentional cancellation
    if (m_testOperation && m_cancelRequested)
    {
        finalizeOperation(
            OperationState::Cancelled
        );

        return;
    }

    // Unexpected crash
    if (exitStatus == QProcess::CrashExit)
    {
        finalizeOperation(
            OperationState::Failed,

            m_lastError.isEmpty()
                ? QStringLiteral("Process crashed.")
                : m_lastError
        );

        return;
    }

    // Non-zero exit code
    finalizeOperation(
        OperationState::Failed,

        QStringLiteral(
            "Process exited with code %1."
        ).arg(exitCode)
    );
}

// Handle process errors
void OperationExecutor::handleProcessError(
    QProcess::ProcessError error
)
{
    if (m_completionReported || m_finalizing)
        return;

    // Ignore expected crash from cancellation
    if (m_testOperation &&
        m_cancelRequested &&
        error == QProcess::Crashed)
    {
        return;
    }

    const QString message =
        m_process.errorString();

    // FailedToStart does not normally emit finished()
    if (error == QProcess::FailedToStart)
    {
        finalizeOperation(
            OperationState::Failed,

            QStringLiteral("Failed to start process: ") +
            message
        );

        return;
    }

    // Record other process errors
    setError(message);

    appendOutput(
        QStringLiteral("Process error: ") +
        message +
        QStringLiteral("\n")
    );

    // For crashes, wait for finished() to finalize.
}
bool OperationExecutor::runTestOperation()
{
    return startTestOperation(TestMode::Slow);
}

bool OperationExecutor::cancelTestOperation()
{
    return cancelOperation();
}
