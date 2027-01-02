
import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import DeskStore

Dialog {
    id: operationDialog

    property var plan: ({})
    property string operationType: "Install"
    property string environmentName: ""
    property string environmentId: ""
    property string blockedReason: ""
    property bool operationRequested: false
    property string requestError: ""

    function statusText() {
        switch (operationExecutor.state) {
        case OperationExecutor.Validating: return "Validating operation..."
        case OperationExecutor.AwaitingAuthorization: return "Awaiting authorization..."
        case OperationExecutor.Running: return "Package operation running..."
        case OperationExecutor.Completed: return "Operation completed successfully"
        case OperationExecutor.Failed: return "Operation failed"
        case OperationExecutor.Cancelled: return "Authorization cancelled"
        default: return "Ready"
        }
    }

    // Prepare installation preview
    function showInstall(environmentId, name) {
        if (operationExecutor.busy) return
        operationDialog.environmentId = environmentId
        operationRequested = false
        requestError = ""
        blockedReason = environmentManager.executionBlockReason(environmentId)
        operationType = "Install"
        environmentName = name

        plan = environmentManager.prepareInstall(
            environmentId
        )

        open()
    }

    // Prepare removal preview
    function showRemove(environmentId, name) {
        if (operationExecutor.busy) return
        operationDialog.environmentId = environmentId
        operationRequested = false
        requestError = ""
        blockedReason = environmentManager.executionBlockReason(environmentId)
        operationType = "Remove"
        environmentName = name

        plan = environmentManager.prepareRemove(
            environmentId
        )

        open()
    }

    parent: Overlay.overlay

    anchors.centerIn: parent

    width: Math.min(620, parent.width - 40)
    height: Math.min(650, parent.height - 40)

    modal: true
    padding: 20

    closePolicy: operationExecutor.busy ? Popup.NoAutoClose : Popup.CloseOnEscape

    title: operationType + " " + environmentName

    background: Rectangle {
        radius: 16
        color: "#1B1F2C"

        border.width: 1
        border.color: "#363C4D"
    }

    // Dialog header
    header: Rectangle {
        implicitHeight: 65

        color: "transparent"

        Label {
            anchors.fill: parent
            anchors.margins: 20

            text: operationDialog.title

            color: "white"
            font.pixelSize: 24
            font.bold: true

            verticalAlignment: Text.AlignVCenter
            elide: Text.ElideRight
        }
    }

    // Dialog content
    contentItem: ScrollView {
        id: dialogScroll

        clip: true
        contentWidth: availableWidth

        ColumnLayout {
            width: dialogScroll.availableWidth

            spacing: 16

            // Invalid operation message
            Rectangle {
                visible: !operationDialog.plan.valid

                Layout.fillWidth: true
                Layout.preferredHeight:
                    errorLabel.implicitHeight + 40

                radius: 10
                color: "#3B2028"
                border.color: "#EF4444"

                Label {
                    id: errorLabel

                    anchors.fill: parent
                    anchors.margins: 20

                    text: operationDialog.plan.errorMessage
                          || "Unable to prepare operation."

                    color: "#FCA5A5"
                    font.pixelSize: 14

                    wrapMode: Text.WordWrap
                }
            }

            // Operation preview
            ColumnLayout {
                visible: !!operationDialog.plan.valid

                Layout.fillWidth: true

                spacing: 15

                Label {
                    text: "Operation Preview"

                    color: "white"
                    font.pixelSize: 20
                    font.bold: true
                }

                Label {
                    text: "Environment"

                    color: "#9299AC"
                    font.pixelSize: 13
                }

                Label {
                    Layout.fillWidth: true

                    text: operationDialog.plan.environmentName
                          || operationDialog.environmentName

                    color: "white"
                    font.pixelSize: 18
                    font.bold: true

                    wrapMode: Text.WordWrap
                }

                Label {
                    text: "Operation"

                    color: "#9299AC"
                    font.pixelSize: 13
                }

                Label {
                    text: operationDialog.operationType

                    color: operationDialog.operationType
                           === "Remove"
                           ? "#EF4444"
                           : "#22C55E"

                    font.pixelSize: 16
                    font.bold: true
                }

                Label {
                    text: "Distribution"

                    color: "#9299AC"
                    font.pixelSize: 13
                }

                Label {
                    text: operationDialog.plan.distribution
                          ? operationDialog.plan.distribution + " (" + operationDialog.plan.packageProfile + " profile)"
                          : "Unknown"

                    color: "white"
                    font.pixelSize: 15
                }

                Label {
                    text: "Package Manager"

                    color: "#9299AC"
                    font.pixelSize: 13
                }

                Label {
                    text: operationDialog.plan.packageManager
                          || "Unknown"

                    color: "white"
                    font.pixelSize: 15
                }

                Rectangle {
                    Layout.fillWidth: true
                    Layout.preferredHeight: 1

                    color: "#363C4D"
                }

                // Requested packages
                Label {
                    text: "Requested Packages"

                    color: "white"
                    font.pixelSize: 18
                    font.bold: true
                }

                Repeater {
                    model: operationDialog.plan.packages || []

                    delegate: Rectangle {
                        id: packageCard

                        required property var modelData

                        Layout.fillWidth: true
                        Layout.preferredHeight: 42

                        radius: 8
                        color: "#252A38"

                        Label {
                            anchors.fill: parent
                            anchors.margins: 12

                            text: packageCard.modelData

                            color: "#D1D5DB"
                            font.pixelSize: 14
                            font.family: "monospace"

                            verticalAlignment: Text.AlignVCenter
                            elide: Text.ElideRight
                        }
                    }
                }

                // Command preview
                Label {
                text: "Initial Package Request"

                    color: "white"
                    font.pixelSize: 18
                    font.bold: true
                }

                Rectangle {
                    Layout.fillWidth: true
                    Layout.preferredHeight:
                        commandLabel.implicitHeight + 30

                    radius: 8
                    color: "#10131C"
                    border.color: "#363C4D"

                    Label {
                        id: commandLabel

                        anchors.fill: parent
                        anchors.margins: 15

                        text: {
                            var program =
                                operationDialog.plan.program || ""

                            var argumentsList =
                                operationDialog.plan.arguments || []

                            return program + " "
                                   + argumentsList.join(" ")
                        }

                        color: "#86EFAC"
                        font.pixelSize: 13
                        font.family: "monospace"

                        wrapMode: Text.WrapAnywhere
                    }
                }

                // Privilege information
                Label {
                    Layout.fillWidth: true

                    visible:
                        !!operationDialog.plan.requiresPrivileges

                    text: "Administrative authorization is required."

                    color: "#F59E0B"
                    font.pixelSize: 14

                    wrapMode: Text.WordWrap
                }

                // Removal warning
                Label {
                    Layout.fillWidth: true

                    visible:
                        operationDialog.operationType === "Remove"

                    text: "Only packages recorded as installed by DeskStore can be removed. "
                          + "Sign out of the target desktop first. Dependencies and pre-existing packages are retained."

                    color: "#FCA5A5"
                    font.pixelSize: 14

                    wrapMode: Text.WordWrap
                }

                // Preview limitations
                Label {
                    Layout.fillWidth: true

                    text: "The trusted helper resolves packages and uses the system package manager. "
                          + "Dependencies may also be installed. Do not turn off the system during a transaction."

                    color: "#F59E0B"
                    font.pixelSize: 13

                    wrapMode: Text.WordWrap
                }
            }

            Label {
                Layout.fillWidth: true
                visible: operationDialog.blockedReason.length > 0
                text: operationDialog.blockedReason
                color: "#9299AC"
                font.pixelSize: 13

                wrapMode: Text.WordWrap
            }

            Label {
                Layout.fillWidth: true
                visible: operationDialog.requestError.length > 0
                text: operationDialog.requestError
                color: "#F85149"
                wrapMode: Text.WordWrap
            }

            OperationProgress {
                visible: operationDialog.operationRequested
                Layout.fillWidth: true
                Layout.preferredHeight: 110
                progress: operationExecutor.state === OperationExecutor.Completed ? 100 : 0
                running: operationExecutor.busy
                indeterminate: operationExecutor.busy
                statusText: operationDialog.statusText()
            }

            TerminalOutput {
                visible: operationDialog.operationRequested
                Layout.fillWidth: true
                Layout.preferredHeight: 250
                title: "Package Operation Output"
                output: operationExecutor.output
            }

            Label {
                visible: operationDialog.operationRequested && operationExecutor.lastError.length > 0
                Layout.fillWidth: true
                text: operationExecutor.lastError
                color: "#F85149"
                wrapMode: Text.WordWrap
            }
        }
    }

    // Dialog action buttons
    footer: Rectangle {
        implicitHeight: 70

        color: "transparent"

        RowLayout {
            anchors.fill: parent
            anchors.margins: 15

            spacing: 12

            Item {
                Layout.fillWidth: true
            }

            Button {
                text: "Close"
                enabled: !operationExecutor.busy
                onClicked: operationDialog.close()
            }

            Button {
                text: operationDialog.operationType
                      === "Remove"
                      ? "Confirm Removal"
                      : "Confirm Installation"

                visible: !!operationDialog.plan.valid

                enabled: !operationExecutor.busy && !operationDialog.operationRequested
                         && operationDialog.blockedReason.length === 0
                onClicked: {
                    operationDialog.operationRequested = true
                    const accepted = operationDialog.operationType === "Remove"
                        ? environmentManager.executeRemove(operationDialog.environmentId)
                        : environmentManager.executeInstall(operationDialog.environmentId)
                    if (!accepted) {
                        operationDialog.operationRequested = false
                        operationDialog.blockedReason = environmentManager.executionBlockReason(operationDialog.environmentId)
                        operationDialog.requestError = "The operation could not start. "
                            + operationDialog.blockedReason
                    }
                    Qt.callLater(function() {
                        dialogScroll.contentItem.contentY = Math.max(0, dialogScroll.contentItem.contentHeight
                                                                     - dialogScroll.contentItem.height)
                    })
                }
            }
        }
    }
}
