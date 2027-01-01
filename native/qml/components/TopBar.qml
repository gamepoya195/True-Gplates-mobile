/*
 * TopBar.qml — floating top bar: hamburger (opens the drawer), title/status,
 * cursor coordinates (S Pen hover), zoom, canvas-only toggle (Krita's
 * "sketch"/canvas-only entry point).
 *
 * GPlates is Copyright (C) 2003-2024 The University of Sydney, Australia and
 * other contributors, licensed GPL-2.0. This Android port is likewise GPL-2.0.
 */
import QtQuick
import QtQuick.Controls.Material
import QtQuick.Layouts

Rectangle {
    id: bar
    height: 56
    color: "#B30A1A28"
    z: 10

    property string statusMessage: ""
    property string cursorPosition: ""
    property bool busy: false
    signal hamburgerClicked()
    signal canvasOnlyClicked()
    signal resetViewClicked()

    RowLayout {
        anchors.fill: parent
        anchors.leftMargin: 8
        anchors.rightMargin: 8
        spacing: 8

        ToolButton {
            icon.name: "open-menu"                  // theme icon; falls back to text
            text: qsTr("☰")
            onClicked: bar.hamburgerClicked()
            Material.foreground: "#D5E4EE"
        }

        ColumnLayout {
            spacing: 0
            Layout.fillWidth: true
            Label {
                text: qsTr("GPlates")
                font.bold: true
                font.pixelSize: 15
                color: "#D5E4EE"
                Layout.fillWidth: true
                elide: Text.ElideRight
            }
            Label {
                text: bar.busy ? qsTr("Working…") : bar.statusMessage
                font.pixelSize: 11
                color: "#AEC4D4"
                elide: Text.ElideRight
                Layout.fillWidth: true
            }
        }

        Label {
            visible: bar.cursorPosition.length > 0
            text: bar.cursorPosition
            font.pixelSize: 11
            font.family: "monospace"
            color: "#6EC6E8"
        }

        ToolButton {
            text: qsTr("⤢")
            onClicked: bar.resetViewClicked()
            Material.foreground: "#D5E4EE"
        }

        // Canvas-only (Krita: hides all chrome, one-tap return).
        ToolButton {
            text: qsTr("⛶")
            onClicked: bar.canvasOnlyClicked()
            Material.foreground: "#D5E4EE"
        }
    }
}
