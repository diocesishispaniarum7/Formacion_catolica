import QtQuick
import QtQuick.Controls
import "Theme.js" as Theme

Button {
    id: control

    property string variant: "primary"
    property color baseColor: variant === "warning" ? Theme.warning
                              : variant === "danger" ? Theme.danger
                              : variant === "secondary" ? "#e0e0e0"
                              : Theme.primary
    property color hoverColor: variant === "warning" ? Theme.warningDark
                               : variant === "danger" ? Theme.dangerDark
                               : variant === "secondary" ? "#cccccc"
                               : Theme.primaryDark
    property color labelColor: variant === "secondary" ? "#333333" : "white"

    implicitHeight: 34
    leftPadding: 14
    rightPadding: 14
    font.bold: true
    font.pointSize: 10

    contentItem: Text {
        text: control.text
        font: control.font
        color: control.enabled ? control.labelColor : "#8a8f98"
        horizontalAlignment: Text.AlignHCenter
        verticalAlignment: Text.AlignVCenter
        elide: Text.ElideRight
    }

    background: Rectangle {
        radius: 6
        color: !control.enabled
               ? "#d5d8dd"
               : control.down
                 ? Qt.darker(control.baseColor, 1.15)
                 : control.hovered
                   ? control.hoverColor
                   : control.baseColor
    }
}
