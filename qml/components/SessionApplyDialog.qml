import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

Dialog {
    id: dialog
    parent: Overlay.overlay
    anchors.centerIn: parent
    width: Math.min(520, parent.width - 40)
    modal: true
    title: "Apply Desktop Session"
    property var choices: []
    property string resultMessage: ""
    property bool applied: false
    property string environmentId: ""

    function openForEnvironment(environmentId) {
        openForSessions(environmentManager.sessionsForEnvironment(environmentId))
        dialog.environmentId = environmentId
    }

    function openForSessions(sessions) {
        dialog.environmentId = ""
        choices = sessions.map(function(session) {
            return { id: session.id, type: session.type,
                     label: session.name + " (" + session.type + ")" }
        })
        applied = false
        resultMessage = ""
        selector.currentIndex = choices.length > 0 ? 0 : -1
        open()
    }

    background: Rectangle {
        radius: 16
        color: "#1B1F2C"
        border.color: "#363C4D"
    }

    contentItem: ColumnLayout {
        spacing: 14
        Label {
            Layout.fillWidth: true
            text: dialog.choices.length > 0
                  ? "Choose a desktop session for your next login. Your current session will not be closed."
                  : "No matching installed session was detected. Install the desktop first, or choose an available session from the Sessions page."
            color: "#D1D5DB"
            wrapMode: Text.WordWrap
        }
        ComboBox {
            id: selector
            Layout.fillWidth: true
            visible: dialog.choices.length > 0
            model: dialog.choices
            textRole: "label"
            enabled: !dialog.applied
            onActivated: dialog.resultMessage = ""
        }
        Label {
            Layout.fillWidth: true
            visible: dialog.choices.length > 0
            text: "Automatic Apply supports LightDM and installed X11 sessions. For other login managers or Wayland sessions, select the session manually at login."
            color: "#9299AC"
            wrapMode: Text.WordWrap
        }
        Label {
            Layout.fillWidth: true
            visible: dialog.resultMessage.length > 0
            text: dialog.resultMessage
            color: dialog.applied ? "#22C55E" : "#F59E0B"
            wrapMode: Text.WordWrap
        }
        RowLayout {
            Layout.fillWidth: true
            Item { Layout.fillWidth: true }
            Button { text: "Close"; onClicked: dialog.close() }
            Button {
                text: "Apply for Next Login"
                enabled: environmentManager.isLinux() && !operationExecutor.busy && !dialog.applied
                         && selector.currentIndex >= 0 && selector.currentIndex < dialog.choices.length
                         && dialog.choices[selector.currentIndex].type === "X11"
                onClicked: {
                    const id = dialog.choices[selector.currentIndex].id
                    const result = dialog.environmentId.length > 0
                        ? environmentManager.applyEnvironmentSession(dialog.environmentId, id)
                        : environmentManager.applySession(id)
                    dialog.applied = !!result.success
                    dialog.resultMessage = result.message || "The session preference could not be changed."
                }
            }
        }
    }
}
