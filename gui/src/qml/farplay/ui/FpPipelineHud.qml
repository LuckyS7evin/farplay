// SPDX-License-Identifier: LicenseRef-AGPL-3.0-only-OpenSSL
// Farplay — panneau « pipeline GPU » en jeu (F6) : coût de chaque étape par image
// reçue, total, latence mesurée et décodage. Barres colorées selon un budget de 8 ms.
import QtQuick
import QtQuick.Layouts
import org.streetpea.chiaking

Rectangle {
    id: hud
    readonly property var s: Farplay.snapshot
    readonly property real budget: 8
    readonly property bool tempUp: FarplayImage.upscaler === 3
    // Coût par image reçue : rendu (dont nettoyage et agrandissement spatial),
    // FSR temporel, frame gen (flux + synthèse / FSR).
    readonly property real total: (s.gpuFrameAvg || 0) + (tempUp ? (s.gpuUpscaleAvg || 0) : 0) + (s.fgCostMs || 0) + (s.gpuBlendAvg || 0)

    function f1(v) { return v === undefined || v === null || isNaN(v) ? "—" : Number(v).toFixed(1) }

    width: 420
    height: col.implicitHeight + 28
    radius: 16
    color: Qt.rgba(0.09, 0.08, 0.10, 0.82)
    border.width: 1
    border.color: Qt.rgba(0.96, 0.945, 0.933, 0.12)

    component Stage: Item {
        id: st
        property string label
        property var ms
        property color tone: Theme.coral
        Layout.fillWidth: true
        implicitHeight: 30
        Text {
            id: lbl
            anchors.left: parent.left
            anchors.top: parent.top
            text: st.label
            font.family: Theme.ui
            font.pixelSize: 14
            color: Theme.dim
        }
        Text {
            anchors.right: parent.right
            anchors.top: parent.top
            text: hud.f1(st.ms) + " ms"
            font.family: Theme.mono
            font.pixelSize: 14
            color: Theme.ivory
        }
        Rectangle {
            anchors.left: parent.left
            anchors.right: parent.right
            anchors.bottom: parent.bottom
            height: 4
            radius: 2
            color: Qt.rgba(0.96, 0.945, 0.933, 0.10)
            Rectangle {
                width: st.ms > 0 ? Math.max(4, Math.min(1, st.ms / hud.budget) * parent.width) : 0
                height: parent.height
                radius: 2
                color: st.ms > hud.budget * 0.6 ? Theme.alert : st.tone
                Behavior on width { NumberAnimation { duration: 200 } }
            }
        }
    }

    ColumnLayout {
        id: col
        anchors.left: parent.left
        anchors.right: parent.right
        anchors.top: parent.top
        anchors.margins: 14
        spacing: 8

        RowLayout {
            Layout.fillWidth: true
            Text {
                text: "Pipeline GPU"
                font.family: Theme.ui
                font.pixelSize: 16
                font.weight: Font.Medium
                color: Theme.ivory
                Layout.fillWidth: true
            }
            Text {
                text: hud.f1(hud.total) + " / " + hud.budget + " ms"
                font.family: Theme.mono
                font.pixelSize: 14
                color: hud.total > hud.budget ? Theme.alert : Theme.mint
            }
        }
        Stage { label: "Décodage (paquet → image)"; ms: hud.s.decodeMs; tone: Theme.dim }
        Stage { label: "Rendu de l'image reçue"; ms: hud.s.gpuFrameAvg }
        Stage { label: "   dont nettoyage (artefacts, couleur)"; ms: hud.s.gpuDenoiseAvg; tone: Theme.dim }
        Stage { label: hud.tempUp ? "FSR temporel" : "   dont agrandissement (" + (hud.s.upscaler || "—") + ")"; ms: hud.s.gpuUpscaleAvg; tone: hud.tempUp ? Theme.coral : Theme.dim }
        Stage { label: "Flux optique / nettoyeur temporel"; ms: hud.s.fgFlowMs }
        Stage { label: FarplayFrameGen.engine === 1 ? "Frame gen FSR" : "Frame gen Farplay"; ms: hud.s.fgSynthMs }
        Stage { label: "Composition (affichage)"; ms: hud.s.gpuBlendAvg; tone: Theme.dim }
        RowLayout {
            Layout.fillWidth: true
            Layout.topMargin: 4
            Text {
                text: "Latence mesurée"
                font.family: Theme.ui
                font.pixelSize: 14
                color: Theme.dim
                Layout.fillWidth: true
            }
            Text {
                text: hud.s.latencyMeasured > 0 ? Math.round(hud.s.latencyMeasured) + " ms · p95 " + Math.round(hud.s.latencyMeasuredP95) + " ms" : "—"
                font.family: Theme.mono
                font.pixelSize: 14
                color: hud.s.latencyMeasured > 33 ? Theme.alert : Theme.mint
            }
        }
        Text {
            text: "F6 : masquer"
            font.family: Theme.ui
            font.pixelSize: 12
            color: Theme.dim
        }
    }
}
