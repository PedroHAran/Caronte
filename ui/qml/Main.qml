import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import Caronte.UI 1.0
import "theme"
import "pages"

// Ventana nativa redimensionable de Caronte en Windows (RUI-01, RUI-02, RUI-04, RUI-05).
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
    property string activePage: "accounts" // "accounts" | "settings"

    Theme {
        id: appTheme
        dark: App.isDarkTheme
    }

    // Boton de navegacion reutilizable para barra lateral y barra compacta
    component NavButton: Button {
        property bool active: false
        background: Rectangle {
            color: active ? appTheme.accentSoftBg : (parent.hovered ? appTheme.surfaceHover : "transparent")
            radius: appTheme.radiusSm
        }
        contentItem: Label {
            text: parent.text
            color: active ? appTheme.accent : appTheme.textPrimary
            font.pixelSize: 14
            font.bold: active
            leftPadding: 12
            rightPadding: 12
            topPadding: 9
            bottomPadding: 9
        }
    }

    // Flujo principal: si aun no hay usuario inicial -> OnboardingPage (RNF-03)
    OnboardingPage {
        anchors.fill: parent
        visible: !App.hasInitialUser
        theme: appTheme
    }

    // Aplicacion principal tras registrar nombre inicial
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
                spacing: 8

                ColumnLayout {
                    Layout.fillWidth: true
                    Layout.bottomMargin: 12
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

                NavButton {
                    text: "Cuentas"
                    active: window.activePage === "accounts"
                    Layout.fillWidth: true
                    onClicked: window.activePage = "accounts"
                }

                Item { Layout.fillHeight: true }

                // Boton de Ajustes (RUI-05): el tema vive dentro de Ajustes, no en la pantalla principal (RUI-02)
                NavButton {
                    text: "⚙ Ajustes"
                    active: window.activePage === "settings"
                    Layout.fillWidth: true
                    onClicked: window.activePage = "settings"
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
                spacing: 8

                Label {
                    text: "Caronte"
                    color: appTheme.textPrimary
                    font.pixelSize: 16
                    font.bold: true
                    Layout.fillWidth: true
                }

                NavButton {
                    text: "Cuentas"
                    active: window.activePage === "accounts"
                    onClicked: window.activePage = "accounts"
                }

                NavButton {
                    text: "⚙ Ajustes"
                    active: window.activePage === "settings"
                    onClicked: window.activePage = "settings"
                }
            }
        }

        // Contenedor unico de vistas: mantiene estado al redimensionar (RUI-01)
        Item {
            anchors.left: window.wideLayout ? sidebar.right : parent.left
            anchors.right: parent.right
            anchors.top: window.wideLayout ? parent.top : topBar.bottom
            anchors.bottom: parent.bottom

            AccountsPage {
                anchors.fill: parent
                visible: window.activePage === "accounts"
                theme: appTheme
            }

            SettingsPage {
                anchors.fill: parent
                visible: window.activePage === "settings"
                theme: appTheme
            }
        }
    }
}
