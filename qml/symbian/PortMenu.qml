// Redbound port menu, Symbian Qt Quick Components 1.1.
// The section list opens one page per section; the toolbar back button pops a
// page, or closes the menu (Continue) on the section list. Every Page locks
// landscape: a Page's default orientationLock would unlock rotation for the
// whole app, the game included (Task 0 FINDINGS 6).
import QtQuick 1.1
import com.nokia.symbian 1.1

PageStackWindow {
    id: window
    showStatusBar: false
    showToolBar: true

    property variant sectionTitles: [
        i18n.t("tab.game") + i18n.rev,
        i18n.t("tab.controls") + i18n.rev,
        i18n.t("tab.graphics") + i18n.rev,
        i18n.t("tab.audio") + i18n.rev,
        i18n.t("tab.improvements") + i18n.rev,
        i18n.t("tab.about") + i18n.rev
    ]

    // Called from C++ before each opening: back to the section list.
    function reset() {
        if (pageStack.depth > 1)
            pageStack.pop(null, true)
    }

    function openSection(index) {
        if (index < 0 || index >= sectionTitles.length)
            return
        if (index == 1)
            pageStack.push(Qt.resolvedUrl("ControlsPage.qml"))
        else if (index == 2)
            pageStack.push(Qt.resolvedUrl("GraphicsPage.qml"))
        else if (index == 3)
            pageStack.push(Qt.resolvedUrl("AudioPage.qml"))
        else if (index == 4)
            pageStack.push(Qt.resolvedUrl("ImprovementsPage.qml"))
        else
            pageStack.push(sectionPage, { sectionIndex: index })
    }

    function back() {
        if (pageStack.depth > 1)
            pageStack.pop()
        else
            portMenu.close()
    }

    initialPage: Page {
        orientationLock: PageOrientation.LockLandscape
        tools: ToolBarLayout {
            ToolButton {
                iconSource: "toolbar-back"
                onClicked: window.back()
            }
        }

        ListView {
            id: sectionList
            anchors.fill: parent
            model: window.sectionTitles
            delegate: ListItem {
                width: sectionList.width
                height: Math.max(56, implicitHeight)
                ListItemText {
                    anchors.fill: parent.paddingItem
                    role: "Title"
                    elide: Text.ElideRight
                    text: modelData
                }
                onClicked: window.openSection(index)
            }
        }
    }

    // Placeholder pages for the sections whose real pages come in Task 5
    // (Game and About): title only.
    Component {
        id: sectionPage

        Page {
            id: sectionRoot
            property int sectionIndex: 0
            orientationLock: PageOrientation.LockLandscape
            tools: ToolBarLayout {
                ToolButton {
                    iconSource: "toolbar-back"
                    onClicked: window.back()
                }
            }

            Label {
                anchors.centerIn: parent
                text: window.sectionTitles[sectionRoot.sectionIndex]
            }
        }
    }
}
