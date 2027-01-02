
import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import "../components"

Item {
    id: detailsPage

    required property string environmentId

    property var details:
        environmentManager.environmentDetails(environmentId)

    signal backRequested()

    // Installation and removal preview dialog
    OperationDialog {
        id: operationDialog
    }

    SessionApplyDialog { id: applyDialog }

    ScrollView {
        anchors.fill: parent
        clip: true
        contentWidth: availableWidth

        ColumnLayout {
            width: Math.max(0, detailsPage.width - 20)
            spacing: 20

            // Back button
            Button {
                text: "Back to Explore"

                onClicked: detailsPage.backRequested()
            }

            // Invalid environment message
            Label {
                Layout.fillWidth: true

                visible: !detailsPage.details.valid

                text: detailsPage.details.errorMessage
                      || "Environment not found"

                color: "#EF4444"
                wrapMode: Text.WordWrap
            }

            // Environment name
            Label {
                visible: detailsPage.details.valid

                text: detailsPage.details.name || ""

                color: "white"
                font.pixelSize: 32
                font.bold: true
            }

            // Environment category
            Label {
                visible: detailsPage.details.valid

                text: detailsPage.details.category || ""

                color: "#60A5FA"
                font.pixelSize: 14
            }

            // Environment information card
            Rectangle {
                visible: detailsPage.details.valid

                Layout.fillWidth: true
                Layout.preferredHeight:
                    informationLayout.implicitHeight + 40

                radius: 16
                color: "#1B1F2C"
                border.color: "#292E3D"

                ColumnLayout {
                    id: informationLayout

                    anchors.fill: parent
                    anchors.margins: 20

                    spacing: 15

                    Label {
                        text: "About"

                        color: "white"
                        font.pixelSize: 22
                        font.bold: true
                    }

                    Label {
                        Layout.fillWidth: true

                        text: detailsPage.details.description || ""

                        color: "#9299AC"
                        font.pixelSize: 15
                        wrapMode: Text.WordWrap
                    }

                    Rectangle {
                        Layout.fillWidth: true
                        Layout.preferredHeight: 1

                        color: "#292E3D"
                    }

                    Label {
                        text: "Supported Package Profiles"

                        color: "white"
                        font.pixelSize: 18
                        font.bold: true
                    }

                    Label {
                        Layout.fillWidth: true

                        text: (detailsPage.details.supportedDistros
                               || []).join(", ")

                        color: "#D1D5DB"
                        font.pixelSize: 14
                        wrapMode: Text.WordWrap
                    }

                    Label {
                        text: "Supported Sessions"

                        color: "white"
                        font.pixelSize: 18
                        font.bold: true
                    }

                    Label {
                        text: (detailsPage.details.sessionTypes
                               || []).join(", ")

                        color: "#D1D5DB"
                        font.pixelSize: 14
                    }
                }
            }

            // System compatibility card
            Rectangle {
                visible: detailsPage.details.valid

                Layout.fillWidth: true
                Layout.preferredHeight:
                    compatibilityLayout.implicitHeight + 40

                radius: 16
                color: "#1B1F2C"
                border.color: "#292E3D"

                ColumnLayout {
                    id: compatibilityLayout

                    anchors.fill: parent
                    anchors.margins: 20

                    spacing: 15

                    Label {
                        text: "System Compatibility"

                        color: "white"
                        font.pixelSize: 22
                        font.bold: true
                    }

                    Label {
                        text: "Distribution: "
                              + environmentManager.distribution()

                        color: "#D1D5DB"
                        font.pixelSize: 14
                    }

                    Label {
                        text: "Package Manager: "
                              + environmentManager.packageManagerName()

                        color: "#D1D5DB"
                        font.pixelSize: 14
                    }

                    Label {
                        text: detailsPage.details.compatible
                              ? "Compatible"
                              : "Not Compatible"

                        color: detailsPage.details.compatible
                               ? "#22C55E"
                               : "#EF4444"

                        font.pixelSize: 15
                        font.bold: true
                    }

                    Label {
                        text: "Required Packages"

                        color: "white"
                        font.pixelSize: 18
                        font.bold: true
                    }

                    Label {
                        Layout.fillWidth: true

                        text: {
                            var packages =
                                detailsPage.details.packages || []

                            return packages.length > 0
                                   ? packages.join(", ")
                                   : "No packages available for this system"
                        }

                        color: "#9299AC"
                        font.pixelSize: 14
                        wrapMode: Text.WordWrap
                    }
                }
            }

            // Action buttons
            RowLayout {
                visible: detailsPage.details.valid

                spacing: 15

                // Installation preview
                Button {
                    text: "Install"

                    enabled: !!detailsPage.details.valid && !operationExecutor.busy

                    onClicked: {
                        operationDialog.showInstall(
                            detailsPage.environmentId,
                            detailsPage.details.name
                        )
                    }
                }

                // Official website
                Button {
                    text: "Apply"
                    visible: environmentManager.applicableEnvironmentIds.indexOf(detailsPage.environmentId) >= 0
                    enabled: visible && !operationExecutor.busy
                    onClicked: applyDialog.openForEnvironment(detailsPage.environmentId)
                }

                Button {
                    text: "Official Website"

                    onClicked: {
                        Qt.openUrlExternally(
                            detailsPage.details.website
                        )
                    }
                }
            }
        }
    }
}
