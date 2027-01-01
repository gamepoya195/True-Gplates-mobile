/*
 * TouchHud.qml — the long-press HUD (Krita's brush HUD analogue). Shows the
 * active tool, current reconstruction time, and quick tool switching; closes
 * on tap-outside or Close.
 *
 * GPlates is Copyright (C) 2003-2024 The University of Sydney, Australia and
 * other contributors, licensed GPL-2.0. This Android port is likewise GPL-2.0.
 */
import QtQuick
import QtQuick.Controls.Material
import QtQuick.Layouts

Rectangle {
    id: hud
    width: 208
    height: 168
    radius: 14
    color: "#E60A1A28"
    border.color: "#5C7B90"
    border.width: 1
    z: 20

    property string activeTool: "drag"
    property real timeMa: 0
    signal closed()
    signal toolSelected(string tool)

    ColumnLayout {
        anchors.fill: parent
        anchors.margins: 10
        spacing: 8

        RowLayout {
            Layout.fillWidth: true
            Label {
                text: qsTr("Touch HUD")
                font.bold: true
                color: "#D5E4EE"
            }
            Item { Layout.fillWidth: true }
            ToolButton { text: qsTr("✕"); onClicked: hud.closed() }
        }

        Label {
            text: qsTr("Tool: %1").arg(hud.activeTool)
            color: "#6EC6E8"
        }
        Label {
            text: qsTr("Time: %1 Ma").arg(hud.timeMa.toFixed(1))
            color: "#AEC4D4"
        }

        RowLayout {
            spacing: 6
            ToolButton { text: qsTr("↻"); onClicked: hud.toolSelected("drag") }
            ToolButton { text: qsTr("☝"); onClicked: hud.toolSelected("pick") }
            ToolButton { text: qsTr("📐"); onClicked: hud.toolSelected("measure") }
            ToolButton { text: qsTr("🔍"); onClicked: hud.toolSelected("zoom") }
        }
    }
}
