import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import "Theme.js" as Theme

Dialog {
    id: dialog

    signal selectOptionsRequested()
    signal aboutRequested()

    objectName: "settingsDialog"
    title: backend.tr(backend.language, "⚙ CONFIGURACIÓ")
    modal: true
    width: 560
    height: 400
    anchors.centerIn: Overlay.overlay
    closePolicy: Popup.CloseOnEscape
    standardButtons: Dialog.NoButton

    contentItem: ColumnLayout {
        spacing: 14

        Label {
            Layout.fillWidth: true
            text: backend.tr(backend.language, "Tria l'idioma de la interfície:")
            color: Theme.textDark
            font.pointSize: 10
            wrapMode: Text.WordWrap
        }

        RowLayout {
            Layout.fillWidth: true
            spacing: 10

            AppButton {
                objectName: "languageEsButton"
                Layout.fillWidth: true
                Layout.preferredHeight: 42
                text: backend.tr(backend.language, "Espanyol")
                variant: backend.language === "es" ? "primary" : "secondary"
                onClicked: backend.language = "es"
            }

            AppButton {
                objectName: "languageCaButton"
                Layout.fillWidth: true
                Layout.preferredHeight: 42
                text: backend.tr(backend.language, "Català")
                variant: backend.language === "ca" ? "primary" : "secondary"
                onClicked: backend.language = "ca"
            }
        }

        Label {
            Layout.fillWidth: true
            text: backend.tr(backend.language, "La selecció es desa automàticament.")
            color: Theme.textMuted
            font.pointSize: 9
            wrapMode: Text.WordWrap
        }

        Rectangle {
            Layout.fillWidth: true
            Layout.preferredHeight: 1
            color: Theme.border
        }

        Label {
            Layout.fillWidth: true
            text: backend.tr(backend.language, "Selecciona una secció de configuració.")
            color: Theme.textDark
            font.pointSize: 10
            wrapMode: Text.WordWrap
        }

        RowLayout {
            Layout.fillWidth: true
            spacing: 10

            AppButton {
                objectName: "selectOptionsButton"
                Layout.fillWidth: true
                Layout.preferredHeight: 52
                text: backend.tr(backend.language, "⌨ DESPLEGABLES")
                variant: "secondary"
                onClicked: dialog.selectOptionsRequested()
            }

            AppButton {
                objectName: "aboutButton"
                Layout.fillWidth: true
                Layout.preferredHeight: 52
                text: backend.tr(backend.language, "ℹ ACERCA DE")
                variant: "secondary"
                onClicked: dialog.aboutRequested()
            }
        }

        Item {
            Layout.fillWidth: true
            Layout.fillHeight: true
        }

        RowLayout {
            Layout.fillWidth: true
            spacing: 10

            Label {
                Layout.fillWidth: true
                text: backend.tr(backend.language, "Versió 1.0")
                color: Theme.textMuted
                font.pointSize: 9
            }

            AppButton {
                text: backend.tr(backend.language, "TANCAR")
                onClicked: dialog.close()
            }
        }
    }
}
