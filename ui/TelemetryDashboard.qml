import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import AutoConfigUi

ColumnLayout {
    id: dash
    required property var game
    spacing: 12

    Label {
        Layout.fillWidth: true
        text: dash.game.vehicle.name || qsTr("Test vehicle")
        color: Theme.ink
        font.pixelSize: 21
        font.bold: true
        wrapMode: Text.WordWrap
    }
    Label {
        Layout.fillWidth: true
        text: qsTr("%1 hp  /  %2 mph max").arg(dash.game.vehicle.horsepower || 0).arg(dash.game.vehicle.topSpeed || 0)
        color: Theme.muted
        wrapMode: Text.WordWrap
    }
    Rectangle {
        Layout.fillWidth: true
        Layout.preferredHeight: 91
        radius: 5
        color: Theme.canvas
        border.color: Theme.border
        Column {
            anchors.centerIn: parent
            Label {
                anchors.horizontalCenter: parent.horizontalCenter
                text: dash.game.speed
                color: Theme.accent
                font.pixelSize: 37
                font.bold: true
            }
            Label { anchors.horizontalCenter: parent.horizontalCenter; text: qsTr("mph"); color: Theme.muted }
        }
    }
    Repeater {
        model: [{label: qsTr("Fuel"), value: dash.game.fuel}, {label: qsTr("Vehicle health"), value: dash.game.health}]
        ColumnLayout {
            required property var modelData
            Layout.fillWidth: true
            spacing: 4
            Label {
                text: parent.modelData.label + "  " + parent.modelData.value + "%"
                color: Theme.ink
            }
            Rectangle {
                Layout.fillWidth: true
                Layout.preferredHeight: 5
                color: Theme.border
                radius: 2
                Rectangle {
                    width: parent.width * modelData.value / 100
                    height: parent.height
                    radius: 2
                    color: modelData.value > 25 ? Theme.accent : "#da7361"
                    Behavior on width { NumberAnimation { duration: 100 } }
                }
            }
        }
    }
    RowLayout {
        Layout.fillWidth: true
        Rectangle { width: 12; height: 12; radius: 2; color: dash.game.vehicle.color || Theme.accent }
        Label {
            Layout.fillWidth: true
            text: dash.game.vehicle.paint || ""
            color: Theme.muted
            wrapMode: Text.WordWrap
        }
    }
    Label {
        Layout.fillWidth: true
        visible: !!dash.game.vehicle.gps
        text: dash.game.navigation
        wrapMode: Text.WordWrap
        color: Theme.ok
    }
}
