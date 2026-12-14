// Import screen: lists the .deb packages found on the phone, imports the
// selected one with progress, and lets the user pick a file, search again or
// change the language before any game data exists. Shown in the port menu's
// QDeclarativeView through PortMenuHost::execImport().
import QtQuick 1.1
import com.nokia.symbian 1.1

PageStackWindow {
    id: window
    showStatusBar: false
    showToolBar: true

    initialPage: Page {
        id: page
        orientationLock: PageOrientation.LockLandscape

        property int selectedCandidate: -1

        tools: ToolBarLayout {
            ToolButton {
                iconSource: importer.firstRun ? "" : "toolbar-back"
                text: importer.firstRun ? i18n.t("import.quit") + i18n.rev
                                        : i18n.t("import.back") + i18n.rev
                onClicked: importer.leave()
            }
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

        function syncSelection() {
            page.selectedCandidate = importer.candidates.length > 0 ? 0 : -1
        }

        function progressText() {
            var revision = i18n.rev
            return (i18n.t("import.progress") + i18n.rev).replace("{n}", String(importer.files))
        }

        function unknownVersionText() {
            var revision = i18n.rev
            return (i18n.t("import.unknown_version") + i18n.rev).replace("{sha}", importer.sha)
        }

        Component.onCompleted: page.syncSelection()

        Connections {
            target: importer
            onCandidatesChanged: page.syncSelection()
            onUnknownVersion: unknownDialog.open()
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

                Item {
                    width: parent.width
                    height: titleText.height + platformStyle.paddingLarge + platformStyle.paddingMedium

                    Text {
                        id: titleText
                        x: platformStyle.paddingLarge
                        y: platformStyle.paddingLarge
                        font {
                            family: platformStyle.fontFamilyRegular
                            pixelSize: platformStyle.fontSizeLarge
                            bold: true
                        }
                        color: platformStyle.colorNormalLight
                        text: i18n.t("import.title") + i18n.rev
                    }
                }

                Item {
                    width: parent.width
                    height: explainText.height + platformStyle.paddingSmall

                    Text {
                        id: explainText
                        x: platformStyle.paddingLarge
                        width: parent.width - 2 * platformStyle.paddingLarge
                        wrapMode: Text.WordWrap
                        font {
                            family: platformStyle.fontFamilyRegular
                            pixelSize: platformStyle.fontSizeSmall
                        }
                        color: platformStyle.colorNormalLight
                        text: i18n.t("import.explain") + i18n.rev
                    }
                }

                Item {
                    width: parent.width
                    height: foundText.height + 2 * platformStyle.paddingMedium

                    Text {
                        id: foundText
                        x: platformStyle.paddingLarge
                        anchors.verticalCenter: parent.verticalCenter
                        font {
                            family: platformStyle.fontFamilyRegular
                            pixelSize: platformStyle.fontSizeSmall
                            bold: true
                        }
                        color: platformStyle.colorNormalMid
                        text: i18n.t("import.found") + i18n.rev
                    }
                }

                Repeater {
                    model: importer.candidates
                    delegate: ListItem {
                        width: column.width
                        height: Math.max(56, implicitHeight)
                        enabled: !importer.busy
                        ListItemText {
                            anchors.fill: parent.paddingItem
                            role: "Title"
                            elide: Text.ElideMiddle
                            text: (index === page.selectedCandidate ? "\u2713 " : "") + modelData
                        }
                        onClicked: {
                            if (!importer.busy)
                                page.selectedCandidate = index
                        }
                    }
                }

                Item {
                    visible: importer.candidates.length === 0
                    width: parent.width
                    height: emptyText.height + 2 * platformStyle.paddingMedium

                    Text {
                        id: emptyText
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
                        text: i18n.t("import.none") + i18n.rev
                    }
                }

                Item {
                    visible: importer.busy
                    width: parent.width
                    height: progressBar.height + 2 * platformStyle.paddingSmall

                    ProgressBar {
                        id: progressBar
                        anchors {
                            left: parent.left
                            right: parent.right
                            verticalCenter: parent.verticalCenter
                            leftMargin: platformStyle.paddingLarge
                            rightMargin: platformStyle.paddingLarge
                        }
                        minimumValue: 0
                        maximumValue: 100
                        value: importer.percent
                    }
                }

                Item {
                    visible: importer.busy
                    width: parent.width
                    height: progressLabel.height + 2 * platformStyle.paddingSmall

                    Text {
                        id: progressLabel
                        anchors {
                            left: parent.left
                            right: parent.right
                            verticalCenter: parent.verticalCenter
                            leftMargin: platformStyle.paddingLarge
                            rightMargin: platformStyle.paddingLarge
                        }
                        elide: Text.ElideRight
                        font {
                            family: platformStyle.fontFamilyRegular
                            pixelSize: platformStyle.fontSizeSmall
                        }
                        color: platformStyle.colorNormalLight
                        text: page.progressText()
                    }
                }

                Item {
                    visible: importer.error.length > 0
                    width: parent.width
                    height: errorText.height + 2 * platformStyle.paddingSmall

                    Text {
                        id: errorText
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
                        color: platformStyle.colorNormalLight
                        text: importer.error
                    }
                }

                Item {
                    width: parent.width
                    height: buttonRow.height + 2 * platformStyle.paddingMedium

                    Row {
                        id: buttonRow
                        anchors.centerIn: parent
                        spacing: platformStyle.paddingMedium

                        Button {
                            height: Math.max(56, implicitHeight)
                            enabled: !importer.busy && importer.candidates.length > 0 && page.selectedCandidate >= 0
                            text: i18n.t("import.start") + i18n.rev
                            onClicked: {
                                var candidates = importer.candidates
                                if (page.selectedCandidate >= 0 && page.selectedCandidate < candidates.length)
                                    importer.start(candidates[page.selectedCandidate])
                            }
                        }
                        Button {
                            height: Math.max(56, implicitHeight)
                            enabled: !importer.busy
                            text: i18n.t("import.choose") + i18n.rev
                            onClicked: importer.chooseFile()
                        }
                        Button {
                            height: Math.max(56, implicitHeight)
                            enabled: !importer.busy
                            text: i18n.t("import.search") + i18n.rev
                            onClicked: importer.search()
                        }
                    }
                }

                SettingHeading { text: i18n.t("game.section_language") + i18n.rev }

                SelectionListItem {
                    id: languageItem
                    width: column.width
                    height: Math.max(56, implicitHeight)
                    title: i18n.t("game.language") + i18n.rev
                    subTitle: page.languageName()
                    onClicked: {
                        languageDialog.selectedIndex = page.languageIndex()
                        languageDialog.open()
                    }
                }

                Item {
                    width: parent.width
                    height: platformStyle.paddingLarge
                }
            }
        }

        ScrollDecorator { flickableItem: flick }

        QueryDialog {
            id: unknownDialog
            titleText: i18n.t("import.title") + i18n.rev
            message: page.unknownVersionText()
            acceptButtonText: i18n.t("button.continue") + i18n.rev
            rejectButtonText: i18n.t("button.cancel") + i18n.rev
            onAccepted: importer.keepUnknown(true)
            onRejected: importer.keepUnknown(false)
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
}
