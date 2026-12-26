import QtQuick
import QtQuick.Controls
import "Theme.js" as Theme

ComboBox {
    id: control

    implicitHeight: 34
    font.pointSize: 10
    leftPadding: 8
    rightPadding: 28
    spacing: 6

    contentItem: Text {
        leftPadding: 8
        rightPadding: 4
        text: control.displayText
        font: control.font
        color: control.enabled ? Theme.textDark : "#8a8f98"
        verticalAlignment: Text.AlignVCenter
        elide: Text.ElideRight
    }

    background: Rectangle {
        radius: 6
        color: "#fafafa"
        border.width: 1
        border.color: control.activeFocus || control.popup.visible ? Theme.primary : Theme.border
    }

    delegate: ItemDelegate {
        id: item

        required property int index
        required property var modelData

        width: control.width
        height: 32
        highlighted: control.highlightedIndex === index

        contentItem: Text {
            leftPadding: 8
            text: control.textRole && item.modelData !== null && item.modelData !== undefined
                  ? (Array.isArray(control.model) ? item.modelData[control.textRole] : item.modelData[control.textRole])
                  : item.modelData
            font: control.font
            color: Theme.textDark
            verticalAlignment: Text.AlignVCenter
            elide: Text.ElideRight
        }

        background: Rectangle {
            color: item.highlighted ? Theme.selection : "white"
        }
    }

    popup: Popup {
        y: control.height + 2
        width: control.width
        implicitHeight: contentItem.implicitHeight + 2
        padding: 1
        closePolicy: Popup.CloseOnEscape | Popup.CloseOnPressOutsideParent

        contentItem: ListView {
            clip: true
            implicitHeight: contentHeight
            model: control.popup.visible ? control.delegateModel : null
            currentIndex: control.highlightedIndex
            ScrollIndicator.vertical: ScrollIndicator { }
        }

        background: Rectangle {
            radius: 6
            color: "white"
            border.width: 1
            border.color: Theme.border
        }
    }
}
