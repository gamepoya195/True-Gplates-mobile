/*
 * Main.qml — GPlates mobile shell, Krita-Android style: canvas first, floating
 * chrome on top. Layout (right-handed phone, thumb reachable):
 *
 *   ┌──────────────────────────────────────────┐
 *   │ [☰]  GPlates      status        [⤢]      │  TopBar (hamburger, zoom, cursor)
 *   │                                          │
 *   │                                    ┌──┐  │
 *   │           GLOBE CANVAS               │▓▓│ │  LeftToolbox strip (right edge)
 *   │   (fills the whole window; chrome    │▓▓│ │   — drag / pick / measure / zoom
 *   │    hides in Canvas-Only mode)        └──┘  │
 *   │                                          │
 *   │              ┌──────────────────┐         │
 *   │              │  time scrubber   │         │  TimeScrubber (bottom sheet)
 *   │              └──────────────────┘         │
 *   └──────────────────────────────────────────┘
 *
 * GPlates is Copyright (C) 2003-2024 The University of Sydney, Australia and
 * other contributors, licensed GPL-2.0. This Android port is likewise GPL-2.0.
 */
import QtQuick
import QtQuick.Controls.Material
import QtQuick.Layouts
import org.gplates.mobile

ApplicationWindow {
    id: root
    width: 400; height: 800
    visible: true
    title: qsTr("GPlates")
    color: "#04121D"

    Material.theme: Material.Dark
    Material.primary: "#6EC6E8"
    Material.accent: "#E8D9A8"

    // ---- app state -----------------------------------------------------------
    property bool canvasOnly: false          // Krita's canvas-only mode
    property string activeTool: "drag"       // drag | pick | measure | zoom
    property var lastPick: ({})
    property real hudX: 0
    property real hudY: 0
    property bool hudOpen: false

    function toggleCanvasOnly() {
        root.canvasOnly = !root.canvasOnly;
    }

    // ---- globe canvas --------------------------------------------------------
    GlobeCanvas {
        id: canvas
        anchors.fill: parent
        canvasOnly: root.canvasOnly
        enabled: true

        onFeaturePicked: function(info) {
            root.lastPick = info;
            if (info.onGlobe) {
                // v1: coordinates readout; feature identity lands with pick-wiring (PORTING.md).
                GPlates.statusMessage = qsTr("Tap at %1°, %2°")
                        .arg(info.lat.toFixed(1)).arg(info.lon.toFixed(1));
            } else {
                GPlates.statusMessage = qsTr("Off the globe");
            }
        }
        onLongPressHudRequested: function(x, y) {
            root.hudX = x; root.hudY = y; root.hudOpen = true;
        }
        onCursorMoved: function(text) {
            // S Pen hover / DeX cursor readout lives in the TopBar.
        }
    }

    // ---- floating chrome ------------------------------------------------------
    TopBar {
        id: topBar
        visible: !root.canvasOnly
        anchors { top: parent.top; left: parent.left; right: parent.right }
        cursorPosition: GPlates.cursorPosition
        statusMessage: GPlates.statusMessage
        busy: GPlates.busy
        onHamburgerClicked: drawer.open()
        onCanvasOnlyClicked: root.toggleCanvasOnly()
        onResetViewClicked: GPlates.camera.resetView()
    }

    LeftToolbox {
        id: toolbox
        visible: !root.canvasOnly
        anchors { right: parent.right; margins: 6; verticalCenter: parent.verticalCenter }
        activeTool: root.activeTool
        onToolSelected: function(tool) { root.activeTool = tool; }
    }

    TimeScrubber {
        id: scrubber
        visible: !root.canvasOnly
        anchors { left: parent.left; right: parent.right; bottom: parent.bottom; }
        timeMa: GPlates.time.timeMa
        minMa: GPlates.time.minMa
        maxMa: GPlates.time.maxMa
        playing: GPlates.time.playing
        speed: GPlates.time.speedMaPerSecond
        onScrub: function(value) { GPlates.time.timeMa = value; }
        onPlayToggled: GPlates.time.togglePlay()
        onSpeedChanged: function(s) { GPlates.time.speedMaPerSecond = s; }
    }

    // Krita's brush-HUD analogue: long-press opens the touch HUD at the finger.
    TouchHud {
        id: hud
        visible: root.hudOpen
        x: Math.min(root.hudX, root.width - width - 12)
        y: Math.min(root.hudY, root.height - height - 64)
        activeTool: root.activeTool
        timeMa: GPlates.time.timeMa
        onClosed: root.hudOpen = false
        onToolSelected: function(tool) { root.activeTool = tool; root.hudOpen = false; }
    }

    FeatureInfoCard {
        id: infoCard
        visible: !root.canvasOnly && root.lastPick.onGlobe === true
        anchors { left: parent.left; bottom: parent.bottom; margins: 12 }
        lat: (root.lastPick && root.lastPick.lat) ? root.lastPick.lat : 0
        lon: (root.lastPick && root.lastPick.lon) ? root.lastPick.lon : 0
        statusMessage: GPlates.statusMessage
    }

    // ---- navigation drawer (loaded files / layers) -----------------------------
    Drawer {
        id: drawer
        edge: Qt.LeftEdge
        width: Math.min(root.width * 0.72, 340)
        height: root.height

        background: Rectangle { color: "#0A1A28" }

        ColumnLayout {
            anchors.fill: parent
            anchors.margins: 12
            spacing: 10

            Label {
                text: qsTr("Loaded files")
                font.bold: true
                font.pixelSize: 16
                color: "#D5E4EE"
            }

            ListView {
                id: fileList
                Layout.fillWidth: true
                Layout.fillHeight: true
                clip: true
                model: GPlates.layers
                delegate: ItemDelegate {
                    width: fileList.width
                    text: model.name + "  ·  " + model.role + "  ·  " + model.featureCount + " features"
                    onClicked: { }
                }
                Label {
                    anchors.centerIn: parent
                    visible: fileList.count === 0
                    text: qsTr("No files loaded yet.\nUse Open files or Load demo data.")
                    horizontalAlignment: Text.AlignHCenter
                    color: "#AEC4D4"
                }
            }

            Button {
                Layout.fillWidth: true
                text: qsTr("Open files…")
                onClicked: { GPlates.files.pickFiles(); drawer.close(); }
            }
            Button {
                Layout.fillWidth: true
                text: qsTr("Load demo data")
                onClicked: { GPlates.files.loadDemoData(); drawer.close(); }
            }
            Button {
                Layout.fillWidth: true
                flat: true
                text: qsTr("Clear all")
                onClicked: { GPlates.files.clearAll(); drawer.close(); }
            }
        }
    }

    // Busy veil while GPlates parses/reconstructs.
    BusyIndicator {
        anchors.centerIn: parent
        visible: GPlates.busy
        running: GPlates.busy
    }
}
