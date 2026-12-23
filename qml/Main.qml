import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import "Theme.js" as Theme

ApplicationWindow {
    id: window

    width: 1180
    height: 760
    minimumWidth: 900
    minimumHeight: 600
    visible: true
    title: backend.tr(backend.language, "FORMACIÓ CATÒLICA")
    color: Theme.bg

    property var tableTabs: backend.tableTabs
    property int currentPage: 0
    property int editPageIndex: tableTabs.length + 2

    function pageIndexFor(target) {
        if (target === "new") {
            return 1
        }
        if (target === "edit") {
            return window.editPageIndex
        }
        if (target.indexOf("table:") === 0) {
            var tableId = target.substring(6)
            for (var i = 0; i < window.tableTabs.length; ++i) {
                if (window.tableTabs[i].id === tableId) {
                    return i + 2
                }
            }
        }
        return 0
    }

    function openPage(index) {
        if (index < 0 || index > window.editPageIndex) {
            return
        }
        window.currentPage = index
        if (index >= 2 && index < window.editPageIndex) {
            backend.refreshAll()
        }
    }

    function openEditor(recordId) {
        backend.loadRecord(recordId)
        window.currentPage = window.editPageIndex
    }

    header: Rectangle {
        id: appHeader
        objectName: "appHeader"
        visible: window.currentPage !== 0
        height: visible ? 54 : 0
        color: Theme.primary

        RowLayout {
            anchors.verticalCenter: parent.verticalCenter
            anchors.right: parent.right
            anchors.rightMargin: 16
            spacing: 10

            AppButton {
                objectName: "homeButton"
                visible: window.currentPage !== 0
                text: backend.tr(backend.language, "⌂ INICI")
                onClicked: window.openPage(0)
            }

            AppButton {
                objectName: "headerSettingsButton"
                visible: window.currentPage !== 0
                text: backend.tr(backend.language, "⚙ CONFIGURACIÓ")
                onClicked: settingsDialog.open()
            }
        }
    }

    ColumnLayout {
        anchors.fill: parent
        anchors.margins: 14
        spacing: 10

        StackLayout {
            id: mainStack
            objectName: "mainStack"
            Layout.fillWidth: true
            Layout.fillHeight: true
            currentIndex: window.currentPage

            HomePage {
                objectName: "homePage"
                onPageRequested: function (target) {
                    window.openPage(window.pageIndexFor(target))
                }
                onSettingsRequested: settingsDialog.open()
            }

            NewRecordPage {
                objectName: "newPage"
            }

            Repeater {
                model: window.tableTabs

                delegate: DataTablePage {
                    objectName: "tablePage_" + modelData.id
                    tableId: modelData.id
                    tableModel: modelData.model
                    onEditRequested: function (recordId) {
                        window.openEditor(recordId)
                    }
                }
            }

            EditRecordPage {
                objectName: "editPage"
            }
        }
    }

    SettingsDialog {
        id: settingsDialog
        onSelectOptionsRequested: selectOptionsDialog.open()
        onAboutRequested: aboutDialog.open()
    }

    SelectOptionsDialog {
        id: selectOptionsDialog
    }

    AboutDialog {
        id: aboutDialog
    }
}
