/*
 * CanvasOnlyButton.qml — the one-tap return affordance while in canvas-only
 * mode (mirrors Krita's canvas-only mode toggle).
 *
 * GPlates is Copyright (C) 2003-2024 The University of Sydney, Australia and
 * other contributors, licensed GPL-2.0. This Android port is likewise GPL-2.0.
 */
import QtQuick
import QtQuick.Controls.Material

ToolButton {
    text: qsTr("⛶")
    opacity: 0.45
    z: 30
    width: 44; height: 44

    background: Rectangle {
        radius: 22
        color: "#800A1A28"
        border.color: "#5C7B90"
        border.width: 1
    }

    Material.foreground: "#D5E4EE"

    // Signal wiring: Main.qml instantiates this in canvas-only mode.
    signal clicked2()
    TapHandler {
        onTapped: parent.clicked2()
    }
}
