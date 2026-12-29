#include <QtTest>
#include <QSignalSpy>
#include "../src/services/OperationExecutor.h"

class OperationCancellationTests : public QObject
{
    Q_OBJECT

    using State = OperationExecutor::OperationState;
    using Mode = OperationExecutor::TestMode;

private slots:
    void idleAndQmlApi()
    {
        OperationExecutor executor;
        QCOMPARE(executor.state(), State::Idle);
        QVERIFY(!executor.canCancelTestOperation());
        QVERIFY(!executor.testCancellationPending());

        bool accepted = true;
        QVERIFY(QMetaObject::invokeMethod(&executor, "cancelTestOperation",
                                          Q_RETURN_ARG(bool, accepted)));
        QVERIFY(!accepted);

        // Only the fixed worker entry points are exposed to QML.
        const auto *meta = executor.metaObject();
        QVERIFY(meta->indexOfMethod("runTestOperation()") >= 0);
        QVERIFY(meta->indexOfMethod("cancelOperation()") < 0);
        QVERIFY(meta->indexOfMethod("startOperation(InstallationPlan)") < 0);
        QVERIFY(meta->indexOfMethod("startTestOperation(TestMode)") < 0);
    }

    void cancelAndRestart()
    {
        OperationExecutor executor;
        QSignalSpy finished(&executor, &OperationExecutor::operationFinished);
        QSignalSpy cancelled(&executor, &OperationExecutor::operationCancelled);
        bool validated = false;
        bool validationBlocked = false;
        bool eligibleNotified = false;
        bool pendingNotified = false;
        QObject::connect(&executor, &OperationExecutor::stateChanged, [&] {
            if (executor.state() == State::Validating) {
                validated = true;
                validationBlocked = !executor.canCancelTestOperation()
                    && !executor.cancelTestOperation();
            }
        });
        QObject::connect(&executor, &OperationExecutor::testCancellationChanged, [&] {
            eligibleNotified |= executor.canCancelTestOperation();
            pendingNotified |= executor.testCancellationPending()
                && !executor.canCancelTestOperation();
        });

        QVERIFY(executor.runTestOperation());
        QVERIFY(validated && validationBlocked);
        QTRY_VERIFY_WITH_TIMEOUT(executor.canCancelTestOperation(), 5000);
        QCOMPARE(executor.state(), State::Running);
        QVERIFY(eligibleNotified);
        QTRY_VERIFY_WITH_TIMEOUT(executor.output().contains("Progress: 20%"), 6000);
        const QString outputBeforeCancel = executor.output();
        QVERIFY(!executor.runTestOperation());

        bool accepted = false;
        QVERIFY(QMetaObject::invokeMethod(&executor, "cancelTestOperation",
                                          Q_RETURN_ARG(bool, accepted)));
        QVERIFY(accepted);
        QVERIFY(pendingNotified);
        QVERIFY(!executor.canCancelTestOperation());
        QVERIFY(!executor.cancelTestOperation());
        QTRY_VERIFY_WITH_TIMEOUT(!executor.isBusy(), 5000);
        QCOMPARE(executor.state(), State::Cancelled);
        QVERIFY(!executor.testCancellationPending());
        QVERIFY(executor.output().startsWith(outputBeforeCancel));
        QVERIFY(executor.output().contains("Operation cancelled by user."));
        QVERIFY(executor.lastError().isEmpty());
        QCOMPARE(cancelled.count(), 1);
        QCOMPARE(finished.count(), 1);
        QVERIFY(!finished.at(0).at(0).toBool());
        QVERIFY(!executor.cancelTestOperation());

        QVERIFY(executor.startTestOperation(Mode::Success));
        QVERIFY(!executor.output().contains("Operation cancelled by user."));
        QTRY_VERIFY_WITH_TIMEOUT(!executor.isBusy(), 10000);
        QCOMPARE(executor.state(), State::Completed);
        QVERIFY(!executor.canCancelTestOperation());
        QVERIFY(!executor.cancelTestOperation());
        QCOMPARE(finished.count(), 2);
        QCOMPARE(cancelled.count(), 1);
    }

    void restartAfterCompletionAndFailure()
    {
        OperationExecutor executor;
        QVERIFY(executor.startTestOperation(Mode::Success));
        QTRY_VERIFY_WITH_TIMEOUT(!executor.isBusy(), 10000);
        QCOMPARE(executor.state(), State::Completed);
        QVERIFY(!executor.canCancelTestOperation());
        QVERIFY(!executor.cancelTestOperation());

        QVERIFY(executor.startTestOperation(Mode::Failure));
        QTRY_VERIFY_WITH_TIMEOUT(!executor.isBusy(), 10000);
        QCOMPARE(executor.state(), State::Failed);
        QVERIFY(!executor.lastError().isEmpty());
        QVERIFY(!executor.canCancelTestOperation());
        QVERIFY(!executor.testCancellationPending());
        QVERIFY(!executor.cancelTestOperation());

        QVERIFY(executor.runTestOperation());
        QVERIFY(executor.lastError().isEmpty());
        QTRY_VERIFY_WITH_TIMEOUT(executor.canCancelTestOperation(), 5000);
        QVERIFY(executor.cancelTestOperation());
        QTRY_VERIFY_WITH_TIMEOUT(!executor.isBusy(), 5000);
        QCOMPARE(executor.state(), State::Cancelled);
    }

    void packageOperationsRemainBlocked()
    {
        OperationExecutor executor;
        InstallationPlan plan;
        plan.valid = true;
        plan.environmentId = "test";
        plan.environmentName = "Test Environment";
        plan.packageManager = "APT";
        plan.packages = {"placeholder"};
        plan.command.program = "not-an-executable";
        plan.command.arguments = {"placeholder"};
        QSignalSpy started(&executor, &OperationExecutor::operationStarted);
        bool validationBlocked = false;
        QObject::connect(&executor, &OperationExecutor::stateChanged, [&] {
            if (executor.state() == State::Validating)
                validationBlocked = !executor.canCancelTestOperation()
                    && !executor.cancelTestOperation();
        });
        QVERIFY(!executor.startOperation(plan));
        QVERIFY(validationBlocked);
        QCOMPARE(executor.state(), State::Failed);
        QVERIFY(executor.lastError().contains("Package execution is disabled"));
        QVERIFY(!executor.canCancelTestOperation());
        QVERIFY(!executor.cancelTestOperation());
        QCOMPARE(started.count(), 0);
    }
};

QTEST_GUILESS_MAIN(OperationCancellationTests)
#include "OperationCancellationTests.moc"
