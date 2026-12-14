// About page: title and version, community links, the original game and the
// libraries in the Symbian build.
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

    property variant libraries: [
        "KA3D (Jani Kajala) - GPL v2",
        "zlib - zlib",
        "dr_wav, dr_mp3 (dr_libs) - MIT-0",
        "stb_image - MIT",
        "PVRTC decompressor (Imagination Technologies) - MIT",
        "Qt 4.7 - LGPL v2.1",
        "QtMobility 1.2 - LGPL v2.1",
        "Qt Quick Components for Symbian 1.1 - BSD"
    ]

    Flickable {
        id: flick
        anchors.fill: parent
        contentWidth: width
        contentHeight: column.height
        clip: true

        Column {
            id: column
            width: flick.width

            Item {
                width: parent.width
                height: header.height + 2 * platformStyle.paddingLarge

                Column {
                    id: header
                    anchors {
                        left: parent.left
                        right: parent.right
                        top: parent.top
                        topMargin: platformStyle.paddingLarge
                        leftMargin: platformStyle.paddingLarge
                        rightMargin: platformStyle.paddingLarge
                    }
                    spacing: platformStyle.paddingSmall

                    Text {
                        width: parent.width
                        horizontalAlignment: Text.AlignHCenter
                        font {
                            family: platformStyle.fontFamilyRegular
                            pixelSize: platformStyle.fontSizeLarge
                            bold: true
                        }
                        color: platformStyle.colorNormalLight
                        text: "Redbound"
                    }
                    Text {
                        width: parent.width
                        horizontalAlignment: Text.AlignHCenter
                        font {
                            family: platformStyle.fontFamilyRegular
                            pixelSize: platformStyle.fontSizeSmall
                        }
                        color: platformStyle.colorNormalMid
                        text: i18n.tf("about.version", portMenu.version) + i18n.rev
                    }
                    Text {
                        width: parent.width
                        horizontalAlignment: Text.AlignHCenter
                        wrapMode: Text.WordWrap
                        font {
                            family: platformStyle.fontFamilyRegular
                            pixelSize: platformStyle.fontSizeSmall
                        }
                        color: platformStyle.colorNormalMid
                        text: i18n.t("about.by") + i18n.rev
                    }
                }
            }

            SettingHeading { text: i18n.t("about.section_community") + i18n.rev }

            ListItem {
                width: parent.width
                height: Math.max(56, implicitHeight)
                ListItemText {
                    anchors.fill: parent.paddingItem
                    role: "Title"
                    elide: Text.ElideRight
                    text: "Discord"
                }
                onClicked: portMenu.openUrl("https://discord.gg/WXe65ENvwq")
            }
            ListItem {
                width: parent.width
                height: Math.max(56, implicitHeight)
                ListItemText {
                    anchors.fill: parent.paddingItem
                    role: "Title"
                    elide: Text.ElideRight
                    text: "GitHub"
                }
                onClicked: portMenu.openUrl("https://github.com/alox-dev/redbound")
            }
            ListItem {
                width: parent.width
                height: Math.max(56, implicitHeight)
                ListItemText {
                    anchors.fill: parent.paddingItem
                    role: "Title"
                    elide: Text.ElideRight
                    text: "YouTube"
                }
                onClicked: portMenu.openUrl("https://www.youtube.com/@aloxdev")
            }
            ListItem {
                width: parent.width
                height: Math.max(56, implicitHeight)
                ListItemText {
                    anchors.fill: parent.paddingItem
                    role: "Title"
                    elide: Text.ElideRight
                    text: "Ko-fi"
                }
                onClicked: portMenu.openUrl("https://ko-fi.com/aloxdev")
            }

            SettingHeading { text: i18n.t("about.section_original") + i18n.rev }

            SettingNote { text: i18n.t("about.original") + i18n.rev }
            SettingNote { text: i18n.t("about.not_affiliated") + i18n.rev }

            SettingHeading { text: i18n.t("about.libraries") + i18n.rev }

            Column {
                id: librariesColumn
                width: parent.width
                spacing: platformStyle.paddingSmall

                Repeater {
                    model: page.libraries
                    delegate: Text {
                        x: platformStyle.paddingLarge
                        width: librariesColumn.width - 2 * platformStyle.paddingLarge
                        wrapMode: Text.WordWrap
                        font {
                            family: platformStyle.fontFamilyRegular
                            pixelSize: platformStyle.fontSizeSmall
                        }
                        color: platformStyle.colorNormalMid
                        text: modelData
                    }
                }
            }

            Item {
                width: parent.width
                height: licenseText.height + 2 * platformStyle.paddingLarge

                Text {
                    id: licenseText
                    anchors.centerIn: parent
                    font {
                        family: platformStyle.fontFamilyRegular
                        pixelSize: platformStyle.fontSizeSmall
                    }
                    color: platformStyle.colorNormalLink
                    text: i18n.t("about.license") + i18n.rev
                }
            }
        }
    }

    ScrollDecorator { flickableItem: flick }
}
