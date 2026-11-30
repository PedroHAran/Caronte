import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import Caronte.UI 1.0
import "theme"
import "pages"

// Ventana nativa redimensionable de Caronte en Windows (RUI-01, RUI-02, RUI-04).
ApplicationWindow {
    id: window

    title: "Caronte"
    visible: true
    width: 1040
    height: 680
    minimumWidth: 520
    minimumHeight: 460
    color: appTheme.windowBg

    readonly property bool wideLayout: width >= 760

    Theme {
        id: appTheme
        dark: App.isDarkTheme
    }

    // Selector de tema reutilizable: Sistema / Claro / Oscuro (RUI-02)
    component ThemeSelector: RowLayout {
        spacing: 4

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
                    color: selected ? appTheme.accentSoftBg : "transparent"
                    border.color: selected ? appTheme.accent : appTheme.border
                    border.width: 1
                    radius: appTheme.radiusSm
                }
                contentItem: Label {
                    text: parent.text
                    color: selected ? appTheme.accent : appTheme.textSecondary
                    font.pixelSize: 12
                    font.bold: selected
                    horizontalAlignment: Text.AlignHCenter
                    verticalAlignment: Text.AlignVCenter
                    topPadding: 6
                    bottomPadding: 6
                    leftPadding: 8
                    rightPadding: 8
                }
            }
        }
    }

    // Flujo principal: si aun no hay usuario inicial -> OnboardingPage (RNF-03)
    OnboardingPage {
        anchors.fill: parent
        visible: !App.hasInitialUser
        theme: appTheme
    }

    // Aplicacion principal tras registrar nombre inicial (una sola instancia de contenido para redimensionar sin perder estado)
    Item {
        anchors.fill: parent
        visible: App.hasInitialUser

        // Barra lateral izquierda en ventana ancha (>= 760 px)
        Rectangle {
            id: sidebar
            visible: window.wideLayout
            anchors.left: parent.left
            anchors.top: parent.top
            anchors.bottom: parent.bottom
            width: 230
            color: appTheme.sidebarBg

            Rectangle {
                anchors.right: parent.right
                anchors.top: parent.top
                anchors.bottom: parent.bottom
                width: 1
                color: appTheme.border
            }

            ColumnLayout {
                anchors.fill: parent
                anchors.margins: 18
                spacing: 16

                ColumnLayout {
                    Layout.fillWidth: true
                    spacing: 2

                    Label {
                        text: "Caronte"
                        color: appTheme.textPrimary
                        font.pixelSize: 22
                        font.bold: true
                    }

                    Label {
                        text: "Hola, " + App.userName
                        color: appTheme.textSecondary
                        font.pixelSize: 13
                        elide: Text.ElideRight
                        Layout.fillWidth: true
                    }
                }

                Button {
                    text: "Cuentas"
                    Layout.fillWidth: true
                    background: Rectangle {
                        color: appTheme.accentSoftBg
                        radius: appTheme.radiusSm
                    }
                    contentItem: Label {
                        text: parent.text
                        color: appTheme.accent
                        font.pixelSize: 14
                        font.bold: true
                        leftPadding: 12
                        rightPadding: 12
                        topPadding: 10
                        bottomPadding: 10
                    }
                }

                Item { Layout.fillHeight: true }

                ColumnLayout {
                    Layout.fillWidth: true
                    spacing: 6

                    Label {
                        text: "Tema"
                        color: appTheme.textSecondary
                        font.pixelSize: 12
                        font.bold: true
                    }

                    ThemeSelector {
                        Layout.fillWidth: true
                    }
                }
            }
        }

        // Barra superior compacta en ventana estrecha (< 760 px)
        Rectangle {
            id: topBar
            visible: !window.wideLayout
            anchors.left: parent.left
            anchors.right: parent.right
            anchors.top: parent.top
            height: topBarRow.implicitHeight + 20
            color: appTheme.sidebarBg

            Rectangle {
                anchors.left: parent.left
                anchors.right: parent.right
                anchors.bottom: parent.bottom
                height: 1
                color: appTheme.border
            }

            RowLayout {
                id: topBarRow
                anchors.fill: parent
                anchors.margins: 10
                spacing: 12

                Label {
                    text: "Caronte · " + App.userName
                    color: appTheme.textPrimary
                    font.pixelSize: 15
                    font.bold: true
                    elide: Text.ElideRight
                    Layout.fillWidth: true
                }

                ThemeSelector {
                    Layout.preferredWidth: 210
                }
            }
        }

        // Unica instancia de contenido: se reancla suavemente al cambiar entre modo ancho y compacto
        AccountsPage {
            anchors.left: window.wideLayout ? sidebar.right : parent.left
            anchors.right: parent.right
            anchors.top: window.wideLayout ? parent.top : topBar.bottom
            anchors.bottom: parent.bottom
            theme: appTheme
        }
    }
}
