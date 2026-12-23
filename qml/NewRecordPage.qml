import QtQuick
import QtQuick.Controls
import QtQuick.Dialogs
import QtQuick.Layouts
import "Theme.js" as Theme

Item {
    id: page

    property string message: ""
    property bool messageOk: true

    function showMessage(text, ok) {
        message = text
        messageOk = ok
        messageTimer.restart()
    }

    function save() {
        var result = backend.createRecord(form.getValues())
        showMessage(result.message, result.ok)
        if (result.ok) {
            form.clear()
        }
    }

    FileDialog {
        id: pdfDialog
        title: backend.tr(backend.language,
                          "Selecciona on desar el formulari en PDF")
        fileMode: FileDialog.SaveFile
        defaultSuffix: "pdf"
        nameFilters: [ backend.tr(backend.language, "Fitxers PDF (*.pdf)") ]
        onAccepted: {
            var result = backend.exportFormPdf(form.getValues(), selectedFile)
            page.showMessage(result.message, result.ok)
        }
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
            text: page.message
            color: page.messageOk ? Theme.success : Theme.danger
            font.bold: true
            visible: text !== ""
            wrapMode: Text.WordWrap
        }

        RecordForm {
            id: form
            objectName: "newRecordForm"
            Layout.fillWidth: true
            Layout.fillHeight: true
            sections: backend.sections
        }

        RowLayout {
            Layout.fillWidth: true
            spacing: 10

            AppButton {
                text: backend.tr(backend.language, "💾 Desar")
                onClicked: page.save()
            }

            AppButton {
                text: backend.tr(backend.language, "🗑️ Netejar")
                variant: "secondary"
                onClicked: {
                    form.clear()
                    page.message = ""
                    messageTimer.stop()
                }
            }

            AppButton {
                objectName: "exportFormPdfButton"
                text: backend.tr(backend.language, "📄 Exportar PDF")
                variant: "secondary"
                onClicked: pdfDialog.open()
            }

            AppButton {
                objectName: "printFormButton"
                text: backend.tr(backend.language, "🖨️ Imprimir A4")
                variant: "secondary"
                onClicked: {
                    var result = backend.printForm(form.getValues())
                    page.showMessage(result.message, result.ok)
                }
            }

            Item {
                Layout.fillWidth: true
            }
        }
    }
}
