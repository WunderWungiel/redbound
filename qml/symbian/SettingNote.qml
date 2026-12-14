// A wrapped note between the rows of a settings page.
import QtQuick 1.1
import com.nokia.symbian 1.1

Item {
    id: root

    property alias text: label.text

    width: parent ? parent.width : screen.width
    height: label.height + 2 * platformStyle.paddingMedium

    Text {
        id: label
        anchors {
            left: parent.left
            right: parent.right
            verticalCenter: parent.verticalCenter
            leftMargin: platformStyle.paddingLarge
            rightMargin: platformStyle.paddingLarge
        }
        wrapMode: Text.WordWrap
        font {
            family: platformStyle.fontFamilyRegular
            pixelSize: platformStyle.fontSizeSmall
        }
        color: platformStyle.colorNormalMid
    }
}
