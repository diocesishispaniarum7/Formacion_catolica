import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import "Theme.js" as Theme

ColumnLayout {
    id: root

    property var fieldData: null
    property string initialValue: ""
    property int revision: 0

    signal valueEdited(string fieldId, string value)

    spacing: 3

    Label {
        Layout.fillWidth: true
        text: root.fieldData ? String(root.fieldData.label).toUpperCase() : ""
        color: Theme.textMuted
        font.pointSize: 8
        font.bold: true
        elide: Text.ElideRight
    }

    AppTextField {
        id: textInput
        Layout.fillWidth: true
        visible: root.fieldData !== null && root.fieldData.type !== "select"
        text: root.initialValue
        onTextEdited: root.valueEdited(root.fieldData.id, text)
    }

    AppComboBox {
        id: comboBox
        Layout.fillWidth: true
        visible: root.fieldData !== null && root.fieldData.type === "select"
        model: root.fieldData ? root.fieldData.options : []
        textRole: "label"
        valueRole: "value"
        onActivated: root.valueEdited(root.fieldData.id, currentValue)
    }

    function syncFromInitial() {
        if (!root.fieldData) {
            return
        }
        if (root.fieldData.type === "select") {
            var options = root.fieldData.options || []
            var index = 0
            for (var i = 0; i < options.length; i++) {
                if (String(options[i].value) === String(root.initialValue)) {
                    index = i
                    break
                }
            }
            comboBox.currentIndex = index
        } else {
            textInput.text = root.initialValue
        }
    }

    onInitialValueChanged: syncFromInitial()
    onRevisionChanged: syncFromInitial()
    onFieldDataChanged: syncFromInitial()
    Component.onCompleted: syncFromInitial()
}
