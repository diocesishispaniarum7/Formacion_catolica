import QtQuick
import QtQuick.Controls
import "Theme.js" as Theme

TextField {
    id: control

    implicitHeight: 34
    leftPadding: 8
    rightPadding: 8
    selectByMouse: true
    color: Theme.textDark
    placeholderTextColor: "#9aa0aa"
    font.pointSize: 10

    background: Rectangle {
        radius: 6
        color: "#fafafa"
        border.width: 1
        border.color: control.activeFocus ? Theme.primary : Theme.border
    }
}
