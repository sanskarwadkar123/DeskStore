
import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

Item {
    id: settingsPage

    // System information
    property string operatingSystem: "Unknown"
    property string architecture: "Unknown"
    property string distribution: "Unknown"
    property string distributionProfile: "Unsupported"
    property string distributionVersion: "Unknown"
    property string desktopEnvironment: "Unknown"
    property string sessionType: "Unknown"

    // Package management information
    property string packageManager: "Unknown"
    property bool packageManagerAvailable: false
    property int totalEnvironments: 0
    property int compatibleEnvironments: 0

    // Security information
    property bool linuxSupported: false
    property string privilegeStatus: "Unknown"

    property string lastRefreshed: ""

    // Retrieve information from the C++ backend
    function refreshSystemInformation() {

        operatingSystem =
            systemDetector.operatingSystem()

        architecture =
            systemDetector.architecture()

        distribution =
            systemDetector.distribution()

        distributionProfile = systemDetector.distributionProfile() || "Unsupported"

        distributionVersion =
            systemDetector.distributionVersion()

        desktopEnvironment =
            systemDetector.desktopEnvironment()

        sessionType =
            systemDetector.sessionType()

        packageManager =
            environmentManager.packageManagerName()

        packageManagerAvailable =
            environmentManager.isPackageManagerAvailable()

        totalEnvironments =
            environmentManager.environmentCount()

        compatibleEnvironments =
            environmentManager.compatibleEnvironments().length

        linuxSupported =
            environmentManager.isLinux()

        privilegeStatus =
            environmentManager.privilegeStatus()

        lastRefreshed = Qt.formatDateTime(
            new Date(),
            "dd MMM yyyy, hh:mm:ss"
        )
    }

    Component.onCompleted: refreshSystemInformation()

    // Reusable information row
    component InformationRow: RowLayout {

        property string label: ""
        property string value: ""
        property color valueColor: "#D1D5DB"

        Layout.fillWidth: true

        spacing: 15

        Label {
            Layout.preferredWidth: 180

            text: parent.label

            color: "#9299AC"
            font.pixelSize: 14

            wrapMode: Text.WordWrap
        }

        Label {
            Layout.fillWidth: true

            text: parent.value

            color: parent.valueColor
            font.pixelSize: 14
            font.bold: true

            wrapMode: Text.WrapAnywhere
        }
    }

    ScrollView {
        id: settingsScroll

        anchors.fill: parent

        clip: true
        contentWidth: availableWidth

        ColumnLayout {
            width: Math.max(
                0, settingsScroll.availableWidth - 20
            )

            spacing: 20

            // Page heading
            RowLayout {
                Layout.fillWidth: true

                Label {
                    Layout.fillWidth: true

                    text: "Settings"

                    color: "white"
                    font.pixelSize: 26
                    font.bold: true
                }

                Button {
                    text: "Refresh"

                    onClicked:
                        settingsPage.refreshSystemInformation()
                }
            }

            Label {
                Layout.fillWidth: true

                text: "System information, package management "
                      + "and application diagnostics."

                color: "#9299AC"
                font.pixelSize: 14

                wrapMode: Text.WordWrap
            }

            // System information card
            Rectangle {
                Layout.fillWidth: true
                Layout.preferredHeight:
                    systemLayout.implicitHeight + 40

                radius: 16
                color: "#1B1F2C"
                border.color: "#292E3D"

                ColumnLayout {
                    id: systemLayout

                    anchors.fill: parent
                    anchors.margins: 20

                    spacing: 16

                    Label {
                        text: "System Information"

                        color: "white"
                        font.pixelSize: 22
                        font.bold: true
                    }

                    Rectangle {
                        Layout.fillWidth: true
                        Layout.preferredHeight: 1

                        color: "#292E3D"
                    }

                    InformationRow {
                        label: "Operating System"
                        value: settingsPage.operatingSystem
                    }

                    InformationRow {
                        label: "Architecture"
                        value: settingsPage.architecture
                    }

                    InformationRow {
                        label: "Distribution"
                        value: settingsPage.distribution
                    }

                    InformationRow {
                        label: "Package Profile"
                        value: settingsPage.distributionProfile
                    }

                    InformationRow {
                        label: "Distribution Version"
                        value: settingsPage.distributionVersion
                    }

                    InformationRow {
                        label: "Desktop Environment"
                        value: settingsPage.desktopEnvironment
                    }

                    InformationRow {
                        label: "Session Type"
                        value: settingsPage.sessionType
                    }

                    InformationRow {
                        label: "Linux Platform"

                        value: settingsPage.linuxSupported
                               ? "Yes"
                               : "No"

                        valueColor: settingsPage.linuxSupported
                                    ? "#22C55E"
                                    : "#F59E0B"
                    }
                }
            }

            // Package management card
            Rectangle {
                Layout.fillWidth: true
                Layout.preferredHeight:
                    packageLayout.implicitHeight + 40

                radius: 16
                color: "#1B1F2C"
                border.color: "#292E3D"

                ColumnLayout {
                    id: packageLayout

                    anchors.fill: parent
                    anchors.margins: 20

                    spacing: 16

                    Label {
                        text: "Package Management"

                        color: "white"
                        font.pixelSize: 22
                        font.bold: true
                    }

                    Rectangle {
                        Layout.fillWidth: true
                        Layout.preferredHeight: 1

                        color: "#292E3D"
                    }

                    InformationRow {
                        label: "Package Manager"
                        value: settingsPage.packageManager
                    }

                    InformationRow {
                        label: "Availability"

                        value: settingsPage.packageManagerAvailable
                               ? "Available"
                               : "Unavailable"

                        valueColor:
                            settingsPage.packageManagerAvailable
                            ? "#22C55E"
                            : "#EF4444"
                    }

                    InformationRow {
                        label: "Catalog Environments"

                        value: String(
                            settingsPage.totalEnvironments
                        )
                    }

                    InformationRow {
                        label: "Compatible Environments"

                        value: String(
                            settingsPage.compatibleEnvironments
                        )
                    }

                    InformationRow {
                        label: "Implemented Backends"
                        value: "APT, Pacman, DNF, Zypper"
                    }

                    Label {
                        Layout.fillWidth: true

                        text: "Package manager availability does "
                              + "not guarantee that every desktop "
                              + "environment is supported."

                        color: "#9299AC"
                        font.pixelSize: 13

                        wrapMode: Text.WordWrap
                    }
                }
            }

            // Security and privileges card
            Rectangle {
                Layout.fillWidth: true
                Layout.preferredHeight:
                    securityLayout.implicitHeight + 40

                radius: 16
                color: "#1B1F2C"
                border.color: "#292E3D"

                ColumnLayout {
                    id: securityLayout

                    anchors.fill: parent
                    anchors.margins: 20

                    spacing: 16

                    Label {
                        text: "Security and Privileges"

                        color: "white"
                        font.pixelSize: 22
                        font.bold: true
                    }

                    Rectangle {
                        Layout.fillWidth: true
                        Layout.preferredHeight: 1

                        color: "#292E3D"
                    }

                    InformationRow {
                        label: "Linux Operations"

                        value: settingsPage.linuxSupported
                               ? "Platform supported"
                               : "Unsupported platform"

                        valueColor: settingsPage.linuxSupported
                                    ? "#22C55E"
                                    : "#F59E0B"
                    }

                    InformationRow {
                        label: "Authorization System"
                        value: "Polkit (planned)"
                    }

                    InformationRow {
                        label: "Command Execution"
                        value: "Disabled"
                        valueColor: "#F59E0B"
                    }

                    Label {
                        text: "Privilege Status"

                        color: "white"
                        font.pixelSize: 16
                        font.bold: true
                    }

                    Rectangle {
                        Layout.fillWidth: true
                        Layout.preferredHeight:
                            privilegeLabel.implicitHeight + 30

                        radius: 10
                        color: "#252A38"
                        border.color: "#363C4D"

                        Label {
                            id: privilegeLabel

                            anchors.fill: parent
                            anchors.margins: 15

                            text: settingsPage.privilegeStatus

                            color: "#F59E0B"
                            font.pixelSize: 14

                            wrapMode: Text.WordWrap
                        }
                    }

                    Label {
                        Layout.fillWidth: true

                        text: "Installation and removal operations "
                              + "are currently limited to previews. "
                              + "Privileged execution will be "
                              + "implemented in a later milestone."

                        color: "#9299AC"
                        font.pixelSize: 13

                        wrapMode: Text.WordWrap
                    }
                }
            }

            // About DeskStore card
            Rectangle {
                Layout.fillWidth: true
                Layout.preferredHeight:
                    aboutLayout.implicitHeight + 40

                radius: 16
                color: "#1B1F2C"
                border.color: "#292E3D"

                ColumnLayout {
                    id: aboutLayout

                    anchors.fill: parent
                    anchors.margins: 20

                    spacing: 16

                    Label {
                        text: "About DeskStore"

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
                        text: "DeskStore"

                        color: "#60A5FA"
                        font.pixelSize: 30
                        font.bold: true
                    }

                    Label {
                        Layout.fillWidth: true

                        text: "A native Linux desktop environment "
                              + "manager designed to simplify "
                              + "discovering, installing, removing "
                              + "and managing desktop environments."

                        color: "#9299AC"
                        font.pixelSize: 14

                        wrapMode: Text.WordWrap
                    }

                    InformationRow {
                        label: "Project Version"
                        value: "1.0"
                    }

                    InformationRow {
                        label: "Development Status"
                        value: "In Development"
                        valueColor: "#F59E0B"
                    }

                    InformationRow {
                        label: "Programming Language"
                        value: "C++20"
                    }

                    InformationRow {
                        label: "UI Framework"
                        value: "Qt 6 / QML"
                    }

                    InformationRow {
                        label: "Build System"
                        value: "CMake"
                    }

                    InformationRow {
                        label: "Target Platform"
                        value: "Linux"
                    }

                    InformationRow {
                        label: "Developer"
                        value: "Sanskar Wadkar"
                    }
                }
            }

            // Last refresh timestamp
            Label {
                Layout.fillWidth: true

                text: "Last refreshed: "
                      + settingsPage.lastRefreshed

                color: "#9299AC"
                font.pixelSize: 12

                wrapMode: Text.WordWrap
            }

            Item {
                Layout.preferredHeight: 10
            }
        }
    }
}
