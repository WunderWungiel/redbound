// One setting row with an on/off switch. The owner passes translated text in
// `label` (i18n.t(key) + i18n.rev) and the config key in `key`.
import QtQuick 1.1
import com.nokia.symbian 1.1

ListItem {
    id: root
    property string key: ""
    property string label: ""
    property bool checked: root.readFlag()

    function readFlag() {
        var revision = config.rev
        return config.flag(root.key)
    }

    width: parent ? parent.width : implicitWidth
    height: Math.max(56, platformStyle.graphicSizeLarge)
    onCheckedChanged: toggle.checked = root.checked
    onClicked: config.setFlag(root.key, !root.checked)

    ListItemText {
        anchors {
            left: root.paddingItem.left
            right: toggle.left
            rightMargin: platformStyle.paddingMedium
            verticalCenter: parent.verticalCenter
        }
        mode: root.mode
        role: "Title"
        platformInverted: root.platformInverted
        elide: Text.ElideRight
        text: root.label
    }

    Switch {
        id: toggle
        anchors {
            right: root.paddingItem.right
            verticalCenter: parent.verticalCenter
        }
        platformInverted: root.platformInverted
        enabled: root.enabled
        checked: root.checked
        onClicked: {
            config.setFlag(root.key, checked)
            toggle.checked = root.checked
        }
    }
}
