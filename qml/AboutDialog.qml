import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import "Theme.js" as Theme

/* Informació del programa, tecnologies utilitzades i condicions d'ús. */
Dialog {
    id: dialog

    readonly property int currentYear: new Date().getFullYear()

    objectName: "aboutDialog"
    title: backend.tr(backend.language, "ACERCA DE")
    modal: true
    width: Math.min(760, (Overlay.overlay ? Overlay.overlay.width : 1000) - 40)
    height: Math.min(680, (Overlay.overlay ? Overlay.overlay.height : 800) - 40)
    anchors.centerIn: Overlay.overlay
    closePolicy: Popup.CloseOnEscape
    standardButtons: Dialog.NoButton

    contentItem: Item {
        ScrollView {
            id: aboutScroll
            anchors.fill: parent
            anchors.margins: 16
            contentWidth: availableWidth
            ScrollBar.horizontal.policy: ScrollBar.AlwaysOff
            clip: true

            ColumnLayout {
                width: aboutScroll.availableWidth
                spacing: 14

            // ---------- Presentació ----------
            Rectangle {
                Layout.fillWidth: true
                implicitHeight: heroLayout.implicitHeight + 32
                radius: 16
                color: Theme.card
                border.width: 1
                border.color: Theme.border

                RowLayout {
                    id: heroLayout
                    anchors.fill: parent
                    anchors.margins: 16
                    spacing: 16

                    Rectangle {
                        Layout.preferredWidth: 72
                        Layout.preferredHeight: 72
                        Layout.alignment: Qt.AlignVCenter
                        radius: 36
                        color: Theme.primary

                        Text {
                            anchors.centerIn: parent
                            text: "⛪"
                            color: "white"
                            font.pointSize: 30
                        }
                    }

                    ColumnLayout {
                        Layout.fillWidth: true
                        spacing: 3

                        Text {
                            Layout.fillWidth: true
                            text: backend.tr(backend.language, "FORMACIÓ CATÒLICA")
                            color: Theme.primary
                            font.pointSize: 17
                            font.bold: true
                            font.letterSpacing: 0.8
                        }

                        Text {
                            Layout.fillWidth: true
                            text: backend.tr(backend.language, "Versió %1 · © %2 %3")
                                      .arg(backend.version)
                                      .arg(dialog.currentYear)
                                      .arg(backend.developer)
                            color: Theme.textMuted
                            font.pointSize: 10
                            wrapMode: Text.WordWrap
                        }

                        Text {
                            Layout.fillWidth: true
                            Layout.topMargin: 6
                            text: backend.tr(backend.language,
                                             "Aplicació d'escriptori per a la gestió de les dades de catequesi d'una parròquia.")
                            color: Theme.textDark
                            font.pointSize: 11
                            lineHeight: 1.2
                            wrapMode: Text.WordWrap
                        }
                    }
                }
            }

            // ---------- Tecnologia ----------
            Rectangle {
                Layout.fillWidth: true
                implicitHeight: technologyLayout.implicitHeight + 28
                radius: 12
                color: Theme.card
                border.width: 1
                border.color: Theme.border

                ColumnLayout {
                    id: technologyLayout
                    anchors.fill: parent
                    anchors.margins: 14
                    spacing: 9

                    Text {
                        Layout.fillWidth: true
                        text: backend.tr(backend.language, "TECNOLOGIA")
                        color: Theme.textMuted
                        font.pointSize: 10
                        font.bold: true
                        font.letterSpacing: 0.8
                    }

                    Text {
                        Layout.fillWidth: true
                        text: backend.tr(backend.language,
                                         "La interfície es construeix amb QML sobre Qt Quick i la lògica amb C++ i el framework Qt.")
                        color: Theme.textDark
                        font.pointSize: 11
                        lineHeight: 1.2
                        wrapMode: Text.WordWrap
                    }

                    RowLayout {
                        Layout.fillWidth: true
                        spacing: 8

                        Repeater {
                            model: [
                                "C++17",
                                "Qt " + backend.qtVersion,
                                "QML · Qt Quick"
                            ]

                            delegate: Rectangle {
                                id: technologyChip
                                required property string modelData

                                Layout.alignment: Qt.AlignVCenter
                                implicitWidth: technologyChipLabel.implicitWidth + 20
                                implicitHeight: 26
                                radius: 13
                                color: Theme.selection
                                border.width: 1
                                border.color: Theme.primary

                                Text {
                                    id: technologyChipLabel
                                    anchors.centerIn: parent
                                    text: technologyChip.modelData
                                    color: Theme.primaryDark
                                    font.pointSize: 9
                                    font.bold: true
                                }
                            }
                        }
                    }

                    Text {
                        Layout.fillWidth: true
                        textFormat: Text.RichText
                        linkColor: Theme.primary
                        text: "<a href=\"https://www.qt.io/\">"
                              + backend.tr(backend.language, "Lloc web de Qt")
                              + "</a> · <a href=\"https://doc.qt.io/qt-6/qmlapplications.html\">"
                              + backend.tr(backend.language, "Documentació de QML")
                              + "</a>"
                        color: Theme.textMuted
                        font.pointSize: 10
                        wrapMode: Text.WordWrap
                        onLinkActivated: function (link) {
                            Qt.openUrlExternally(link)
                        }
                    }

                    Text {
                        Layout.fillWidth: true
                        text: backend.tr(backend.language,
                                         "Qt és una marca de The Qt Company Ltd. Aquest programa és independent i no està afiliat a The Qt Company.")
                        color: Theme.textMuted
                        font.pointSize: 9
                        wrapMode: Text.WordWrap
                    }
                }
            }

            // ---------- Desenvolupador ----------
            Rectangle {
                Layout.fillWidth: true
                implicitHeight: developerLayout.implicitHeight + 28
                radius: 12
                color: Theme.card
                border.width: 1
                border.color: Theme.border

                ColumnLayout {
                    id: developerLayout
                    anchors.fill: parent
                    anchors.margins: 14
                    spacing: 6

                    Text {
                        Layout.fillWidth: true
                        text: backend.tr(backend.language, "DESENVOLUPADOR")
                        color: Theme.textMuted
                        font.pointSize: 10
                        font.bold: true
                        font.letterSpacing: 0.8
                    }

                    Text {
                        Layout.fillWidth: true
                        text: backend.developer
                        color: Theme.textDark
                        font.pointSize: 13
                        font.bold: true
                    }

                    Text {
                        Layout.fillWidth: true
                        textFormat: Text.RichText
                        linkColor: Theme.primary
                        text: backend.tr(backend.language, "Contacte:")
                              + " <a href=\"mailto:" + backend.developerEmail + "\">"
                              + backend.developerEmail + "</a>"
                        color: Theme.textMuted
                        font.pointSize: 10
                        wrapMode: Text.WordWrap
                        onLinkActivated: function (link) {
                            Qt.openUrlExternally(link)
                        }
                    }
                }
            }

            // ---------- Avís ----------
            Rectangle {
                Layout.fillWidth: true
                implicitHeight: noticeLayout.implicitHeight + 28
                radius: 12
                color: "#fff7e6"
                border.width: 1
                border.color: Theme.warning

                RowLayout {
                    id: noticeLayout
                    anchors.fill: parent
                    anchors.margins: 14
                    spacing: 12

                    Text {
                        text: "⚠"
                        color: Theme.warningDark
                        font.pointSize: 20
                        Layout.alignment: Qt.AlignTop
                    }

                    ColumnLayout {
                        Layout.fillWidth: true
                        spacing: 5

                        Text {
                            Layout.fillWidth: true
                            text: backend.tr(backend.language,
                                             "PROGRAMA GRATUÏT · SENSE GARANTIA")
                            color: Theme.warningDark
                            font.pointSize: 10
                            font.bold: true
                            font.letterSpacing: 0.6
                        }

                        Text {
                            Layout.fillWidth: true
                            text: backend.tr(backend.language,
                                             "El programa s'ofereix tal com és, sense garantia de cap tipus. L'autor no es fa responsable de fallades, pèrdues de dades o danys derivats del seu ús. L'ús del programa és responsabilitat exclusiva de l'usuari.")
                            color: Theme.textDark
                            font.pointSize: 10
                            lineHeight: 1.25
                            wrapMode: Text.WordWrap
                        }
                    }
                }
            }

            // ---------- Ubicació de les dades ----------
            Rectangle {
                Layout.fillWidth: true
                Layout.preferredHeight: 1
                color: Theme.border
            }

            Text {
                Layout.fillWidth: true
                text: backend.tr(backend.language, "Dades desades a: %1")
                          .arg(backend.databasePath)
                color: Theme.textMuted
                font.pointSize: 9
                wrapMode: Text.WrapAnywhere
            }

            RowLayout {
                Layout.fillWidth: true
                spacing: 10

                Text {
                    Layout.fillWidth: true
                    text: backend.tr(backend.language,
                                     "Programa gratuït · Sense garantia · Ús sota la teva responsabilitat")
                    color: Theme.textMuted
                    font.pointSize: 8
                    wrapMode: Text.WordWrap
                }

                AppButton {
                    objectName: "aboutCloseButton"
                    text: backend.tr(backend.language, "TANCAR")
                    onClicked: dialog.close()
                }
            }

            Item {
                Layout.fillWidth: true
                Layout.preferredHeight: 2
            }
            }
        }
    }
}
