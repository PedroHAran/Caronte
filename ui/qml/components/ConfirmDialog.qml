import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

// Dialogo modal de confirmacion reutilizable en Espanol (RUI-04, RF-03, RF-12).
Dialog {
    id: root

    required property var theme
    property string titleText: "Confirmar acción"
    property string messageText: ""
    property string confirmLabel: "Confirmar"
    property bool destructive: false

    signal confirmed()

    modal: true
    anchors.centerIn: parent
    width: Math.min(440, parent ? parent.width - 32 : 440)
    padding: 0
    closePolicy: Popup.CloseOnEscape | Popup.CloseOnPressOutside

    Overlay.modal: Rectangle {
        color: theme.dark ? "#AA020617" : "#660F172A"
    }

    background: Rectangle {
        color: theme.surfaceBg
        border.color: theme.border
        border.width: 1
        radius: theme.radiusLg
    }

    contentItem: ColumnLayout {
        spacing: 0

        ColumnLayout {
            Layout.fillWidth: true
            Layout.margins: 22
            spacing: 12

            Label {
                text: root.titleText
                color: theme.textPrimary
                font.pixelSize: 18
                font.bold: true
                wrapMode: Text.WordWrap
                Layout.fillWidth: true
            }

            Label {
                text: root.messageText
                color: theme.textSecondary
                font.pixelSize: 14
                wrapMode: Text.WordWrap
                Layout.fillWidth: true
            }

            RowLayout {
                Layout.fillWidth: true
                Layout.topMargin: 8
                spacing: 10

                Item { Layout.fillWidth: true }

                Button {
                    text: "Cancelar"
                    onClicked: root.close()
                    background: Rectangle {
                        color: parent.hovered ? theme.surfaceHover : "transparent"
                        border.color: theme.borderStrong
                        border.width: 1
                        radius: theme.radiusSm
                    }
                    contentItem: Label {
                        text: parent.text
                        color: theme.textPrimary
                        font.pixelSize: 13
                        horizontalAlignment: Text.AlignHCenter
                        verticalAlignment: Text.AlignVCenter
                        leftPadding: 14
                        rightPadding: 14
                        topPadding: 8
                        bottomPadding: 8
                    }
                }

                Button {
                    text: root.confirmLabel
                    onClicked: {
                        root.confirmed()
                        root.close()
                    }
                    background: Rectangle {
                        color: root.destructive
                            ? (parent.hovered ? "#B91C1C" : theme.danger)
                            : (parent.hovered ? theme.accentHover : theme.accent)
                        radius: theme.radiusSm
                    }
                    contentItem: Label {
                        text: parent.text
                        color: "#FFFFFF"
                        font.pixelSize: 13
                        font.bold: true
                        horizontalAlignment: Text.AlignHCenter
                        verticalAlignment: Text.AlignVCenter
                        leftPadding: 16
                        rightPadding: 16
                        topPadding: 8
                        bottomPadding: 8
                    }
                }
            }
        }
    }
}
