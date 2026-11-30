import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import Caronte.UI 1.0

// Formulario de alta y edicion de cuenta fiel a RF-01 y RF-02 (sin campo 'type').
Dialog {
    id: root

    required property var theme

    property bool editMode: false
    property string accountId: ""
    property string selectedColor: "" // Vacio al crear -> color aleatorio (RF-01)
    property string selectedIcon: ""  // Vacio al crear -> icono aleatorio (RF-01)
    property string errorText: ""

    function openCreate() {
        editMode = false
        accountId = ""
        nameField.text = ""
        balanceField.text = ""
        selectedColor = ""
        selectedIcon = ""
        notesField.text = ""
        errorText = ""
        open()
        nameField.forceActiveFocus()
    }

    function openEdit(account) {
        editMode = true
        accountId = account.id
        nameField.text = account.name
        balanceField.text = account.initialBalanceInput
        selectedColor = account.color
        selectedIcon = account.icon
        notesField.text = account.notes
        errorText = ""
        open()
        nameField.forceActiveFocus()
    }

    function submit() {
        var err = ""
        if (editMode) {
            err = App.updateAccount(
                accountId,
                nameField.text,
                balanceField.text,
                selectedColor,
                selectedIcon,
                notesField.text
            )
        } else {
            err = App.createAccount(
                nameField.text,
                balanceField.text,
                selectedColor,
                selectedIcon,
                notesField.text
            )
        }

        if (err !== "") {
            errorText = err
        } else {
            errorText = ""
            close()
        }
    }

    modal: true
    anchors.centerIn: parent
    width: Math.min(500, parent ? parent.width - 32 : 500)
    height: Math.min(contentCol.implicitHeight + 4, parent ? parent.height - 32 : 620)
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

    contentItem: Flickable {
        clip: true
        contentWidth: width
        contentHeight: contentCol.implicitHeight
        boundsBehavior: Flickable.StopAtBounds

        ColumnLayout {
            id: contentCol
            width: parent.width
            spacing: 0

            ColumnLayout {
                Layout.fillWidth: true
                Layout.margins: 22
                spacing: 14

                Label {
                    text: root.editMode ? "Editar cuenta" : "Nueva cuenta"
                    color: theme.textPrimary
                    font.pixelSize: 19
                    font.bold: true
                }

                // Error de validacion
                Rectangle {
                    visible: root.errorText !== ""
                    Layout.fillWidth: true
                    implicitHeight: errLbl.implicitHeight + 16
                    color: theme.dangerSoftBg
                    border.color: theme.danger
                    border.width: 1
                    radius: theme.radiusSm

                    Label {
                        id: errLbl
                        anchors.fill: parent
                        anchors.margins: 8
                        text: root.errorText
                        color: theme.danger
                        font.pixelSize: 13
                        wrapMode: Text.WordWrap
                    }
                }

                // 1. Nombre (obligatorio, RF-01)
                ColumnLayout {
                    Layout.fillWidth: true
                    spacing: 4

                    Label {
                        text: "Nombre de la cuenta *"
                        color: theme.textPrimary
                        font.pixelSize: 13
                        font.bold: true
                    }

                    TextField {
                        id: nameField
                        Layout.fillWidth: true
                        placeholderText: "Ej. Nómina, Ahorro, Efectivo..."
                        placeholderTextColor: theme.textMuted
                        color: theme.textPrimary
                        font.pixelSize: 14
                        leftPadding: 12
                        rightPadding: 12
                        topPadding: 9
                        bottomPadding: 9
                        onAccepted: root.submit()
                        background: Rectangle {
                            color: theme.inputBg
                            border.color: nameField.activeFocus ? theme.accent : theme.borderStrong
                            border.width: nameField.activeFocus ? 2 : 1
                            radius: theme.radiusSm
                        }
                    }
                }

                // 2. Saldo inicial (opcional, 0,00 EUR por defecto, RF-01 / RN-01)
                ColumnLayout {
                    Layout.fillWidth: true
                    spacing: 4

                    Label {
                        text: "Saldo inicial (€) — opcional"
                        color: theme.textPrimary
                        font.pixelSize: 13
                        font.bold: true
                    }

                    TextField {
                        id: balanceField
                        Layout.fillWidth: true
                        placeholderText: "0,00 (si lo dejas vacío empieza en 0,00 €)"
                        placeholderTextColor: theme.textMuted
                        color: theme.textPrimary
                        font.pixelSize: 14
                        leftPadding: 12
                        rightPadding: 12
                        topPadding: 9
                        bottomPadding: 9
                        onAccepted: root.submit()
                        background: Rectangle {
                            color: theme.inputBg
                            border.color: balanceField.activeFocus ? theme.accent : theme.borderStrong
                            border.width: balanceField.activeFocus ? 2 : 1
                            radius: theme.radiusSm
                        }
                    }
                }

                // 3. Color (aleatorio al crear o configurable de la paleta de RF-01)
                ColumnLayout {
                    Layout.fillWidth: true
                    spacing: 6

                    Label {
                        text: root.editMode ? "Color" : "Color (aleatorio si no eliges)"
                        color: theme.textPrimary
                        font.pixelSize: 13
                        font.bold: true
                    }

                    Flow {
                        Layout.fillWidth: true
                        spacing: 8

                        // Opcion Aleatorio (solo en creacion)
                        Button {
                            visible: !root.editMode
                            text: "Aleatorio"
                            onClicked: root.selectedColor = ""
                            background: Rectangle {
                                color: root.selectedColor === "" ? theme.accentSoftBg : theme.inputBg
                                border.color: root.selectedColor === "" ? theme.accent : theme.borderStrong
                                border.width: root.selectedColor === "" ? 2 : 1
                                radius: theme.radiusSm
                            }
                            contentItem: Label {
                                text: parent.text
                                color: root.selectedColor === "" ? theme.accent : theme.textSecondary
                                font.pixelSize: 12
                                font.bold: root.selectedColor === ""
                                leftPadding: 10
                                rightPadding: 10
                                topPadding: 5
                                bottomPadding: 5
                            }
                        }

                        Repeater {
                            model: App.defaultColors
                            delegate: Rectangle {
                                required property string modelData
                                width: 28
                                height: 28
                                radius: 14
                                color: modelData
                                border.color: root.selectedColor === modelData ? theme.textPrimary : "transparent"
                                border.width: root.selectedColor === modelData ? 3 : 0

                                MouseArea {
                                    anchors.fill: parent
                                    cursorShape: Qt.PointingHandCursor
                                    onClicked: root.selectedColor = modelData
                                }
                            }
                        }
                    }
                }

                // 4. Icono (aleatorio al crear o configurable del catalogo de RF-01)
                ColumnLayout {
                    Layout.fillWidth: true
                    spacing: 6

                    Label {
                        text: root.editMode ? "Icono" : "Icono (aleatorio si no eliges)"
                        color: theme.textPrimary
                        font.pixelSize: 13
                        font.bold: true
                    }

                    Flow {
                        Layout.fillWidth: true
                        spacing: 8

                        Button {
                            visible: !root.editMode
                            text: "Aleatorio"
                            onClicked: root.selectedIcon = ""
                            background: Rectangle {
                                color: root.selectedIcon === "" ? theme.accentSoftBg : theme.inputBg
                                border.color: root.selectedIcon === "" ? theme.accent : theme.borderStrong
                                border.width: root.selectedIcon === "" ? 2 : 1
                                radius: theme.radiusSm
                            }
                            contentItem: Label {
                                text: parent.text
                                color: root.selectedIcon === "" ? theme.accent : theme.textSecondary
                                font.pixelSize: 12
                                font.bold: root.selectedIcon === ""
                                leftPadding: 10
                                rightPadding: 10
                                topPadding: 5
                                bottomPadding: 5
                            }
                        }

                        Repeater {
                            model: App.defaultAccountIcons
                            delegate: Button {
                                required property string modelData
                                text: App.accountIconLabel(modelData)
                                onClicked: root.selectedIcon = modelData
                                background: Rectangle {
                                    color: root.selectedIcon === modelData ? theme.accentSoftBg : theme.inputBg
                                    border.color: root.selectedIcon === modelData ? theme.accent : theme.borderStrong
                                    border.width: root.selectedIcon === modelData ? 2 : 1
                                    radius: theme.radiusSm
                                }
                                contentItem: Label {
                                    text: parent.text
                                    font.pixelSize: 16
                                    horizontalAlignment: Text.AlignHCenter
                                    verticalAlignment: Text.AlignVCenter
                                    leftPadding: 8
                                    rightPadding: 8
                                    topPadding: 4
                                    bottomPadding: 4
                                }
                            }
                        }
                    }
                }

                // 5. Notas (opcionales, RF-01)
                ColumnLayout {
                    Layout.fillWidth: true
                    spacing: 4

                    Label {
                        text: "Notas — opcional"
                        color: theme.textPrimary
                        font.pixelSize: 13
                        font.bold: true
                    }

                    TextField {
                        id: notesField
                        Layout.fillWidth: true
                        placeholderText: "Notas sobre esta cuenta..."
                        placeholderTextColor: theme.textMuted
                        color: theme.textPrimary
                        font.pixelSize: 14
                        leftPadding: 12
                        rightPadding: 12
                        topPadding: 9
                        bottomPadding: 9
                        onAccepted: root.submit()
                        background: Rectangle {
                            color: theme.inputBg
                            border.color: notesField.activeFocus ? theme.accent : theme.borderStrong
                            border.width: notesField.activeFocus ? 2 : 1
                            radius: theme.radiusSm
                        }
                    }
                }

                // Botones de accion
                RowLayout {
                    Layout.fillWidth: true
                    Layout.topMargin: 6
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
                            leftPadding: 14
                            rightPadding: 14
                            topPadding: 8
                            bottomPadding: 8
                        }
                    }

                    Button {
                        text: root.editMode ? "Guardar cambios" : "Crear cuenta"
                        onClicked: root.submit()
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
                            topPadding: 8
                            bottomPadding: 8
                        }
                    }
                }
            }
        }
    }
}
