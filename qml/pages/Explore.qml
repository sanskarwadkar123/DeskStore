
import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import "../components"

Item {
    id: explorePage

    property var environments:
        environmentManager.allEnvironments()

    Component.onCompleted: environmentManager.refreshInstallationState()

    OperationDialog {
        id: catalogOperationDialog
    }

    SessionApplyDialog { id: applyDialog }

    // Navigation between Explore and Details
    StackView {
        id: navigationStack

        anchors.fill: parent

        initialItem: exploreComponent
    }

    // Environment Details component
    Component {
        id: detailsComponent

        EnvironmentDetails {
            onBackRequested: navigationStack.pop()
        }
    }

    // Explore page component
    Component {
        id: exploreComponent

        Item {
            id: catalogPage

            ScrollView {
                anchors.fill: parent
                clip: true
                contentWidth: availableWidth

                ColumnLayout {
                    width: Math.max(0, catalogPage.width - 20)
                    spacing: 20

                    // Page heading
                    Label {
                        text: "Discover Desktop Environments"

                        color: "white"
                        font.pixelSize: 26
                        font.bold: true
                    }

                    // Environment count
                    Label {
                        text: explorePage.environments.length
                              + " desktop environments available"

                        color: "#9299AC"
                        font.pixelSize: 15
                    }

                    // Platform information
                    Rectangle {
                        Layout.fillWidth: true
                        Layout.preferredHeight: 65

                        radius: 12
                        color: "#1B1F2C"
                        border.color: "#292E3D"

                        Label {
                            anchors.fill: parent
                            anchors.margins: 15

                            verticalAlignment: Text.AlignVCenter
                            wrapMode: Text.WordWrap

                            text: environmentManager.isLinux()
                                  ? "Distribution: "
                                    + environmentManager.distribution()
                                  : "Development mode — Linux operations unavailable"

                            color: "#9299AC"
                            font.pixelSize: 14
                        }
                    }

                    // Desktop environment cards
                    Repeater {
                        model: explorePage.environments

                        delegate: Rectangle {
                            id: environmentCard

                            required property var modelData

                            Layout.fillWidth: true
                            Layout.preferredHeight: Math.max(
                                240, cardContent.implicitHeight + 40
                            )

                            radius: 16
                            color: "#1B1F2C"

                            border.width: 1
                            border.color: "#292E3D"

                            ColumnLayout {
                                id: cardContent

                                anchors.fill: parent
                                anchors.margins: 20

                                spacing: 10

                                // Environment name
                                Label {
                                    text: environmentCard.modelData.name

                                    color: "white"
                                    font.pixelSize: 24
                                    font.bold: true
                                }

                                // Category
                                Label {
                                    text: environmentCard.modelData.category

                                    color: "#60A5FA"
                                    font.pixelSize: 13
                                }

                                // Description
                                Label {
                                    Layout.fillWidth: true

                                    text: environmentCard.modelData.description

                                    color: "#9299AC"
                                    font.pixelSize: 14
                                    wrapMode: Text.WordWrap
                                }

                                // Session types
                                Label {
                                    text: "Sessions: "
                                          + environmentCard.modelData
                                            .sessionTypes.join(", ")

                                    color: "#D1D5DB"
                                    font.pixelSize: 13
                                }

                                // Compatibility status
                                Label {
                                    text: environmentCard.modelData.compatible
                                          ? "Compatible with your system"
                                          : "Not compatible with your system"

                                    color: environmentCard.modelData.compatible
                                           ? "#22C55E"
                                           : "#EF4444"

                                    font.pixelSize: 13
                                }

                                Item {
                                    Layout.fillHeight: true
                                }

                                // Action buttons
                                RowLayout {
                                    spacing: 12

                                    Button {
                                        text: "Install"
                                        enabled: !operationExecutor.busy && !navigationStack.busy

                                        onClicked: catalogOperationDialog.showInstall(
                                            environmentCard.modelData.id,
                                            environmentCard.modelData.name)
                                    }

                                    Button {
                                        text: "Apply"
                                        visible: environmentManager.applicableEnvironmentIds.indexOf(environmentCard.modelData.id) >= 0
                                        enabled: visible && !operationExecutor.busy
                                        onClicked: applyDialog.openForEnvironment(environmentCard.modelData.id)
                                    }

                                    Button {
                                        text: "Official Website"

                                        onClicked: {
                                            Qt.openUrlExternally(
                                                environmentCard.modelData.website
                                            )
                                        }
                                    }

                                    Button {
                                        text: "View Details"

                                        enabled: !navigationStack.busy

                                        onClicked: {
                                            navigationStack.push(
                                                detailsComponent,
                                                {
                                                    environmentId:
                                                        environmentCard.modelData.id
                                                }
                                            )
                                        }
                                    }
                                }
                            }
                        }
                    }
                }
            }
        }
    }
}
