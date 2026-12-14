// Game page: game data status and folder, import another .deb, level 2
// records and the menu language.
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

    function recordsAreDefault() {
        var revision = portMenu.recordsRev
        return portMenu.recordsAreDefault()
    }

    function recordLines() {
        var revision = portMenu.recordsRev
        var scores = portMenu.records()
        var lines = []
        for (var i = 0; i < scores.length; ++i)
            lines.push((i + 1) + ". " + scores[i] + " m")
        return lines
    }

    function languageEntries() {
        var revision = i18n.rev
        return i18n.languages()
    }

    function languageNames() {
        var entries = page.languageEntries()
        var names = []
        for (var i = 0; i < entries.length; ++i)
            names.push(entries[i].name)
        return names
    }

    function languageIndex() {
        var entries = page.languageEntries()
        var code = i18n.language
        for (var i = 0; i < entries.length; ++i) {
            if (entries[i].code == code)
                return i
        }
        return 0
    }

    function languageName() {
        var names = page.languageNames()
        var index = page.languageIndex()
        return index >= 0 && index < names.length ? names[index] : i18n.language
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

            SettingHeading { text: i18n.t("game.section_data") + i18n.rev }

            Item {
                width: parent.width
                height: Math.max(56, Math.max(statusLabel.height, statusValue.height)
                                     + 2 * platformStyle.paddingMedium)

                Text {
                    id: statusLabel
                    anchors {
                        left: parent.left
                        leftMargin: platformStyle.paddingLarge
                        verticalCenter: parent.verticalCenter
                    }
                    width: parent.width * 0.35
                    elide: Text.ElideRight
                    font {
                        family: platformStyle.fontFamilyRegular
                        pixelSize: platformStyle.fontSizeSmall
                    }
                    color: platformStyle.colorNormalMid
                    text: i18n.t("game.status") + i18n.rev
                }
                Text {
                    id: statusValue
                    anchors {
                        left: statusLabel.right
                        leftMargin: platformStyle.paddingMedium
                        right: parent.right
                        rightMargin: platformStyle.paddingLarge
                        verticalCenter: parent.verticalCenter
                    }
                    horizontalAlignment: Text.AlignRight
                    elide: Text.ElideRight
                    font {
                        family: platformStyle.fontFamilyRegular
                        pixelSize: platformStyle.fontSizeSmall
                    }
                    color: platformStyle.colorNormalLight
                    text: portMenu.dataOk ? i18n.t("game.data_ok") + i18n.rev
                                          : i18n.t("game.data_missing") + i18n.rev
                }
            }

            Item {
                width: parent.width
                height: Math.max(56, Math.max(folderLabel.height, folderValue.height)
                                     + 2 * platformStyle.paddingMedium)

                Text {
                    id: folderLabel
                    anchors {
                        left: parent.left
                        leftMargin: platformStyle.paddingLarge
                        verticalCenter: parent.verticalCenter
                    }
                    width: parent.width * 0.35
                    elide: Text.ElideRight
                    font {
                        family: platformStyle.fontFamilyRegular
                        pixelSize: platformStyle.fontSizeSmall
                    }
                    color: platformStyle.colorNormalMid
                    text: i18n.t("game.folder") + i18n.rev
                }
                Text {
                    id: folderValue
                    anchors {
                        left: folderLabel.right
                        leftMargin: platformStyle.paddingMedium
                        right: parent.right
                        rightMargin: platformStyle.paddingLarge
                        verticalCenter: parent.verticalCenter
                    }
                    horizontalAlignment: Text.AlignRight
                    elide: Text.ElideMiddle
                    font {
                        family: platformStyle.fontFamilyRegular
                        pixelSize: platformStyle.fontSizeSmall
                    }
                    color: platformStyle.colorNormalLight
                    text: portMenu.dataDir
                }
            }

            Item {
                width: parent.width
                height: importButton.height + 2 * platformStyle.paddingMedium

                Button {
                    id: importButton
                    anchors.centerIn: parent
                    height: Math.max(56, implicitHeight)
                    text: i18n.t("game.import_another") + i18n.rev
                    onClicked: reimportDialog.open()
                }
            }

            SettingHeading { text: i18n.t("game.section_records") + i18n.rev }

            Column {
                id: recordsColumn
                width: parent.width

                Repeater {
                    model: page.recordLines()
                    delegate: Text {
                        x: platformStyle.paddingLarge
                        width: recordsColumn.width - 2 * platformStyle.paddingLarge
                        height: Math.max(40, paintedHeight + 2 * platformStyle.paddingSmall)
                        verticalAlignment: Text.AlignVCenter
                        font {
                            family: platformStyle.fontFamilyRegular
                            pixelSize: platformStyle.fontSizeSmall
                        }
                        color: platformStyle.colorNormalLight
                        text: modelData
                    }
                }
            }

            Item {
                width: parent.width
                height: clearButton.height + 2 * platformStyle.paddingMedium

                Button {
                    id: clearButton
                    anchors.centerIn: parent
                    height: Math.max(56, implicitHeight)
                    text: i18n.t("game.records_clear") + i18n.rev
                    enabled: !page.recordsAreDefault()
                    onClicked: clearRecordsDialog.open()
                }
            }

            SettingHeading { text: i18n.t("game.section_language") + i18n.rev }

            SelectionListItem {
                id: languageItem
                width: parent.width
                height: Math.max(56, implicitHeight)
                title: i18n.t("game.language") + i18n.rev
                subTitle: page.languageName()

                onClicked: {
                    languageDialog.selectedIndex = page.languageIndex()
                    languageDialog.open()
                }
            }
        }
    }

    ScrollDecorator { flickableItem: flick }

    QueryDialog {
        id: reimportDialog
        titleText: i18n.t("game.import_another") + i18n.rev
        message: i18n.t("game.reimport_confirm") + i18n.rev
        acceptButtonText: i18n.t("button.continue") + i18n.rev
        rejectButtonText: i18n.t("button.cancel") + i18n.rev
        onAccepted: portMenu.reimport()
    }

    QueryDialog {
        id: clearRecordsDialog
        titleText: i18n.t("game.records_clear") + i18n.rev
        message: i18n.t("game.records_confirm") + i18n.rev
        acceptButtonText: i18n.t("game.records_clear") + i18n.rev
        rejectButtonText: i18n.t("button.cancel") + i18n.rev
        onAccepted: portMenu.clearRecords()
    }

    SelectionDialog {
        id: languageDialog
        platformInverted: languageItem.platformInverted
        titleText: i18n.t("game.language") + i18n.rev
        model: page.languageNames()
        onAccepted: {
            var entries = i18n.languages()
            if (selectedIndex >= 0 && selectedIndex < entries.length)
                i18n.setLanguage(entries[selectedIndex].code)
        }
    }
}
