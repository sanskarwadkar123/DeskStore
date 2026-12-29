
#pragma once

#include <QObject>
#include <QString>
#include <QProcess>
#include <QtQml/qqmlregistration.h>

#include "InstallerService.h"

class OperationExecutor : public QObject
{
    Q_OBJECT
    QML_ELEMENT
    QML_UNCREATABLE("OperationExecutor is provided by DeskStore")

    Q_PROPERTY(OperationState state READ state NOTIFY stateChanged)
    Q_PROPERTY(bool busy READ isBusy NOTIFY busyChanged)
    Q_PROPERTY(QString output READ output NOTIFY outputChanged)
    Q_PROPERTY(QString lastError READ lastError NOTIFY lastErrorChanged)
    Q_PROPERTY(bool canCancelTestOperation READ canCancelTestOperation NOTIFY testCancellationChanged)
    Q_PROPERTY(bool testCancellationPending READ testCancellationPending NOTIFY testCancellationChanged)

public:

    enum class OperationState
    {
        Idle,
        Validating,
        AwaitingAuthorization,
        Running,
        Completed,
        Failed,
        Cancelled
    };

    Q_ENUM(OperationState)

    enum class TestMode
    {
        Success,
        Failure,
        Slow
    };

    Q_ENUM(TestMode)

    explicit OperationExecutor(QObject *parent = nullptr, bool enableRealOperations = false);

    OperationState state() const;
    bool isBusy() const;
    QString output() const;
    QString lastError() const;
    bool canCancelTestOperation() const;
    bool testCancellationPending() const;
    QString realOperationBlockReason() const;

    bool startOperation(const InstallationPlan &plan);
    bool startTestOperation(TestMode mode);
    Q_INVOKABLE bool runTestOperation();
    Q_INVOKABLE bool cancelTestOperation();

    bool cancelOperation();
    bool reset();

signals:

    void stateChanged();
    void busyChanged();
    void outputChanged();
    void lastErrorChanged();
    void testCancellationChanged();

    void operationStarted();
    void operationFinished(bool success);
    void operationCancelled();

    void outputReceived(const QString &text);

private:

    QProcess m_process;

    OperationState m_state = OperationState::Idle;

    QString m_output;
    QString m_lastError;

    bool m_testOperation = false;
    bool m_cancelRequested = false;
    bool m_realOperationsEnabled = false;
    bool m_realOperation = false;
    bool m_authorized = false;
    QByteArray m_authorizationBuffer;

    // Lifecycle protection
    bool m_finalizing = false;
    bool m_completionReported = false;
    bool m_transitioning = false;

    void setState(OperationState state);
    void setError(const QString &error);
    void appendOutput(const QString &text);

    void clearOperationData();

    // Centralized completion handler
    void finalizeOperation(
        OperationState finalState,
        const QString &errorMessage = QString()
    );

    QString testWorkerPath() const;
    QString testModeArgument(TestMode mode) const;

    void handleProcessStarted();
    void handleStandardOutput();
    void handleStandardError();

    void handleProcessFinished(
        int exitCode,
        QProcess::ExitStatus exitStatus
    );

    void handleProcessError(
        QProcess::ProcessError error
    );
};
