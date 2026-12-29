
import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

Rectangle {
    id: root

    // Public properties
    property string output: ""
    property string title: "Terminal Output"
    property bool autoScroll: true

    implicitWidth: 600
    implicitHeight: 300

    color: "#0D1117"
    radius: 10

    border.color: "#30363D"
    border.width: 1

    clip: true

    // Scroll to the latest output
    function scrollToBottom() {
        Qt.callLater(function() {
            if (root.autoScroll) {
                terminalScroll.contentItem.contentY =
                    Math.max(
                        0,
                        terminalScroll.contentItem.contentHeight
                        - terminalScroll.contentItem.height
                    )
            }
        })
    }

    onOutputChanged: scrollToBottom()

    ColumnLayout {
        anchors.fill: parent
        spacing: 0

        // =====================================
        // TERMINAL HEADER
        // =====================================

        Rectangle {
            Layout.fillWidth: true
            Layout.preferredHeight: 48

            color: "#161B22"

            RowLayout {
                anchors.fill: parent
                anchors.leftMargin: 14
                anchors.rightMargin: 10

                spacing: 12

                Label {
                    text: ">_"
                    color: "#7EE787"

                    font.pixelSize: 18
                    font.bold: true
                    font.family: "monospace"
                }

                Label {
                    text: root.title
                    color: "#E6EDF3"

                    font.pixelSize: 14
                    font.bold: true
                }

                Item {
                    Layout.fillWidth: true
                }

                CheckBox {
                    text: "Auto-scroll"
                    checked: root.autoScroll

                    palette.windowText: "#C9D1D9"

                    onToggled: {
                        root.autoScroll = checked

                        if (checked)
                            root.scrollToBottom()
                    }
                }

                Button {
                    text: "Copy"

                    enabled: root.output.length > 0

                    onClicked: {
                        terminalText.selectAll()
                        terminalText.copy()
                        terminalText.deselect()
                    }
                }
            }
        }

        // Header separator
        Rectangle {
            Layout.fillWidth: true
            Layout.preferredHeight: 1

            color: "#30363D"
        }

        // =====================================
        // TERMINAL CONTENT
        // =====================================

        ScrollView {
            id: terminalScroll

            Layout.fillWidth: true
            Layout.fillHeight: true

            clip: true

            contentWidth: availableWidth

            ScrollBar.vertical.policy: ScrollBar.AsNeeded
            ScrollBar.horizontal.policy: ScrollBar.AlwaysOff

            TextArea {
                id: terminalText

                text: root.output

                placeholderText: "Waiting for operation output..."
                placeholderTextColor: "#6E7681"

                readOnly: true
                selectByMouse: true

                textFormat: TextEdit.PlainText
                wrapMode: TextEdit.WrapAnywhere

                color: "#7EE787"

                font.family: "monospace"
                font.pixelSize: 13

                selectionColor: "#264F78"
                selectedTextColor: "#FFFFFF"

                padding: 14

                background: Rectangle {
                    color: "transparent"
                }

                onContentHeightChanged: {
                    root.scrollToBottom()
                }
            }
        }

        // Footer separator
        Rectangle {
            Layout.fillWidth: true
            Layout.preferredHeight: 1

            color: "#30363D"
        }

        // =====================================
        // TERMINAL FOOTER
        // =====================================

        Rectangle {
            Layout.fillWidth: true
            Layout.preferredHeight: 30

            color: "#161B22"

            RowLayout {
                anchors.fill: parent
                anchors.leftMargin: 14
                anchors.rightMargin: 14

                Label {
                    text: root.output.length === 0
                          ? "No output"
                          : root.output.length + " characters"

                    color: "#8B949E"
                    font.pixelSize: 11
                }

                Item {
                    Layout.fillWidth: true
                }

                Label {
                    text: root.autoScroll
                          ? "Auto-scroll enabled"
                          : "Auto-scroll paused"

                    color: "#8B949E"
                    font.pixelSize: 11
                }
            }
        }
    }
}
