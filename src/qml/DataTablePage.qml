import QtQuick
import QtQuick.Controls
import QtQuick.Dialogs
import QtQuick.Layouts
import "Theme.js" as Theme

Item {
    id: page

    property string tableId: ""
    property var tableModel: null
    property var columns: tableModel ? tableModel.columns : []
    property var filters: tableModel ? tableModel.filters : []
    property int selectedRecordId: -1
    property string message: ""
    property bool messageOk: true

    signal editRequested(int recordId)

    function showMessage(text, ok) {
        message = text
        messageOk = ok
        messageTimer.restart()
    }

    Timer {
        id: messageTimer
        interval: 5000
        onTriggered: page.message = ""
    }

    FileDialog {
        id: importDialog
        title: backend.tr(backend.language,
                          "Selecciona un fitxer Excel per importar")
        fileMode: FileDialog.OpenFile
        nameFilters: [ backend.tr(backend.language, "Fitxers Excel (*.xlsx)") ]
        onAccepted: {
            var result = backend.importTable(page.tableId, selectedFile)
            page.showMessage(result.message, result.ok)
        }
    }

    FileDialog {
        id: exportDialog
        title: backend.tr(backend.language,
                          "Selecciona on desar el fitxer Excel")
        fileMode: FileDialog.SaveFile
        defaultSuffix: "xlsx"
        nameFilters: [ backend.tr(backend.language, "Fitxers Excel (*.xlsx)") ]
        onAccepted: {
            var result = backend.exportTable(page.tableId, selectedFile)
            page.showMessage(result.message, result.ok)
        }
    }

    function totalWidth() {
        var total = 0
        for (var i = 0; i < columns.length; i++) {
            total += columns[i].width
        }
        return total
    }

    function columnWidth(columnIndex) {
        if (columns.length === 0) {
            return 0
        }
        if (columnIndex !== columns.length - 1) {
            return columns[columnIndex].width
        }
        var others = 0
        for (var i = 0; i < columns.length - 1; i++) {
            others += columns[i].width
        }
        var contentWidth = Math.max(hFlick.width - 16, totalWidth())
        return Math.max(columns[columnIndex].width, contentWidth - others)
    }

    ColumnLayout {
        anchors.fill: parent
        spacing: 10

        // ---------- Barra de cerca i filtres ----------
        Rectangle {
            Layout.fillWidth: true
            color: "white"
            radius: 8
            implicitHeight: toolbar.implicitHeight + 20

            RowLayout {
                id: toolbar
                anchors.fill: parent
                anchors.margins: 10
                spacing: 8

                AppTextField {
                    id: searchField
                    objectName: "searchField"
                    Layout.preferredWidth: 260
                    placeholderText: backend.tr(backend.language,
                                                 "Cercar per nom, cognoms o codi…")
                    onTextChanged: {
                        if (page.tableModel) {
                            page.tableModel.setSearch(text)
                        }
                    }
                }

                AppButton {
                    text: backend.tr(backend.language, "🔍 Cercar")
                    onClicked: {
                        if (page.tableModel) {
                            page.tableModel.setSearch(searchField.text)
                        }
                    }
                }

                Repeater {
                    model: page.filters

                    delegate: AppComboBox {
                        id: filterCombo

                        required property var modelData

                        Layout.preferredWidth: 175
                        model: modelData.values
                        textRole: "label"
                        valueRole: "value"
                        onActivated: {
                            if (page.tableModel) {
                                page.tableModel.setFilter(modelData.field, currentValue)
                            }
                        }
                    }
                }

                Item {
                    Layout.fillWidth: true
                }

                Label {
                    property int recordCount: page.tableModel ? page.tableModel.count : 0
                    text: recordCount + " "
                          + backend.tr(backend.language,
                                       recordCount === 1 ? "registre" : "registres")
                    color: Theme.textMuted
                    font.pointSize: 9
                }
            }
        }

        // ---------- Taula ----------
        Rectangle {
            Layout.fillWidth: true
            Layout.fillHeight: true
            color: "white"
            radius: 10
            clip: true

            Flickable {
                id: hFlick
                anchors.fill: parent
                anchors.margins: 8
                contentWidth: Math.max(page.totalWidth(), width)
                contentHeight: height
                clip: true
                boundsBehavior: Flickable.StopAtBounds
                ScrollBar.horizontal: ScrollBar { }

                Column {
                    width: hFlick.contentWidth

                    // Capçalera
                    Rectangle {
                        width: hFlick.contentWidth
                        height: 34
                        color: Theme.primary

                        Row {
                            Repeater {
                                model: page.columns

                                delegate: Text {
                                    height: 34
                                    width: page.columnWidth(index)
                                    leftPadding: 8
                                    rightPadding: 8
                                    text: modelData.header
                                    color: "white"
                                    font.bold: true
                                    font.pointSize: 9
                                    verticalAlignment: Text.AlignVCenter
                                    elide: Text.ElideRight
                                }
                            }
                        }
                    }

                    // Files
                    ListView {
                        id: tableList
                        objectName: "tableList"
                        width: hFlick.contentWidth
                        height: hFlick.height - 34
                        model: page.tableModel
                        clip: true
                        boundsBehavior: Flickable.StopAtBounds
                        ScrollBar.vertical: ScrollBar { }

                        delegate: Rectangle {
                            id: rowDelegate

                            required property int index
                            required property int recordId
                            required property var rowData

                            width: hFlick.contentWidth
                            height: 32
                            color: tableList.currentIndex === index
                                   ? Theme.selection
                                   : rowMouse.containsMouse
                                     ? "#eef2fb"
                                     : (index % 2 === 0 ? "white" : "#fafbfd")

                            Row {
                                Repeater {
                                    model: page.columns

                                    delegate: Text {
                                        height: rowDelegate.height
                                        width: page.columnWidth(index)
                                        leftPadding: 8
                                        rightPadding: 8
                                        text: rowDelegate.rowData["c" + index] !== undefined
                                              ? rowDelegate.rowData["c" + index]
                                              : ""
                                        color: Theme.textDark
                                        font.pointSize: 9
                                        verticalAlignment: Text.AlignVCenter
                                        elide: Text.ElideRight
                                    }
                                }
                            }

                            MouseArea {
                                id: rowMouse
                                anchors.fill: parent
                                hoverEnabled: true
                                onClicked: {
                                    tableList.currentIndex = rowDelegate.index
                                    page.selectedRecordId = rowDelegate.recordId
                                }
                                onDoubleClicked: {
                                    page.editRequested(rowDelegate.recordId)
                                }
                            }
                        }
                    }
                }
            }

            Label {
                anchors.centerIn: parent
                visible: !page.tableModel || page.tableModel.count === 0
                text: backend.tr(backend.language, "Cap registre")
                color: Theme.textMuted
            }
        }

        Label {
            Layout.fillWidth: true
            text: page.message
            color: page.messageOk ? Theme.success : Theme.danger
            font.bold: true
            visible: text !== ""
            wrapMode: Text.WordWrap
        }

        // ---------- Accions ----------
        RowLayout {
            Layout.fillWidth: true
            spacing: 10

            AppButton {
                text: backend.tr(backend.language, "✏️ Editar seleccionat")
                variant: "warning"
                enabled: page.selectedRecordId > 0
                onClicked: page.editRequested(page.selectedRecordId)
            }

            Label {
                text: backend.tr(backend.language,
                                 "(doble clic sobre una fila també obre l'edició)")
                color: Theme.textMuted
                font.pointSize: 9
            }

            Item {
                Layout.fillWidth: true
            }

            AppButton {
                objectName: "importExcelButton"
                text: backend.tr(backend.language, "📥 Importar Excel")
                variant: "secondary"
                onClicked: importDialog.open()
            }

            AppButton {
                objectName: "exportExcelButton"
                text: backend.tr(backend.language, "📤 Exportar Excel")
                variant: "secondary"
                onClicked: exportDialog.open()
            }
        }
    }

    Connections {
        target: page.tableModel

        function onCountChanged() {
            page.selectedRecordId = -1
            tableList.currentIndex = -1
        }
    }
}
