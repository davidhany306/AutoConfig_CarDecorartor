import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import AutoConfigUi

FocusScope {
    id: page
    required property var game
    property bool showTrace: false
    objectName: "testDrivePage"

    function focusDrive() { forceActiveFocus() }
    Keys.onPressed: event => { event.accepted = game.handleKey(event.key, true, event.isAutoRepeat) }
    Keys.onReleased: event => { event.accepted = game.handleKey(event.key, false, event.isAutoRepeat) }
    onActiveFocusChanged: if (!activeFocus) game.clearInput()

    ColumnLayout {
        anchors.fill: parent
        spacing: 10

        RowLayout {
            Layout.fillWidth: true
            Label { text: qsTr("Test Drive"); color: Theme.ink; font.pixelSize: 28; font.bold: true }
            Item { Layout.fillWidth: true }
            ActionButton {
                objectName: "driveStartPause"
                emphasis: true
                visible: page.game.status !== "finished"
                text: page.game.status === "running" ? qsTr("Pause")
                    : page.game.status === "paused" ? qsTr("Resume") : qsTr("Start")
                onClicked: {
                    if (page.game.status === "running") page.game.pause()
                    else page.game.start()
                    page.focusDrive()
                }
            }
            ActionButton {
                objectName: "driveRestart"
                enabled: page.game.status !== "ready"
                text: qsTr("Restart")
                onClicked: { page.game.restart(); page.focusDrive() }
            }
        }

        RowLayout {
            Layout.fillWidth: true
            Layout.fillHeight: true
            spacing: 10

            Rectangle {
                Layout.fillHeight: true
                Layout.preferredWidth: page.width < 930 ? 145 : 222
                color: Theme.panel
                border.color: Theme.border
                radius: 5
                ScrollView {
                    id: telemetryScroll
                    anchors.fill: parent
                    anchors.margins: 12
                    contentWidth: availableWidth
                    clip: true
                    TelemetryDashboard { width: telemetryScroll.availableWidth; game: page.game }
                }
            }

            Rectangle {
                Layout.fillWidth: true
                Layout.fillHeight: true
                color: Theme.canvas
                border.color: Theme.border
                radius: 5
                clip: true
                GameRoad { anchors.fill: parent; anchors.margins: 2; game: page.game }
                TapHandler { onTapped: page.focusDrive() }

                Rectangle {
                    anchors.centerIn: parent
                    width: Math.min(parent.width - 30, 330)
                    height: gameOverlay.implicitHeight + 34
                    visible: page.game.status !== "running"
                    radius: 6
                    color: "#ef17191b"
                    border.color: Theme.accent
                    ColumnLayout {
                        id: gameOverlay
                        anchors.left: parent.left
                        anchors.right: parent.right
                        anchors.top: parent.top
                        anchors.margins: 17
                        spacing: 8
                        Label {
                            Layout.fillWidth: true
                            horizontalAlignment: Text.AlignHCenter
                            text: page.game.status === "finished" ? qsTr("Game Over")
                                : page.game.status === "paused" ? qsTr("Paused") : qsTr("Ready to drive")
                            color: Theme.ink
                            font.pixelSize: 24
                            font.bold: true
                        }
                        Label {
                            Layout.fillWidth: true
                            horizontalAlignment: Text.AlignHCenter
                            wrapMode: Text.WordWrap
                            text: page.game.status === "finished"
                                ? qsTr("%1 points  /  %2 m").arg(page.game.score).arg(page.game.distance)
                                : qsTr("Steer around traffic and roadworks.")
                            color: Theme.muted
                        }
                        ActionButton {
                            Layout.alignment: Qt.AlignHCenter
                            text: page.game.status === "finished" ? qsTr("Restart")
                                : page.game.status === "paused" ? qsTr("Resume") : qsTr("Start")
                            emphasis: true
                            onClicked: {
                                if (page.game.status === "finished") page.game.restart()
                                else page.game.start()
                                page.focusDrive()
                            }
                        }
                    }
                }
            }

            Rectangle {
                Layout.fillHeight: true
                Layout.preferredWidth: page.width < 930 ? 168 : 252
                color: Theme.panel
                border.color: Theme.border
                radius: 5
                ScrollView {
                    id: runScroll
                    anchors.fill: parent
                    anchors.margins: 12
                    contentWidth: availableWidth
                    clip: true
                    ColumnLayout {
                        width: runScroll.availableWidth
                        spacing: 8
                        Label { text: qsTr("Drive summary"); font.bold: true; font.pixelSize: 18; color: Theme.ink }
                        Label { text: qsTr("%1 points").arg(page.game.score); font.pixelSize: 22; color: Theme.accent }
                        Label { text: qsTr("High score: %1").arg(page.game.highScore); color: Theme.muted }
                        Label { text: qsTr("%1 m  /  %2 s").arg(page.game.distance).arg(page.game.elapsed); color: Theme.ink }
                        Rectangle { Layout.fillWidth: true; height: 1; color: Theme.border }
                        Label { text: qsTr("Controls"); font.bold: true; color: Theme.ink }
                        Label {
                            Layout.fillWidth: true
                            text: qsTr("W / ↑  Accelerate\nS / ↓  Brake\nA D / ← →  Steer\nSpace  Pause or resume\nR  Restart")
                            color: Theme.muted
                            wrapMode: Text.WordWrap
                        }
                        Rectangle { Layout.fillWidth: true; height: 1; color: Theme.border }
                        Label { text: qsTr("Driving upgrades"); font.bold: true; color: Theme.ink }
                        Label {
                            Layout.fillWidth: true
                            text: page.game.vehicle.upgrades && page.game.vehicle.upgrades.length
                                ? page.game.vehicle.upgrades.join("\n") : qsTr("Standard setup")
                            color: Theme.muted
                            wrapMode: Text.WordWrap
                        }
                        Label {
                            Layout.fillWidth: true
                            visible: !!page.game.vehicle.features && page.game.vehicle.features.length > 0
                            text: qsTr("Selected options\n%1").arg(page.game.vehicle.features
                                ? page.game.vehicle.features.join(", ") : "")
                            color: Theme.muted
                            wrapMode: Text.WordWrap
                        }
                        ActionButton {
                            visible: !!page.game.vehicle.audio
                            text: page.game.audioEnabled ? qsTr("Mute music") : qsTr("Play music")
                            onClicked: { page.game.toggleAudio(); page.focusDrive() }
                        }
                        Label {
                            Layout.fillWidth: true
                            visible: page.showTrace
                            text: page.game.trace.join("\n")
                            color: Theme.ok
                            wrapMode: Text.Wrap
                        }
                    }
                }
            }
        }
    }
}
