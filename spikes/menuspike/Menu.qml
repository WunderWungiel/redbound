// Port menu spike (plan 2026-12-14, Task 0). Throwaway; deleted in Task 7.
// A PageStackWindow with a list of 6 sections, each pushing an empty page,
// and a toolbar whose back button pops a page or closes the menu.

import QtQuick 1.1
import com.nokia.symbian 1.1

PageStackWindow {
    id: window
    showStatusBar: false
    showToolBar: true

    // Called from C++ before each opening: back to the section list.
    function reset() {
        if (pageStack.depth > 1) pageStack.pop(null, true)
    }

    function back() {
        if (pageStack.depth > 1) {
            pageStack.pop()
        } else {
            spike.close()
        }
    }

    Component.onCompleted: {
        screen.allowedOrientations = Screen.Landscape
        console.log("Spike: QML window completed")
    }

    Connections {
        target: screen
        onCurrentOrientationChanged: console.log("Spike: QML screen.currentOrientation " + screen.currentOrientation)
        onAllowedOrientationsChanged: console.log("Spike: QML screen.allowedOrientations " + screen.allowedOrientations)
    }

    Connections {
        target: window.pageStack
        onDepthChanged: console.log("Spike: QML page depth " + window.pageStack.depth)
    }

    // Every page locks landscape: a Page's default orientationLock (Automatic) sets
    // screen.allowedOrientations = Screen.Default when it activates (Page.qml).
    initialPage: Page {
        orientationLock: PageOrientation.LockLandscape
        tools: ToolBarLayout {
            ToolButton { iconSource: "toolbar-back"; onClicked: window.back() }
        }

        ListView {
            anchors.fill: parent
            model: ["Game", "Controls", "Graphics", "Audio", "Improvements", "About"]
            delegate: ListItem {
                ListItemText {
                    anchors.fill: parent.paddingItem
                    role: "Title"
                    text: modelData
                }
                onClicked: window.pageStack.push(sectionPage, { title: modelData })
            }
        }
    }

    Component {
        id: sectionPage

        Page {
            property string title
            orientationLock: PageOrientation.LockLandscape

            tools: ToolBarLayout {
                ToolButton { iconSource: "toolbar-back"; onClicked: window.back() }
            }

            Label {
                anchors.centerIn: parent
                text: title
            }
        }
    }
}
