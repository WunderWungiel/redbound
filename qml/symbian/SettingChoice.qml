// One setting row with a choice: a SelectionListItem that opens a
// SelectionDialog listing config.choices(key). `choiceLabels` holds the
// translated text for each choice, in the same order.
import QtQuick 1.1
import com.nokia.symbian 1.1

SelectionListItem {
    id: root
    property string key: ""
    property string label: ""
    property variant choiceLabels: []

    width: parent ? parent.width : implicitWidth
    height: Math.max(56, implicitHeight)
    title: root.label
    subTitle: root.currentLabel()

    function currentChoiceIndex() {
        var values = config.choices(root.key)
        var current = config.value(root.key)
        for (var i = 0; i < values.length; ++i) {
            if (values[i] == current)
                return i
        }
        return -1
    }

    function labelAt(index) {
        var labels = root.choiceLabels
        if (labels && index >= 0 && index < labels.length)
            return labels[index]
        var values = config.choices(root.key)
        return index >= 0 && index < values.length ? values[index] : ""
    }

    function currentLabel() {
        var revision = config.rev
        return root.labelAt(root.currentChoiceIndex())
    }

    onClicked: {
        dialog.selectedIndex = root.currentChoiceIndex()
        dialog.open()
    }

    SelectionDialog {
        id: dialog
        platformInverted: root.platformInverted
        titleText: root.label
        model: root.choiceLabels
        onAccepted: {
            var values = config.choices(root.key)
            if (selectedIndex >= 0 && selectedIndex < values.length)
                config.setValue(root.key, values[selectedIndex])
        }
    }
}
