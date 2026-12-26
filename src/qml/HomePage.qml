import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import "Theme.js" as Theme

Item {
    id: page

    signal pageRequested(string target)
    signal settingsRequested()

    readonly property int menuCount: menuItems.length

    property var menuItems: [
        { label: "FORMULARI INSCRIPCIÓ DE DADES", target: "new" },
        { label: "BASE DE DADES COMPLETA", target: "table:completa" },
        { label: "DADES PERSONALS", target: "table:personals" },
        { label: "DADES FAMILIARS", target: "table:familiars" },
        { label: "DADES ESCOLARS", target: "table:escolars" },
        { label: "DADES PARROQUIALS", target: "table:parroquials" },
        { label: "INSCRIPCIÓ A LA CATEQUESI", target: "table:catequesi" },
        { label: "ACTUALITZACIÓ DE DADES", target: "edit" }
    ]

    ScrollView {
        anchors.fill: parent
        contentWidth: availableWidth
        ScrollBar.horizontal.policy: ScrollBar.AlwaysOff
        clip: true

        ColumnLayout {
            width: Math.min(760, Math.max(320, page.width - 48))
            anchors.horizontalCenter: parent.horizontalCenter
            spacing: 12

            Item {
                Layout.fillWidth: true
                Layout.preferredHeight: 18
            }

            RowLayout {
                Layout.fillWidth: true
                Layout.bottomMargin: 8
                spacing: 14

                ColumnLayout {
                    Layout.fillWidth: true
                    spacing: 4

                    Text {
                        objectName: "homeTitle"
                        Layout.fillWidth: true
                        text: backend.tr(backend.language, "FORMACIÓ CATÒLICA")
                        color: Theme.primary
                        font.pointSize: 22
                        font.bold: true
                        horizontalAlignment: Text.AlignHCenter
                        wrapMode: Text.WordWrap
                    }

                    Text {
                        objectName: "homeSubtitle"
                        Layout.fillWidth: true
                        text: backend.tr(backend.language, "VISTES DEL PROGRAMA")
                        color: Theme.textMuted
                        font.pointSize: 12
                        font.bold: true
                        font.letterSpacing: 1.2
                        horizontalAlignment: Text.AlignHCenter
                    }

                    Text {
                        Layout.fillWidth: true
                        text: backend.tr(backend.language, "Selecciona una vista per obrir-la.")
                        color: Theme.textMuted
                        font.pointSize: 10
                        horizontalAlignment: Text.AlignHCenter
                    }
                }

                Image {
                    objectName: "homeJesusImage"
                    Layout.alignment: Qt.AlignVCenter
                    Layout.preferredWidth: 104
                    Layout.preferredHeight: 104
                    source: "qrc:/assets/cabeza_jesus.png"
                    fillMode: Image.PreserveAspectFit
                    smooth: true
                    mipmap: true
                }
            }

            Repeater {
                model: page.menuItems

                delegate: AppButton {
                    id: menuButton

                    required property int index
                    required property var modelData

                    objectName: "homeMenuButton_" + index
                    Layout.fillWidth: true
                    Layout.preferredHeight: 46
                    text: backend.tr(backend.language, modelData.label)
                    font.pointSize: 11
                    onClicked: page.pageRequested(modelData.target)
                }
            }

            Image {
                objectName: "homeSpiritImage"
                Layout.fillWidth: true
                Layout.topMargin: 4
                Layout.preferredHeight: 200
                source: "qrc:/assets/espiritu_santo.png"
                fillMode: Image.PreserveAspectFit
                smooth: true
                mipmap: true
            }

            Item {
                Layout.fillWidth: true
                Layout.preferredHeight: 10
            }

            AppButton {
                objectName: "settingsButton"
                Layout.alignment: Qt.AlignHCenter
                text: backend.tr(backend.language, "⚙ CONFIGURACIÓ")
                variant: "secondary"
                onClicked: page.settingsRequested()
            }

            Text {
                Layout.fillWidth: true
                Layout.topMargin: 4
                text: backend.tr(backend.language, "Versió 1.0")
                color: Theme.textMuted
                font.pointSize: 8
                horizontalAlignment: Text.AlignHCenter
            }

            Item {
                Layout.fillWidth: true
                Layout.preferredHeight: 24
            }
        }
    }
}
