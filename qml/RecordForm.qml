import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import "Theme.js" as Theme

ScrollView {
    id: root

    property var sections: []
    property var initialValues: ({})
    property var currentValues: ({})
    property int revision: 0

    contentWidth: availableWidth
    ScrollBar.horizontal.policy: ScrollBar.AlwaysOff
    clip: true

    function setValue(fieldId, value) {
        var values = {}
        for (var key in currentValues) {
            values[key] = currentValues[key]
        }
        values[fieldId] = value
        currentValues = values
    }

    function load(values) {
        var copy = {}
        if (values) {
            for (var key in values) {
                if (values[key] !== null && values[key] !== undefined) {
                    copy[key] = String(values[key])
                }
            }
        }
        currentValues = copy
        initialValues = copy
        revision += 1
    }

    function clear() {
        load({})
    }

    function getValues() {
        var copy = {}
        for (var key in currentValues) {
            copy[key] = currentValues[key]
        }
        return copy
    }

    Component.onCompleted: load({})

    ColumnLayout {
        width: root.availableWidth
        spacing: 16

        Repeater {
            model: root.sections
            delegate: Rectangle {
                id: card

                required property var modelData

                Layout.fillWidth: true
                color: "white"
                radius: 10
                clip: true
                implicitHeight: cardContent.implicitHeight

                ColumnLayout {
                    id: cardContent
                    anchors.left: parent.left
                    anchors.right: parent.right
                    spacing: 0

                    Rectangle {
                        Layout.fillWidth: true
                        Layout.preferredHeight: 34
                        color: card.modelData.color

                        Text {
                            anchors.fill: parent
                            anchors.leftMargin: 12
                            text: card.modelData.title
                            color: "white"
                            font.bold: true
                            font.pointSize: 11
                            verticalAlignment: Text.AlignVCenter
                            elide: Text.ElideRight
                        }
                    }

                    GridLayout {
                        Layout.fillWidth: true
                        Layout.margins: 16
                        columns: card.modelData.fields.length >= 9 ? 3 : 2
                        columnSpacing: 12
                        rowSpacing: 10

                        Repeater {
                            model: card.modelData.fields
                            delegate: FormField {
                                required property var modelData

                                Layout.fillWidth: true
                                fieldData: modelData
                                revision: root.revision
                                initialValue: root.initialValues[modelData.id] !== undefined
                                              ? String(root.initialValues[modelData.id])
                                              : ""
                                onValueEdited: function(fieldId, value) {
                                    root.setValue(fieldId, value)
                                }
                            }
                        }
                    }
                }
            }
        }

        Item {
            Layout.fillWidth: true
            Layout.preferredHeight: 4
        }
    }
}
