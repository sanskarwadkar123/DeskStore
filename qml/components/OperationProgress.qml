
import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

Rectangle {
    id: root

    // Public properties
    property int progress: 0
    property bool running: false
    property bool indeterminate: false
    property string statusText: "Ready"

    implicitWidth: 600
    implicitHeight: 110

    color: "#191C27"
    radius: 10

    border.color: "#30363D"
    border.width: 1

    ColumnLayout {
        anchors.fill: parent
        anchors.margins: 15

        spacing: 12

        // Progress heading
        RowLayout {
            Layout.fillWidth: true

            Label {
                text: "Operation Progress"

                color: "#E6EDF3"
                font.pixelSize: 14
                font.bold: true
            }

            Item {
                Layout.fillWidth: true
            }

            Label {
                text: root.indeterminate
                      ? "..."
                      : Math.max(0, Math.min(100,
                          root.progress)) + "%"

                color: "#7EE787"
                font.pixelSize: 22
                font.bold: true
            }
        }

        // Progress bar
        ProgressBar {
            id: progressBar

            Layout.fillWidth: true
            Layout.preferredHeight: 10

            from: 0
            to: 100

            value: Math.max(
                0,
                Math.min(100, root.progress)
            )

            indeterminate: root.indeterminate
                           && root.running

            palette.highlight: root.progress === 100
                               ? "#22C55E"
                               : "#58A6FF"

            palette.mid: "#30363D"
        }

        // Operation status
        Label {
            Layout.fillWidth: true

            text: root.statusText

            color: "#9299AC"
            font.pixelSize: 12

            wrapMode: Text.WordWrap
        }
    }
}
