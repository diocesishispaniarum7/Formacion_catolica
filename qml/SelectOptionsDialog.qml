import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import "Theme.js" as Theme

Dialog {
    id: dialog

    objectName: "selectOptionsDialog"
    title: backend.tr(backend.language, "Configuració dels desplegables")
    modal: true
    width: Math.min(940, (Overlay.overlay ? Overlay.overlay.width : 1100) - 40)
    height: Math.min(680, (Overlay.overlay ? Overlay.overlay.height : 800) - 40)
    anchors.centerIn: Overlay.overlay
    closePolicy: Popup.CloseOnEscape
    standardButtons: Dialog.NoButton

    property string currentFieldId: ""
    property string fieldLabel: ""
    property string message: ""
    property bool messageOk: true

    function entryFor(fieldId) {
        var fields = backend.selectFields
        for (var i = 0; i < fields.length; ++i) {
            if (fields[i].id === fieldId) {
                return fields[i]
            }
        }
        return null
    }

    function loadField(fieldId) {
        currentFieldId = fieldId
        var entry = entryFor(fieldId)
        fieldLabel = entry ? entry.label : ""
        message = ""

        optionsModel.clear()
        var options = backend.fieldOptions(fieldId)
        for (var i = 0; i < options.length; ++i) {
            optionsModel.append({ label: options[i].label })
        }
    }

    function saveOptions() {
        var labels = []
        for (var i = 0; i < optionsModel.count; ++i) {
            labels.push(String(optionsModel.get(i).label))
        }
        var result = backend.saveFieldOptions(currentFieldId, labels)
        loadField(currentFieldId)
        message = result.message
        messageOk = result.ok
    }

    function resetOptions() {
        var result = backend.resetFieldOptions(currentFieldId)
        loadField(currentFieldId)
        message = result.message
        messageOk = result.ok
    }

    onOpened: {
        if (currentFieldId === "" && backend.selectFields.length > 0) {
            loadField(backend.selectFields[0].id)
        } else {
            loadField(currentFieldId)
        }
    }

    Connections {
        target: backend

        function onSelectFieldsChanged() {
            var entry = dialog.entryFor(dialog.currentFieldId)
            if (entry) {
                dialog.fieldLabel = entry.label
            }
        }
    }

    ListModel {
        id: optionsModel
    }

    contentItem: ColumnLayout {
        spacing: 12

        Label {
            Layout.fillWidth: true
            text: backend.tr(backend.language,
                             "Tria un camp del formulari i edita'n les opcions.")
            color: Theme.textMuted
            font.pointSize: 10
            wrapMode: Text.WordWrap
        }

        RowLayout {
            Layout.fillWidth: true
            Layout.fillHeight: true
            spacing: 12

            // ---------- Llista de camps ----------
            Rectangle {
                Layout.preferredWidth: 300
                Layout.fillHeight: true
                color: "white"
                radius: 10
                clip: true

                ListView {
                    id: fieldList
                    objectName: "selectOptionsList"
                    anchors.fill: parent
                    anchors.margins: 8
                    model: backend.selectFields
                    clip: true
                    boundsBehavior: Flickable.StopAtBounds
                    ScrollBar.vertical: ScrollBar { }

                    delegate: Rectangle {
                        required property int index
                        required property var modelData

                        width: fieldList.width
                        height: 48
                        radius: 7
                        color: dialog.currentFieldId === modelData.id
                               ? Theme.selection
                               : fieldMouse.containsMouse
                                 ? "#f2f5fd"
                                 : (index % 2 === 0 ? "white" : "#fafbfd")

                        Column {
                            anchors.verticalCenter: parent.verticalCenter
                            anchors.left: parent.left
                            anchors.leftMargin: 10
                            anchors.right: parent.right
                            anchors.rightMargin: 8
                            spacing: 2

                            Text {
                                width: parent.width
                                text: modelData.label
                                color: Theme.textDark
                                font.pointSize: 10
                                font.bold: dialog.currentFieldId === modelData.id
                                elide: Text.ElideRight
                            }

                            Text {
                                width: parent.width
                                text: modelData.customized
                                      ? backend.tr(backend.language, "Personalitzat")
                                      : backend.tr(backend.language, "Per defecte")
                                color: modelData.customized ? Theme.primary
                                                            : Theme.textMuted
                                font.pointSize: 8
                                elide: Text.ElideRight
                            }
                        }

                        MouseArea {
                            id: fieldMouse
                            anchors.fill: parent
                            hoverEnabled: true
                            onClicked: dialog.loadField(modelData.id)
                        }
                    }
                }
            }

            // ---------- Editor d'opcions ----------
            Rectangle {
                Layout.fillWidth: true
                Layout.fillHeight: true
                color: "white"
                radius: 10

                ColumnLayout {
                    anchors.fill: parent
                    anchors.margins: 14
                    spacing: 10

                    Label {
                        objectName: "selectOptionsFieldLabel"
                        Layout.fillWidth: true
                        text: dialog.fieldLabel
                        color: Theme.primary
                        font.pointSize: 12
                        font.bold: true
                        elide: Text.ElideRight
                    }

                    Label {
                        Layout.fillWidth: true
                        text: backend.tr(backend.language, "Opcions del desplegable")
                        color: Theme.textMuted
                        font.pointSize: 9
                        font.bold: true
                    }

                    ScrollView {
                        id: optionScroll
                        Layout.fillWidth: true
                        Layout.fillHeight: true
                        contentWidth: availableWidth
                        ScrollBar.horizontal.policy: ScrollBar.AlwaysOff
                        clip: true

                        ColumnLayout {
                            width: parent.width
                            spacing: 8

                            Repeater {
                                model: optionsModel

                                delegate: RowLayout {
                                    required property int index
                                    required property string label

                                    Layout.fillWidth: true
                                    spacing: 8

                                    AppTextField {
                                        objectName: "selectOptionField_" + index
                                        Layout.fillWidth: true
                                        text: label
                                        onTextEdited: optionsModel.setProperty(
                                                          index, "label", text)
                                    }

                                    AppButton {
                                        objectName: "selectOptionUp_" + index
                                        text: "↑"
                                        variant: "secondary"
                                        implicitWidth: 34
                                        enabled: index > 0
                                        onClicked: optionsModel.move(
                                                       index, index - 1, 1)
                                    }

                                    AppButton {
                                        objectName: "selectOptionDown_" + index
                                        text: "↓"
                                        variant: "secondary"
                                        implicitWidth: 34
                                        enabled: index < optionsModel.count - 1
                                        onClicked: optionsModel.move(
                                                       index, index + 1, 1)
                                    }

                                    AppButton {
                                        text: "✕"
                                        variant: "danger"
                                        implicitWidth: 40
                                        onClicked: optionsModel.remove(index)
                                    }
                                }
                            }

                            AppButton {
                                objectName: "selectOptionsAddButton"
                                text: backend.tr(backend.language, "➕ Afegeix opció")
                                variant: "secondary"
                                onClicked: {
                                    optionsModel.append({ label: "" })
                                }
                            }
                        }
                    }

                    Label {
                        Layout.fillWidth: true
                        text: backend.tr(backend.language,
                                         "Els canvis s'apliquen al formulari i a la vista completa.")
                        color: Theme.textMuted
                        font.pointSize: 9
                        wrapMode: Text.WordWrap
                    }

                    Label {
                        Layout.fillWidth: true
                        text: dialog.message
                        color: dialog.messageOk ? Theme.success : Theme.danger
                        font.bold: true
                        visible: text !== ""
                        wrapMode: Text.WordWrap
                    }

                    RowLayout {
                        Layout.fillWidth: true
                        spacing: 8

                        AppButton {
                            objectName: "selectOptionsSaveButton"
                            text: backend.tr(backend.language, "💾 Desar opcions")
                            onClicked: dialog.saveOptions()
                        }

                        AppButton {
                            objectName: "selectOptionsResetButton"
                            text: backend.tr(backend.language,
                                             "↺ Restaura valors per defecte")
                            variant: "secondary"
                            onClicked: dialog.resetOptions()
                        }

                        Item {
                            Layout.fillWidth: true
                        }

                        AppButton {
                            text: backend.tr(backend.language, "TANCAR")
                            variant: "secondary"
                            onClicked: dialog.close()
                        }
                    }
                }
            }
        }
    }
}
