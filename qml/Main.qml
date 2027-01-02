
import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import "components"

ApplicationWindow {
    id: root

    visible: true
    width: 1200
    height: 750
    minimumWidth: 900
    minimumHeight: 600

    title: "DeskStore"
    color: "#11131B"

    onClosing: function(close) {
        if (operationExecutor.busy)
            close.accepted = false
    }

    onActiveChanged: {
        if (active && !operationExecutor.busy)
            environmentManager.refreshInstallationState()
    }

    property string currentPage: "Explore"

    // =====================================
    // LIVE TERMINAL TEST DIALOG
    // =====================================

    TerminalTestDialog {
        id: terminalTestDialog
    }

    // Development testing shortcut
    Shortcut {
        sequence: "Ctrl+Shift+T"

        onActivated: terminalTestDialog.open()
    }

    // =====================================
    // MAIN APPLICATION INTERFACE
    // =====================================

    RowLayout {
        anchors.fill: parent
        spacing: 0

        // Sidebar
        Rectangle {
            Layout.preferredWidth: 230
            Layout.fillHeight: true

            color: "#191C27"

            ColumnLayout {
                anchors.fill: parent
                anchors.margins: 20
                spacing: 20

                Label {
                    text: "\u25C8 DeskStore"
                    color: "white"
                    font.pixelSize: 25
                    font.bold: true
                }

                Label {
                    text: "LINUX DESKTOP MANAGER"
                    color: "#777F95"
                    font.pixelSize: 10
                }

                Repeater {
                    model: [
                        "Explore",
                        "Installed",
                        "Sessions",
                        "Settings"
                    ]

                    delegate: Button {
                        id: navigationButton

                        required property string modelData

                        Layout.fillWidth: true
                        Layout.preferredHeight: 42

                        text: modelData

                        onClicked: {
                            root.currentPage = modelData
                        }

                        background: Rectangle {
                            radius: 8

                            color: root.currentPage
                                   === navigationButton.modelData
                                   ? "#30384D"
                                   : navigationButton.hovered
                                     ? "#252A38"
                                     : "#191C27"
                        }

                        contentItem: Text {
                            text: navigationButton.text

                            color: root.currentPage
                                   === navigationButton.modelData
                                   ? "#FFFFFF"
                                   : "#9299AC"

                            font.pixelSize: 14

                            horizontalAlignment: Text.AlignHCenter
                            verticalAlignment: Text.AlignVCenter
                        }
                    }
                }

                Item {
                    Layout.fillHeight: true
                }

                Label {
                    text: "\u25C8 DeskStore v1.0"
                    color: "#777F95"
                }
            }
        }

        // Main content area
        Rectangle {
            Layout.fillWidth: true
            Layout.fillHeight: true

            color: "#11131B"

            ColumnLayout {
                anchors.fill: parent
                anchors.margins: 35
                spacing: 20

                // Page heading
                Label {
                    text: root.currentPage
                    color: "white"
                    font.pixelSize: 32
                    font.bold: true
                }

                // Dynamic page description
                Label {
                    Layout.fillWidth: true
                    wrapMode: Text.WordWrap

                    text: {
                        switch (root.currentPage) {
                        case "Explore":
                            return "Discover your next Linux desktop experience."

                        case "Installed":
                            return "Manage your installed desktop environments."

                        case "Sessions":
                            return "View and manage available desktop sessions."

                        case "Settings":
                            return "View system information and preferences."

                        default:
                            return ""
                        }
                    }

                    color: "#9299AC"
                    font.pixelSize: 15
                }

                // Dynamic page loader
                Loader {
                    id: pageLoader

                    Layout.fillWidth: true
                    Layout.fillHeight: true

                    source: {
                        switch (root.currentPage) {
                        case "Explore":
                            return "pages/Explore.qml"

                        case "Installed":
                            return "pages/Installed.qml"

                        case "Sessions":
                            return "pages/Sessions.qml"

                        case "Settings":
                            return "pages/Settings.qml"

                        default:
                            return "pages/Explore.qml"
                        }
                    }
                }
            }
        }
    }
}
