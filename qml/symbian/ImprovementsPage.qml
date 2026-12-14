// Improvements page: port-specific gameplay options.
import QtQuick 1.1
import com.nokia.symbian 1.1

Page {
    id: page
    orientationLock: PageOrientation.LockLandscape

    tools: ToolBarLayout {
        ToolButton {
            iconSource: "toolbar-back"
            onClicked: page.pageStack.pop()
        }
    }

    Flickable {
        id: flick
        anchors.fill: parent
        contentWidth: width
        contentHeight: column.height
        clip: true

        Column {
            id: column
            width: flick.width

            SettingHeading { text: i18n.t("improvements.section") + i18n.rev }

            SettingSwitch {
                key: "improvements.visible_sections"
                label: i18n.t("improvements.visible_sections") + i18n.rev
            }
            SettingNote { text: i18n.t("graphics.next_level") + i18n.rev }
        }
    }

    ScrollDecorator { flickableItem: flick }
}
