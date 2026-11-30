import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import Caronte.UI 1.0
import "../components"

// Vista de gestion de cuentas (RF-01, RF-02, RF-03, RF-04, RN-01, RN-04).
Item {
    id: root
    required property var theme

    property string pendingArchiveId: ""
    property bool pendingArchiveTarget: true
    property string actionError: ""

    AccountDialog {
        id: accountDialog
        theme: root.theme
    }

    ConfirmDialog {
        id: archiveDialog
        theme: root.theme
        onConfirmed: {
            root.actionError = App.setAccountArchived(root.pendingArchiveId, root.pendingArchiveTarget)
        }
    }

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

            // Cabecera y acciones principales
            Flow {
                Layout.fillWidth: true
                spacing: 12

                ColumnLayout {
                    spacing: 2
                    width: Math.max(240, pageCol.width - 190)

                    Label {
                        text: "Cuentas"
                        color: theme.textPrimary
                        font.pixelSize: 24
                        font.bold: true
                    }

                    Label {
                        text: "Crea, edita o archiva tus cuentas sin perder nunca el historial."
                        color: theme.textSecondary
                        font.pixelSize: 13
                        wrapMode: Text.WordWrap
                        Layout.fillWidth: true
                    }
                }

                Button {
                    text: "+ Nueva cuenta"
                    onClicked: accountDialog.openCreate()
                    background: Rectangle {
                        color: parent.hovered ? theme.accentHover : theme.accent
                        radius: theme.radiusSm
                    }
                    contentItem: Label {
                        text: parent.text
                        color: theme.accentText
                        font.pixelSize: 14
                        font.bold: true
                        leftPadding: 16
                        rightPadding: 16
                        topPadding: 10
                        bottomPadding: 10
                    }
                }
            }

            // Controles de visualizacion: Patrimonio total opcional (RF-04/RF-19) y Cuentas archivadas (RF-03)
            Flow {
                Layout.fillWidth: true
                spacing: 18

                CheckBox {
                    text: "Mostrar patrimonio total"
                    checked: App.showNetWorth
                    onToggled: App.showNetWorth = checked
                    contentItem: Label {
                        text: parent.text
                        color: theme.textPrimary
                        font.pixelSize: 13
                        leftPadding: parent.indicator.width + parent.spacing
                        verticalAlignment: Text.AlignVCenter
                    }
                }

                CheckBox {
                    text: "Mostrar cuentas archivadas"
                    checked: App.showArchivedAccounts
                    onToggled: App.showArchivedAccounts = checked
                    contentItem: Label {
                        text: parent.text
                        color: theme.textPrimary
                        font.pixelSize: 13
                        leftPadding: parent.indicator.width + parent.spacing
                        verticalAlignment: Text.AlignVCenter
                    }
                }
            }

            // Tarjeta de Patrimonio Total (oculta por defecto; solo suma cuentas activas — RF-04, RN-04, RF-19)
            Rectangle {
                visible: App.showNetWorth
                Layout.fillWidth: true
                implicitHeight: netWorthRow.implicitHeight + 28
                color: theme.accentSoftBg
                border.color: theme.accent
                border.width: 1
                radius: theme.radiusMd

                RowLayout {
                    id: netWorthRow
                    anchors.fill: parent
                    anchors.margins: 14
                    spacing: 12

                    ColumnLayout {
                        Layout.fillWidth: true
                        spacing: 2

                        Label {
                            text: "Patrimonio total (solo cuentas activas)"
                            color: theme.textSecondary
                            font.pixelSize: 12
                            font.bold: true
                        }

                        Label {
                            text: App.activeNetWorthText
                            color: theme.textPrimary
                            font.pixelSize: 26
                            font.bold: true
                        }
                    }
                }
            }

            // Mensaje de error de accion (ej. al desarchivar con nombre duplicado)
            Rectangle {
                visible: root.actionError !== ""
                Layout.fillWidth: true
                implicitHeight: actErrLbl.implicitHeight + 16
                color: theme.dangerSoftBg
                border.color: theme.danger
                border.width: 1
                radius: theme.radiusSm

                Label {
                    id: actErrLbl
                    anchors.fill: parent
                    anchors.margins: 8
                    text: root.actionError
                    color: theme.danger
                    font.pixelSize: 13
                    wrapMode: Text.WordWrap
                }
            }

            // Estado vacio si aun no hay cuentas
            Rectangle {
                visible: App.accounts.length === 0
                Layout.fillWidth: true
                implicitHeight: emptyCol.implicitHeight + 48
                color: theme.surfaceBg
                border.color: theme.border
                border.width: 1
                radius: theme.radiusMd

                ColumnLayout {
                    id: emptyCol
                    anchors.centerIn: parent
                    width: Math.min(420, parent.width - 32)
                    spacing: 10

                    Label {
                        text: "Todavía no tienes cuentas creadas"
                        color: theme.textPrimary
                        font.pixelSize: 16
                        font.bold: true
                        horizontalAlignment: Text.AlignHCenter
                        Layout.fillWidth: true
                    }

                    Label {
                        text: "Crea tu primera cuenta (por ejemplo Nómina o Ahorro) para empezar a llevar el control de tu dinero."
                        color: theme.textSecondary
                        font.pixelSize: 13
                        wrapMode: Text.WordWrap
                        horizontalAlignment: Text.AlignHCenter
                        Layout.fillWidth: true
                    }

                    Button {
                        text: "Crear mi primera cuenta"
                        Layout.alignment: Qt.AlignHCenter
                        Layout.topMargin: 6
                        onClicked: accountDialog.openCreate()
                        background: Rectangle {
                            color: parent.hovered ? theme.accentHover : theme.accent
                            radius: theme.radiusSm
                        }
                        contentItem: Label {
                            text: parent.text
                            color: theme.accentText
                            font.pixelSize: 13
                            font.bold: true
                            leftPadding: 16
                            rightPadding: 16
                            topPadding: 9
                            bottomPadding: 9
                        }
                    }
                }
            }

            // Cuadricula responsive de tarjetas de cuenta (1, 2 o 3 columnas segun ancho de ventana — RUI-01)
            GridLayout {
                visible: App.accounts.length > 0
                Layout.fillWidth: true
                columns: pageCol.width >= 920 ? 3 : (pageCol.width >= 580 ? 2 : 1)
                columnSpacing: 14
                rowSpacing: 14

                Repeater {
                    model: App.accounts
                    delegate: Rectangle {
                        required property var modelData
                        Layout.fillWidth: true
                        implicitHeight: cardCol.implicitHeight + 28
                        color: theme.surfaceBg
                        border.color: theme.border
                        border.width: 1
                        radius: theme.radiusMd
                        opacity: modelData.isArchived ? 0.72 : 1.0

                        // Franja de color configurable de la cuenta (RF-01)
                        Rectangle {
                            anchors.left: parent.left
                            anchors.top: parent.top
                            anchors.bottom: parent.bottom
                            width: 5
                            radius: theme.radiusMd
                            color: modelData.color
                        }

                        ColumnLayout {
                            id: cardCol
                            anchors.fill: parent
                            anchors.leftMargin: 18
                            anchors.rightMargin: 16
                            anchors.topMargin: 14
                            anchors.bottomMargin: 14
                            spacing: 10

                            RowLayout {
                                Layout.fillWidth: true
                                spacing: 10

                                Rectangle {
                                    width: 36
                                    height: 36
                                    radius: 10
                                    color: modelData.color
                                    opacity: 0.18

                                    Label {
                                        anchors.centerIn: parent
                                        text: App.accountIconLabel(modelData.icon)
                                        font.pixelSize: 18
                                    }
                                }

                                ColumnLayout {
                                    Layout.fillWidth: true
                                    spacing: 2

                                    RowLayout {
                                        Layout.fillWidth: true
                                        spacing: 6

                                        Label {
                                            text: modelData.name
                                            color: theme.textPrimary
                                            font.pixelSize: 16
                                            font.bold: true
                                            elide: Text.ElideRight
                                            Layout.fillWidth: true
                                        }

                                        Rectangle {
                                            visible: modelData.isArchived
                                            color: theme.badgeBg
                                            radius: 4
                                            implicitWidth: archLbl.implicitWidth + 10
                                            implicitHeight: archLbl.implicitHeight + 4

                                            Label {
                                                id: archLbl
                                                anchors.centerIn: parent
                                                text: "Archivada"
                                                color: theme.textSecondary
                                                font.pixelSize: 11
                                                font.bold: true
                                            }
                                        }
                                    }

                                    Label {
                                        visible: modelData.notes !== ""
                                        text: modelData.notes
                                        color: theme.textSecondary
                                        font.pixelSize: 12
                                        elide: Text.ElideRight
                                        Layout.fillWidth: true
                                    }
                                }
                            }

                            Label {
                                text: modelData.balanceText
                                color: modelData.balanceCents < 0 ? theme.danger : theme.textPrimary
                                font.pixelSize: 22
                                font.bold: true
                            }

                            RowLayout {
                                Layout.fillWidth: true
                                spacing: 8

                                Button {
                                    text: "Editar"
                                    onClicked: accountDialog.openEdit(modelData)
                                    background: Rectangle {
                                        color: parent.hovered ? theme.surfaceHover : "transparent"
                                        border.color: theme.borderStrong
                                        border.width: 1
                                        radius: theme.radiusSm
                                    }
                                    contentItem: Label {
                                        text: parent.text
                                        color: theme.textPrimary
                                        font.pixelSize: 12
                                        leftPadding: 12
                                        rightPadding: 12
                                        topPadding: 6
                                        bottomPadding: 6
                                    }
                                }

                                Button {
                                    text: modelData.isArchived ? "Desarchivar" : "Archivar"
                                    onClicked: {
                                        root.pendingArchiveId = modelData.id
                                        root.pendingArchiveTarget = !modelData.isArchived
                                        archiveDialog.titleText = modelData.isArchived
                                            ? "Desarchivar cuenta"
                                            : "Archivar cuenta"
                                        archiveDialog.messageText = modelData.isArchived
                                            ? "¿Quieres volver a activar la cuenta «" + modelData.name + "»?"
                                            : "¿Seguro que quieres archivar la cuenta «" + modelData.name + "»? Conservará todo su historial, pero no aparecerá para nuevos movimientos ni en el patrimonio total."
                                        archiveDialog.confirmLabel = modelData.isArchived ? "Desarchivar" : "Archivar"
                                        archiveDialog.destructive = !modelData.isArchived
                                        archiveDialog.open()
                                    }
                                    background: Rectangle {
                                        color: parent.hovered ? theme.surfaceHover : "transparent"
                                        border.color: theme.borderStrong
                                        border.width: 1
                                        radius: theme.radiusSm
                                    }
                                    contentItem: Label {
                                        text: parent.text
                                        color: modelData.isArchived ? theme.accent : theme.textSecondary
                                        font.pixelSize: 12
                                        leftPadding: 12
                                        rightPadding: 12
                                        topPadding: 6
                                        bottomPadding: 6
                                    }
                                }

                                Item { Layout.fillWidth: true }
                            }
                        }
                    }
                }
            }
        }
    }
}
