// Section title on a settings page: accent-coloured text with extra space
// above it and a thin rule below.
import QtQuick 1.1
import com.nokia.symbian 1.1

Item {
    id: root

    property alias text: label.text

    width: parent ? parent.width : screen.width
    height: label.y + label.height + platformStyle.paddingMedium

    Text {
        id: label
        anchors {
            left: parent.left
            right: parent.right
            leftMargin: platformStyle.paddingLarge
            rightMargin: platformStyle.paddingLarge
        }
        y: 2 * platformStyle.paddingLarge
        elide: Text.ElideRight
        font {
            family: platformStyle.fontFamilyRegular
            pixelSize: platformStyle.fontSizeMedium
            bold: true
        }
        color: platformStyle.colorNormalLink
    }

    Rectangle {
        anchors {
            left: parent.left
            right: parent.right
            bottom: parent.bottom
        }
        height: 1
        color: label.color
        opacity: 0.6
    }
}
