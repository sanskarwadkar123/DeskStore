
import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import "../components"

Item {
    id: sessionsPage

    property var sessions: []
    property string currentDesktop: "Unknown"
    property string currentSessionType: "Unknown"
    property bool linuxSupported: environmentManager.isLinux()

    SessionApplyDialog { id: applyDialog }

    Connections {
        target: operationExecutor
        function onBusyChanged() {
            if (!operationExecutor.busy) Qt.callLater(sessionsPage.refreshSessions)
        }
    }

    // Retrieve session information from C++
    function refreshSessions() {
        currentDesktop = environmentManager.currentDesktop()

        currentSessionType =
            environmentManager.currentSessionType()

        sessions = environmentManager.availableSessions()
    }

    // Load session information when page opens
    Component.onCompleted: refreshSessions()

    ScrollView {
        anchors.fill: parent
        clip: true
        contentWidth: availableWidth

        ColumnLayout {
            width: Math.max(0, sessionsPage.width - 20)
            spacing: 20

            // Page heading
            RowLayout {
                Layout.fillWidth: true

                Label {
                    Layout.fillWidth: true

                    text: "Desktop Sessions"

                    color: "white"
                    font.pixelSize: 26
                    font.bold: true
                }

                Button {
                    text: "Refresh"

                    onClicked: sessionsPage.refreshSessions()
                }
            }

            // Current session card
            Rectangle {
                Layout.fillWidth: true
                Layout.preferredHeight:
                    currentSessionLayout.implicitHeight + 40

                radius: 16
                color: "#1B1F2C"
                border.color: "#292E3D"

                ColumnLayout {
                    id: currentSessionLayout

                    anchors.fill: parent
                    anchors.margins: 20

                    spacing: 15

                    Label {
                        text: "Current Session"

                        color: "white"
                        font.pixelSize: 22
                        font.bold: true
                    }

                    Rectangle {
                        Layout.fillWidth: true
                        Layout.preferredHeight: 1

                        color: "#292E3D"
                    }

                    Label {
                        text: "Desktop Environment"

                        color: "#9299AC"
                        font.pixelSize: 14
                    }

                    Label {
                        Layout.fillWidth: true

                        text: sessionsPage.currentDesktop

                        color: "white"
                        font.pixelSize: 20
                        font.bold: true
                        wrapMode: Text.WordWrap
                    }

                    Label {
                        text: "Session Type"

                        color: "#9299AC"
                        font.pixelSize: 14
                    }

                    Label {
                        text: sessionsPage.currentSessionType

                        color: sessionsPage.currentSessionType
                               === "Wayland"
                               ? "#22C55E"
                               : "#60A5FA"

                        font.pixelSize: 18
                        font.bold: true
                    }
                }
            }

            // Windows development mode warning
            Rectangle {
                visible: !sessionsPage.linuxSupported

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

                    text: "Development mode — desktop session "
                          + "detection is only supported on Linux."

                    color: "#F59E0B"
                    font.pixelSize: 14
                    wrapMode: Text.WordWrap
                }
            }

            // Available sessions heading
            Label {
                text: "Available Sessions"

                color: "white"
                font.pixelSize: 22
                font.bold: true
            }

            // Session count
            Label {
                text: sessionsPage.sessions.length
                      + " desktop sessions detected"

                color: "#9299AC"
                font.pixelSize: 15
            }

            // Empty state
            Rectangle {
                visible: sessionsPage.sessions.length === 0

                Layout.fillWidth: true
                Layout.preferredHeight: 220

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

                        text: sessionsPage.linuxSupported
                              ? "No sessions detected"
                              : "Session detection unavailable"

                        color: "white"
                        font.pixelSize: 22
                        font.bold: true

                        horizontalAlignment: Text.AlignHCenter
                        wrapMode: Text.WordWrap
                    }

                    Label {
                        Layout.fillWidth: true

                        text: sessionsPage.linuxSupported
                              ? "No supported desktop session entries "
                                + "were found."
                              : "Run DeskStore on Linux to view "
                                + "available Wayland and X11 sessions."

                        color: "#9299AC"
                        font.pixelSize: 14

                        horizontalAlignment: Text.AlignHCenter
                        wrapMode: Text.WordWrap
                    }

                    Button {
                        Layout.alignment: Qt.AlignHCenter

                        text: "Refresh"

                        onClicked: sessionsPage.refreshSessions()
                    }

                    Item {
                        Layout.fillHeight: true
                    }
                }
            }

            // Available session cards
            Repeater {
                model: sessionsPage.sessions

                delegate: Rectangle {
                    id: sessionCard

                    required property var modelData

                    Layout.fillWidth: true
                    Layout.preferredHeight:
                        sessionContent.implicitHeight + 40

                    radius: 16
                    color: "#1B1F2C"
                    border.color: "#292E3D"

                    ColumnLayout {
                        id: sessionContent

                        anchors.fill: parent
                        anchors.margins: 20

                        spacing: 12

                        // Session name
                        Label {
                            Layout.fillWidth: true

                            text: sessionCard.modelData.name

                            color: "white"
                            font.pixelSize: 24
                            font.bold: true
                            wrapMode: Text.WordWrap
                        }

                        // Wayland or X11
                        Label {
                            text: sessionCard.modelData.type

                            color: sessionCard.modelData.type
                                   === "Wayland"
                                   ? "#22C55E"
                                   : "#60A5FA"

                            font.pixelSize: 14
                            font.bold: true
                        }

                        // Session description
                        Label {
                            Layout.fillWidth: true

                            visible: text.length > 0

                            text: sessionCard.modelData.description
                                  || ""

                            color: "#9299AC"
                            font.pixelSize: 14
                            wrapMode: Text.WordWrap
                        }

                        Rectangle {
                            Layout.fillWidth: true
                            Layout.preferredHeight: 1

                            color: "#292E3D"
                        }

                        // Session executable
                        Label {
                            text: "Executable"

                            color: "white"
                            font.pixelSize: 15
                            font.bold: true
                        }

                        Label {
                            Layout.fillWidth: true

                            text: sessionCard.modelData.executable

                            color: "#9299AC"
                            font.pixelSize: 13
                            wrapMode: Text.WrapAnywhere
                        }

                        // Desktop entry path
                        Label {
                            text: "Session File"

                            color: "white"
                            font.pixelSize: 15
                            font.bold: true
                        }

                        Label {
                            Layout.fillWidth: true

                            text: sessionCard.modelData.filePath

                            color: "#9299AC"
                            font.pixelSize: 13
                            wrapMode: Text.WrapAnywhere
                        }
                        Button {
                            text: "Apply"
                            enabled: sessionsPage.linuxSupported && !operationExecutor.busy
                            onClicked: applyDialog.openForSessions([sessionCard.modelData])
                        }
                    }
                }
            }

            // Session switching information
            Label {
                Layout.fillWidth: true

                visible: sessionsPage.linuxSupported

                text: "To switch desktop environments, save your "
                      + "work, log out and select an available "
                      + "session from your login screen, if supported "
                      + "by your display manager."

                color: "#9299AC"
                font.pixelSize: 13
                wrapMode: Text.WordWrap
            }
        }
    }
}
