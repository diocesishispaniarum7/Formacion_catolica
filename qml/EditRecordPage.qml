import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import "Theme.js" as Theme

Item {
    id: page

    property string message: ""
    property bool messageOk: true
    readonly property bool hasSelection: backend.editRecordId > 0

    function showMessage(text, ok) {
        message = text
        messageOk = ok
        messageTimer.restart()
    }

    function save() {
        var result = backend.updateRecord(form.getValues())
        showMessage(result.message, result.ok)
    }

    function deleteRecord() {
        var result = backend.deleteRecord()
        showMessage(result.message, result.ok)
    }

    Timer {
        id: messageTimer
        interval: 3500
        onTriggered: page.message = ""
    }

    ColumnLayout {
        anchors.fill: parent
        spacing: 8

        Label {
            Layout.fillWidth: true
            text: backend.editTitle
            color: Theme.warningDark
            font.pointSize: 11
            font.bold: true
            elide: Text.ElideRight
        }

        Label {
            Layout.fillWidth: true
            text: page.message
            color: page.messageOk ? Theme.success : Theme.danger
            font.bold: true
            visible: text !== ""
            wrapMode: Text.WordWrap
        }

        // ---------- Selector de registre ----------
        Rectangle {
            Layout.fillWidth: true
            Layout.preferredHeight: selectorContent.implicitHeight + 28
            visible: !page.hasSelection
            color: "white"
            radius: 10

            ColumnLayout {
                id: selectorContent
                anchors.fill: parent
                anchors.margins: 14
                spacing: 10

                Label {
                    Layout.fillWidth: true
                    text: backend.tr(backend.language,
                                     "Selecciona el registre que vols actualitzar:")
                    color: Theme.textDark
                    font.pointSize: 10
                    wrapMode: Text.WordWrap
                }

                AppComboBox {
                    id: recordSelector
                    objectName: "editRecordSelector"
                    Layout.fillWidth: true
                    model: backend.recordChoices
                    textRole: "label"
                    valueRole: "id"
                }

                RowLayout {
                    Layout.fillWidth: true
                    spacing: 10

                    AppButton {
                        objectName: "editRecordButton"
                        text: backend.tr(backend.language, "✏️ Editar")
                        enabled: recordSelector.count > 0
                        onClicked: backend.loadRecord(recordSelector.currentValue)
                    }

                    Item {
                        Layout.fillWidth: true
                    }
                }
            }
        }

        RecordForm {
            id: form
            objectName: "editRecordForm"
            Layout.fillWidth: true
            Layout.fillHeight: true
            visible: page.hasSelection
            sections: backend.sections
        }

        RowLayout {
            Layout.fillWidth: true
            spacing: 10
            visible: page.hasSelection

            AppButton {
                text: backend.tr(backend.language, "💾 Desar canvis")
                variant: "warning"
                enabled: backend.editRecordId > 0
                onClicked: page.save()
            }

            AppButton {
                text: backend.tr(backend.language, "🗑️ Eliminar registre")
                variant: "danger"
                enabled: backend.editRecordId > 0
                onClicked: confirmDelete.open()
            }

            Item {
                Layout.fillWidth: true
            }
        }
    }

    Connections {
        target: backend

        function onEditValuesChanged() {
            form.load(backend.editValues)
        }
    }

    Dialog {
        id: confirmDelete
        objectName: "confirmDeleteDialog"
        title: backend.tr(backend.language, "Confirmar eliminació")
        modal: true
        width: 480
        x: Math.round((parent.width - width) / 2)
        y: Math.round((parent.height - height) / 2)
        standardButtons: Dialog.Yes | Dialog.No
        closePolicy: Popup.CloseOnEscape

        onAccepted: page.deleteRecord()

        contentItem: Label {
            text: backend.tr(backend.language,
                             "Segur que vols eliminar aquest registre?")
                  + "\n"
                  + backend.tr(backend.language, "Aquesta acció no es pot desfer.")
            wrapMode: Text.WordWrap
            color: Theme.textDark
        }
    }
}
