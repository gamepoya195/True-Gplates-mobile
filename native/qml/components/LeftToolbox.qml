/*
 * LeftToolbox.qml — vertical tool strip pinned to the right screen edge
 * (thumb-reachable, like Krita's toolbox). v1 tools:
 *   drag (rotate globe), pick (query features), measure (distance/azimuth),
 *   zoom (focused pinch region), and canvas-only is on the TopBar.
 *
 * GPlates is Copyright (C) 2003-2024 The University of Sydney, Australia and
 * other contributors, licensed GPL-2.0. This Android port is likewise GPL-2.0.
 */
import QtQuick
import QtQuick.Controls.Material

Rectangle {
    id: rail
    width: 52
    height: tools.implicitHeight + 12
    radius: 26
    color: "#B30A1A28"
    z: 10

    property string activeTool: "drag"
    signal toolSelected(string tool)

    Column {
        id: tools
        x: 6; y: 6
        spacing: 6

        ToolButton {
            text: qsTr("↻"); width: 40; height: 40
            opacity: rail.activeTool === "drag" ? 1.0 : 0.55
            Material.foreground: rail.activeTool === "drag" ? "#6EC6E8" : "#D5E4EE"
            onClicked: rail.toolSelected("drag")
        }
        ToolButton {
            text: qsTr("☝"); width: 40; height: 40
            opacity: rail.activeTool === "pick" ? 1.0 : 0.55
            Material.foreground: rail.activeTool === "pick" ? "#6EC6E8" : "#D5E4EE"
            onClicked: rail.toolSelected("pick")
        }
        ToolButton {
            text: qsTr("📐"); width: 40; height: 40
            opacity: rail.activeTool === "measure" ? 1.0 : 0.55
            Material.foreground: rail.activeTool === "measure" ? "#6EC6E8" : "#D5E4EE"
            onClicked: rail.toolSelected("measure")
        }
        ToolButton {
            text: qsTr("🔍"); width: 40; height: 40
            opacity: rail.activeTool === "zoom" ? 1.0 : 0.55
            Material.foreground: rail.activeTool === "zoom" ? "#6EC6E8" : "#D5E4EE"
            onClicked: rail.toolSelected("zoom")
        }
    }
}
