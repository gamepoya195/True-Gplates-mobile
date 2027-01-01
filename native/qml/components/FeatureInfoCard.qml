/*
 * FeatureInfoCard.qml — bottom-left query readout (GPlates' "Click to query"
 * equivalent, Krita-overlay styled).
 *
 * GPlates is Copyright (C) 2003-2024 The University of Sydney, Australia and
 * other contributors, licensed GPL-2.0. This Android port is likewise GPL-2.0.
 */
import QtQuick
import QtQuick.Controls.Material
import QtQuick.Layouts

Rectangle {
    id: card
    width: layout.implicitWidth + 24
    height: layout.implicitHeight + 16
    radius: 14
    color: "#D90A1A28"
    border.color: "#3D7E9E"
    z: 10

    property real lat: 0
    property real lon: 0
    property string statusMessage: ""

    ColumnLayout {
        id: layout
        anchors.fill: parent
        anchors.margins: 8
        spacing: 2
        Label {
            text: qsTr("Query")
            font.bold: true
            color: "#D5E4EE"
        }
        Label {
            text: qsTr("Lat %1°  Lon %2°").arg(card.lat.toFixed(1)).arg(card.lon.toFixed(1))
            font.family: "monospace"
            color: "#6EC6E8"
        }
        Label {
            text: card.statusMessage
            font.pixelSize: 11
            color: "#AEC4D4"
            elide: Text.ElideRight
        }
    }
}
