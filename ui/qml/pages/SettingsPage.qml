import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import Caronte.UI 1.0

// Seccion de Ajustes (RUI-05): centraliza preferencias como el tema visual (RUI-02).
Item {
    id: root
    required property var theme

    Flickable {
        anchors.fill: parent
        clip: true
        contentWidth: width
        contentHeight: pageCol.implicitHeight + 40
        boundsBehavior: Flickable.StopAtBounds

        ScrollBar.vertical: ScrollBar { policy: ScrollBar.AsNeeded }

        ColumnLayout {
            id: pageCol
            anchors.left: parent.left
            anchors.right: parent.right
            anchors.top: parent.top
            anchors.margins: 24
            spacing: 18

            ColumnLayout {
                Layout.fillWidth: true
                spacing: 2

                Label {
                    text: "Ajustes"
                    color: theme.textPrimary
                    font.pixelSize: 24
                    font.bold: true
                }

                Label {
                    text: "Configura las preferencias locales de Caronte."
                    color: theme.textSecondary
                    font.pixelSize: 13
                    wrapMode: Text.WordWrap
                    Layout.fillWidth: true
                }
            }

            // Tarjeta de Apariencia / Tema (RUI-02, RUI-05)
            Rectangle {
                Layout.fillWidth: true
                Layout.maximumWidth: 640
                implicitHeight: themeCardCol.implicitHeight + 36
                color: theme.surfaceBg
                border.color: theme.border
                border.width: 1
                radius: theme.radiusMd

                ColumnLayout {
                    id: themeCardCol
                    anchors.fill: parent
                    anchors.margins: 18
                    spacing: 12

                    ColumnLayout {
                        Layout.fillWidth: true
                        spacing: 2

                        Label {
                            text: "Tema de la aplicación"
                            color: theme.textPrimary
                            font.pixelSize: 16
                            font.bold: true
                        }

                        Label {
                            text: "Elige entre modo claro, modo oscuro o seguir automáticamente el tema de Windows."
                            color: theme.textSecondary
                            font.pixelSize: 13
                            wrapMode: Text.WordWrap
                            Layout.fillWidth: true
                        }
                    }

                    RowLayout {
                        Layout.fillWidth: true
                        spacing: 10

                        Repeater {
                            model: [
                                { mode: "system", label: "Sistema" },
                                { mode: "light",  label: "Claro"   },
                                { mode: "dark",   label: "Oscuro"  }
                            ]
                            delegate: Button {
                                required property var modelData
                                readonly property bool selected: App.themeMode === modelData.mode
                                text: modelData.label
                                Layout.fillWidth: true
                                onClicked: App.themeMode = modelData.mode
                                background: Rectangle {
                                    color: selected ? theme.accentSoftBg : theme.inputBg
                                    border.color: selected ? theme.accent : theme.borderStrong
                                    border.width: selected ? 2 : 1
                                    radius: theme.radiusSm
                                }
                                contentItem: Label {
                                    text: parent.text
                                    color: selected ? theme.accent : theme.textPrimary
                                    font.pixelSize: 13
                                    font.bold: selected
                                    horizontalAlignment: Text.AlignHCenter
                                    verticalAlignment: Text.AlignVCenter
                                    topPadding: 10
                                    bottomPadding: 10
                                    leftPadding: 12
                                    rightPadding: 12
                                }
                            }
                        }
                    }
                }
            }
        }
    }
}
