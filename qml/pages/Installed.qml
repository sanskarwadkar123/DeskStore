
import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import "../components"

Item {
    id: installedPage

    SessionApplyDialog { id: applyDialog }

    property var installedEnvironments: []
    property int unknownCount: 0
    property bool linuxSupported: environmentManager.isLinux()

    // Reusable operation preview dialog
    OperationDialog {
        id: operationDialog
    }

    // Retrieve installed environments from C++
    function refreshInstalled() {
        environmentManager.refreshInstallationState()
        var environments = environmentManager.allEnvironments()
        var detected = []
        var unknown = 0

        if (linuxSupported) {
            for (var i = 0; i < environments.length; i++) {

                var environment = environments[i]

                var status = environmentManager.installationStatus(
                    environment.id
                )

                if (status === "Installed" ||
                    status === "Partially Installed") {

                    detected.push({
                        id: environment.id,
                        name: environment.name,
                        description: environment.description,
                        sessionTypes: environment.sessionTypes,
                        status: status
                    })
                }

                if (status === "Unknown") {
                    unknown++
                }
            }
        }

        installedEnvironments = detected
        unknownCount = unknown
    }

    // Load installed environments when page opens
    Component.onCompleted: refreshInstalled()

    Connections {
        target: operationExecutor
        function onOperationFinished(success) {
            Qt.callLater(installedPage.refreshInstalled)
        }
    }

    ScrollView {
        anchors.fill: parent
        clip: true
        contentWidth: availableWidth

        ColumnLayout {
            width: Math.max(0, installedPage.width - 20)
            spacing: 20

            // Page heading
            RowLayout {
                Layout.fillWidth: true

                Label {
                    Layout.fillWidth: true

                    text: "Installed Environments"

                    color: "white"
                    font.pixelSize: 26
                    font.bold: true
                    wrapMode: Text.WordWrap
                }

                Button {
                    text: "Refresh"

                    onClicked: installedPage.refreshInstalled()
                }
            }

            // Installed count
            Label {
                text: installedPage.installedEnvironments.length
                      + " environments detected"

                color: "#9299AC"
                font.pixelSize: 15
            }

            // Windows development mode information
            Rectangle {
                visible: !installedPage.linuxSupported

                Layout.fillWidth: true
                Layout.preferredHeight:
                    platformMessage.implicitHeight + 40

                radius: 12
                color: "#1B1F2C"
                border.color: "#292E3D"

                Label {
                    id: platformMessage

                    anchors.fill: parent
                    anchors.margins: 20

                    text: "Development mode — installed desktop "
                          + "environment detection is only supported "
                          + "on Linux."

                    color: "#F59E0B"
                    font.pixelSize: 14
                    wrapMode: Text.WordWrap
                }
            }

            // Unknown status warning
            Label {
                Layout.fillWidth: true

                visible: installedPage.unknownCount > 0

                text: "Installation status could not be determined for "
                      + installedPage.unknownCount
                      + " environment(s)."

                color: "#F59E0B"
                font.pixelSize: 14
                wrapMode: Text.WordWrap
            }

            // Empty state
            Rectangle {
                visible:
                    installedPage.installedEnvironments.length === 0

                Layout.fillWidth: true
                Layout.preferredHeight: 240

                radius: 16
                color: "#1B1F2C"
                border.color: "#292E3D"

                ColumnLayout {
                    anchors.fill: parent
                    anchors.margins: 25

                    spacing: 15

                    Item {
                        Layout.fillHeight: true
                    }

                    Label {
                        Layout.fillWidth: true

                        text: installedPage.linuxSupported
                              ? "No installed environments detected"
                              : "Detection unavailable"

                        color: "white"
                        font.pixelSize: 22
                        font.bold: true

                        horizontalAlignment: Text.AlignHCenter
                        wrapMode: Text.WordWrap
                    }

                    Label {
                        Layout.fillWidth: true

                        text: installedPage.linuxSupported
                              ? "No installed environments from the "
                                + "supported catalog were detected."
                              : "Run DeskStore on a supported Linux "
                                + "distribution to detect installed "
                                + "desktop environments."

                        color: "#9299AC"
                        font.pixelSize: 14

                        horizontalAlignment: Text.AlignHCenter
                        wrapMode: Text.WordWrap
                    }

                    Button {
                        Layout.alignment: Qt.AlignHCenter

                        text: "Refresh"

                        onClicked: installedPage.refreshInstalled()
                    }

                    Item {
                        Layout.fillHeight: true
                    }
                }
            }

            // Installed environment cards
            Repeater {
                model: installedPage.installedEnvironments

                delegate: Rectangle {
                    id: installedCard

                    required property var modelData

                    Layout.fillWidth: true
                    Layout.preferredHeight: Math.max(
                        220, installedContent.implicitHeight + 40
                    )

                    radius: 16
                    color: "#1B1F2C"
                    border.color: "#292E3D"

                    ColumnLayout {
                        id: installedContent

                        anchors.fill: parent
                        anchors.margins: 20

                        spacing: 12

                        // Environment name
                        Label {
                            text: installedCard.modelData.name

                            color: "white"
                            font.pixelSize: 24
                            font.bold: true
                        }

                        // Installation status
                        Label {
                            text: installedCard.modelData.status

                            color: installedCard.modelData.status
                                   === "Installed"
                                   ? "#22C55E"
                                   : "#F59E0B"

                            font.pixelSize: 14
                            font.bold: true
                        }

                        // Description
                        Label {
                            Layout.fillWidth: true

                            text: installedCard.modelData.description

                            color: "#9299AC"
                            font.pixelSize: 14
                            wrapMode: Text.WordWrap
                        }

                        // Session types
                        Label {
                            text: "Supported sessions: "
                                  + installedCard.modelData
                                    .sessionTypes.join(", ")

                            color: "#D1D5DB"
                            font.pixelSize: 13
                        }

                        Item {
                            Layout.fillHeight: true
                        }

                        // Removal preview button
                        Button {
                            text: "Apply"
                            visible: installedCard.modelData.status === "Installed"
                                     && environmentManager.applicableEnvironmentIds.indexOf(installedCard.modelData.id) >= 0
                            enabled: visible && !operationExecutor.busy
                            onClicked: applyDialog.openForEnvironment(installedCard.modelData.id)
                        }

                        Button {
                            text: "Remove"

                            enabled: installedPage.linuxSupported && !operationExecutor.busy

                            onClicked: {
                                operationDialog.showRemove(
                                    installedCard.modelData.id,
                                    installedCard.modelData.name
                                )
                            }
                        }
                    }
                }
            }

            // Temporary Windows development testing
            Rectangle {
                visible: !installedPage.linuxSupported

                Layout.fillWidth: true
                Layout.preferredHeight:
                    testingLayout.implicitHeight + 40

                radius: 16
                color: "#1B1F2C"
                border.color: "#292E3D"

                ColumnLayout {
                    id: testingLayout

                    anchors.fill: parent
                    anchors.margins: 20

                    spacing: 12

                    Label {
                        text: "Development Testing"

                        color: "white"
                        font.pixelSize: 20
                        font.bold: true
                    }

                    Label {
                        Layout.fillWidth: true

                        text: "Test the removal preview dialog without "
                              + "requiring an installed Linux desktop "
                              + "environment. No system changes "
                              + "will be made."

                        color: "#9299AC"
                        font.pixelSize: 14
                        wrapMode: Text.WordWrap
                    }

                    Button {
                        text: "Test Removal Preview"

                        onClicked: {
                            operationDialog.showRemove(
                                "kde-plasma",
                                "KDE Plasma"
                            )
                        }
                    }
                }
            }
        }
    }
}
