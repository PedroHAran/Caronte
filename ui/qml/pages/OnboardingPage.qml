import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import Caronte.UI 1.0

// Pantalla de primer arranque (RNF-03, RNF-05): pide unicamente el nombre del usuario sin login.
Item {
    id: root
    required property var theme
    property string errorText: ""

    function submit() {
        var err = App.setupInitialUser(userNameField.text)
        errorText = err
    }

    Rectangle {
        anchors.centerIn: parent
        width: Math.min(440, parent.width - 32)
        implicitHeight: formCol.implicitHeight + 48
        color: theme.surfaceBg
        border.color: theme.border
        border.width: 1
        radius: theme.radiusLg

        ColumnLayout {
            id: formCol
            anchors.fill: parent
            anchors.margins: 24
            spacing: 16

            Label {
                text: "Caronte"
                color: theme.textPrimary
                font.pixelSize: 28
                font.bold: true
            }

            Label {
                text: "Bienvenido. Antes de empezar, indica tu nombre para registrar tu perfil local. Tus datos se guardarán 100 % en local en este equipo, sin contraseñas ni conexión a internet."
                color: theme.textSecondary
                font.pixelSize: 14
                wrapMode: Text.WordWrap
                Layout.fillWidth: true
            }

            Rectangle {
                visible: root.errorText !== ""
                Layout.fillWidth: true
                implicitHeight: errText.implicitHeight + 16
                color: theme.dangerSoftBg
                border.color: theme.danger
                border.width: 1
                radius: theme.radiusSm

                Label {
                    id: errText
                    anchors.fill: parent
                    anchors.margins: 8
                    text: root.errorText
                    color: theme.danger
                    font.pixelSize: 13
                    wrapMode: Text.WordWrap
                }
            }

            ColumnLayout {
                Layout.fillWidth: true
                spacing: 6

                Label {
                    text: "Tu nombre *"
                    color: theme.textPrimary
                    font.pixelSize: 13
                    font.bold: true
                }

                TextField {
                    id: userNameField
                    Layout.fillWidth: true
                    placeholderText: "Ej. Pedro"
                    placeholderTextColor: theme.textMuted
                    color: theme.textPrimary
                    font.pixelSize: 15
                    leftPadding: 12
                    rightPadding: 12
                    topPadding: 10
                    bottomPadding: 10
                    Component.onCompleted: forceActiveFocus()
                    onAccepted: root.submit()
                    background: Rectangle {
                        color: theme.inputBg
                        border.color: userNameField.activeFocus ? theme.accent : theme.borderStrong
                        border.width: userNameField.activeFocus ? 2 : 1
                        radius: theme.radiusSm
                    }
                }
            }

            Button {
                text: "Empezar a usar Caronte"
                Layout.fillWidth: true
                onClicked: root.submit()
                background: Rectangle {
                    color: parent.hovered ? theme.accentHover : theme.accent
                    radius: theme.radiusSm
                }
                contentItem: Label {
                    text: parent.text
                    color: theme.accentText
                    font.pixelSize: 14
                    font.bold: true
                    horizontalAlignment: Text.AlignHCenter
                    verticalAlignment: Text.AlignVCenter
                    topPadding: 11
                    bottomPadding: 11
                }
            }
        }
    }
}
