/*
 * TimeScrubber.qml — the reconstruction-time transport (Krita's animation
 * timeline scrubber, adapted for deep time). Drag to scrub; play loops from
 * present day to the model's oldest age; speed presets like GPlates'
 * animation speed control.
 *
 * GPlates is Copyright (C) 2003-2024 The University of Sydney, Australia and
 * other contributors, licensed GPL-2.0. This Android port is likewise GPL-2.0.
 */
import QtQuick
import QtQuick.Controls.Material
import QtQuick.Layouts

Rectangle {
    id: sheet
    height: 132
    radius: 18
    color: "#D90A1A28"
    z: 10

    property real timeMa: 0
    property real minMa: 0
    property real maxMa: 410
    property bool playing: false
    property real speed: 5
    signal scrub(real value)
    signal playToggled()
    signal speedChanged(real s)

    function fmt(t) {
        return t >= 100 ? Math.round(t) + " Ma" : t.toFixed(1) + " Ma";
    }

    ColumnLayout {
        anchors.fill: parent
        anchors.margins: 10
        spacing: 2

        RowLayout {
            Layout.fillWidth: true
            Label {
                text: sheet.fmt(sheet.timeMa)
                font.bold: true
                font.pixelSize: 18
                color: "#6EC6E8"
            }
            Label {
                text: " / " + sheet.fmt(sheet.maxMa)
                font.pixelSize: 12
                color: "#AEC4D4"
            }
            Item { Layout.fillWidth: true }
            Label {
                text: sheet.speed + " Ma/s"
                font.pixelSize: 11
                color: "#AEC4D4"
            }
        }

        Slider {
            id: slider
            Layout.fillWidth: true
            from: sheet.minMa
            to: Math.max(sheet.maxMa, 1)
            value: sheet.timeMa
            onMoved: sheet.scrub(value)
            onPressedChanged: if (!pressed) AndroidBridge.hapticTick()
        }

        RowLayout {
            Layout.fillWidth: true
            spacing: 4
            ToolButton { text: qsTr("⏮"); onClicked: sheet.scrub(0) }        // present day
            ToolButton { text: qsTr("−1"); onClicked: sheet.scrub(sheet.timeMa - 1) }
            ToolButton {
                text: sheet.playing ? qsTr("⏸") : qsTr("▶")
                font.pixelSize: 20
                Material.foreground: "#E8D9A8"
                onClicked: sheet.playToggled()
            }
            ToolButton { text: qsTr("+1"); onClicked: sheet.scrub(sheet.timeMa + 1) }
            ToolButton { text: qsTr("⏭"); onClicked: sheet.scrub(sheet.maxMa) }
            Item { Layout.fillWidth: true }
            ComboBox {
                flat: true
                implicitWidth: 110
                model: ["1 Ma/s", "5 Ma/s", "20 Ma/s", "50 Ma/s"]
                currentIndex: 1
                onActivated: function(i) { sheet.speedChanged([1,5,20,50][i]) }
            }
        }
    }
}
