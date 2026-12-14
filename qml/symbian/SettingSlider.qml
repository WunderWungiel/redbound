// One setting row with a slider. The range, the step and the value come from
// config; the value is written once when the finger or key is released, not
// on every step of a drag. `valueText` is the formatted value the page shows.
import QtQuick 1.1
import com.nokia.symbian 1.1

ListItem {
    id: root
    property string key: ""
    property string label: ""
    property string valueText: ""

    width: parent ? parent.width : implicitWidth
    height: Math.max(56, platformStyle.graphicSizeLarge)

    function readMinimum() {
        var revision = config.rev
        return config.minimum(root.key)
    }
    function readMaximum() {
        var revision = config.rev
        return config.maximum(root.key)
    }
    function readStep() {
        var revision = config.rev
        return config.step(root.key)
    }
    function readValue() {
        var revision = config.rev
        return config.num(root.key)
    }
    function syncFromConfig() {
        var value = config.num(root.key)
        if (Math.abs(slider.value - value) > 0.000001)
            slider.value = value
    }

    Component.onCompleted: root.syncFromConfig()
    Connections {
        target: config
        onChanged: root.syncFromConfig()
    }

    ListItemText {
        anchors {
            left: root.paddingItem.left
            right: controls.left
            rightMargin: platformStyle.paddingMedium
            verticalCenter: parent.verticalCenter
        }
        mode: root.mode
        role: "Title"
        platformInverted: root.platformInverted
        elide: Text.ElideRight
        text: root.label
    }

    Item {
        id: controls
        anchors {
            right: root.paddingItem.right
            verticalCenter: parent.verticalCenter
        }
        width: slider.width + (valueLabel.visible ? valueLabel.width + spacing : 0)
        height: Math.max(slider.height, valueLabel.height)
        property int spacing: platformStyle.paddingMedium

        Text {
            id: valueLabel
            anchors {
                right: slider.left
                rightMargin: controls.spacing
                verticalCenter: parent.verticalCenter
            }
            visible: root.valueText != ""
            font {
                family: platformStyle.fontFamilyRegular
                pixelSize: platformStyle.fontSizeSmall
            }
            color: root.platformInverted ? platformStyle.colorNormalMidInverted
                                         : platformStyle.colorNormalMid
            horizontalAlignment: Text.AlignRight
            text: root.valueText
        }

        Slider {
            id: slider
            anchors {
                right: parent.right
                verticalCenter: parent.verticalCenter
            }
            width: 160
            platformInverted: root.platformInverted
            enabled: root.enabled
            minimumValue: root.readMinimum()
            maximumValue: root.readMaximum()
            stepSize: root.readStep()
            value: root.readValue()
            onPressedChanged: {
                if (!pressed)
                    config.setNum(root.key, value)
            }
        }
    }
}
