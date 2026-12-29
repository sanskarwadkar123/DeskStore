
import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import DeskStore

Dialog {
    id: root

    parent: Overlay.overlay

    anchors.centerIn: parent

    width: Math.min(750, parent.width - 40)
    height: Math.min(650, parent.height - 40)

    title: "Live Terminal Test"

    modal: true

    closePolicy: operationExecutor.busy
                 ? Popup.NoAutoClose
                 : Popup.CloseOnEscape

    // =====================================
    // TEST PROGRESS
    // =====================================

    property int currentProgress: {
        const matches = operationExecutor.output.match(
            /^Progress: (100|[0-9]{1,2})%\r?$/gm
        )

        if (!matches || matches.length === 0)
            return 0

        const latest = matches[matches.length - 1]

        const percentage = latest.match(/[0-9]+/)

        return percentage
               ? Number(percentage[0])
               : 0
    }

    property string operationStatus: {
        switch (operationExecutor.state) {
        case OperationExecutor.Idle:
            return "Ready to start"
        case OperationExecutor.Validating:
            return "Validating operation..."
        case OperationExecutor.AwaitingAuthorization:
            return "Awaiting authorization..."
        case OperationExecutor.Running:
            return operationExecutor.testCancellationPending
                    ? "Cancelling test process..."
                    : "Running test process..."
        case OperationExecutor.Completed:
            return "Operation completed successfully"
        case OperationExecutor.Failed:
            return "Operation failed"
        case OperationExecutor.Cancelled:
            return "Operation cancelled"
        default:
            return "Unknown operation state"
        }
    }

    // =====================================
    // DIALOG INTERFACE
    // =====================================

    ColumnLayout {
        anchors.fill: parent

        spacing: 14

        Label {
            text: "Development Testing"

            font.pixelSize: 20
            font.bold: true

            color: "#E6EDF3"
        }

        Label {
            Layout.fillWidth: true

            text: "Run a simulated operation to test live process output. No packages will be installed or removed."

            wrapMode: Text.WordWrap

            color: "#8B949E"
        }

        // Operation progress component
        OperationProgress {
            Layout.fillWidth: true
            Layout.preferredHeight: 110

            progress: root.currentProgress

            running: operationExecutor.busy

            indeterminate: operationExecutor.busy
                           && root.currentProgress === 0

            statusText: root.operationStatus
        }

        // Live terminal component
        TerminalOutput {
            id: terminal

            Layout.fillWidth: true
            Layout.fillHeight: true

            title: "Operation Output"

            output: operationExecutor.output
        }

        // Error message
        Label {
            Layout.fillWidth: true

            visible: operationExecutor.lastError.length > 0

            text: operationExecutor.lastError

            color: "#F85149"

            wrapMode: Text.WordWrap
        }

        // Operation controls
        RowLayout {
            Layout.fillWidth: true

            Item {
                Layout.fillWidth: true
            }

            Button {
                text: "Run Test"

                enabled: !operationExecutor.busy

                onClicked: {
                    operationExecutor.runTestOperation()
                }
            }

            Button {
                text: "Cancel Operation"

                enabled: operationExecutor.canCancelTestOperation

                onClicked: operationExecutor.cancelTestOperation()
            }

            Button {
                text: "Close"

                enabled: !operationExecutor.busy

                onClicked: root.close()
            }
        }
    }
}
