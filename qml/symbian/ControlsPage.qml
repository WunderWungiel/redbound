// Controls page: touch scheme, accelerometer options (only while the
// accelerometer scheme is selected), camera and vibration.
import QtQuick 1.1
import com.nokia.symbian 1.1
import com.nokia.extras 1.1

Page {
    id: page
    orientationLock: PageOrientation.LockLandscape

    tools: ToolBarLayout {
        ToolButton {
            iconSource: "toolbar-back"
            onClicked: page.pageStack.pop()
        }
    }

    property bool tiltActive: page.readTiltActive()

    function readTiltActive() {
        var revision = config.rev
        return config.value("controls.touch") == "accelerometer"
    }

    function tiltSensitivityText() {
        var revision = config.rev
        return config.num("controls.tilt_sensitivity").toFixed(1)
    }

    function cameraSensitivityText() {
        var revision = config.rev
        return "\u00d7" + config.num("controls.camera_sensitivity").toFixed(1)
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

            SettingHeading { text: i18n.t("controls.section_touch") + i18n.rev }

            SettingChoice {
                key: "controls.touch"
                label: i18n.t("controls.touch") + i18n.rev
                choiceLabels: [
                    i18n.t("controls.touch_modern") + i18n.rev,
                    i18n.t("controls.touch_classic") + i18n.rev,
                    i18n.t("controls.touch_accelerometer") + i18n.rev
                ]
            }

            Item {
                id: tiltGroup
                width: parent.width
                height: page.tiltActive ? tiltColumn.height : 0
                visible: page.tiltActive

                Column {
                    id: tiltColumn
                    width: parent.width

                    SettingSlider {
                        key: "controls.tilt_sensitivity"
                        label: i18n.t("controls.tilt_sensitivity") + i18n.rev
                        valueText: page.tiltSensitivityText()
                    }
                    SettingSwitch {
                        key: "controls.tilt_invert_x"
                        label: i18n.t("controls.tilt_invert_x") + i18n.rev
                    }
                    SettingSwitch {
                        key: "controls.tilt_invert_y"
                        label: i18n.t("controls.tilt_invert_y") + i18n.rev
                    }
                    SettingChoice {
                        key: "controls.tilt_camera"
                        label: i18n.t("controls.tilt_camera") + i18n.rev
                        choiceLabels: [
                            i18n.t("controls.tilt_camera_follow") + i18n.rev,
                            i18n.t("controls.tilt_camera_fixed") + i18n.rev
                        ]
                    }
                    Item {
                        width: parent.width
                        height: calibrateButton.height + 2 * platformStyle.paddingMedium

                        Button {
                            id: calibrateButton
                            anchors.centerIn: parent
                            height: Math.max(56, implicitHeight)
                            text: i18n.t("controls.calibrate") + i18n.rev
                            onClicked: {
                                portMenu.recalibrate()
                                banner.open()
                            }
                        }
                    }
                }
            }

            SettingHeading { text: i18n.t("controls.section_camera") + i18n.rev }

            SettingSlider {
                key: "controls.camera_sensitivity"
                label: i18n.t("controls.camera_sensitivity") + i18n.rev
                valueText: page.cameraSensitivityText()
            }
            SettingSwitch {
                key: "controls.invert_y"
                label: i18n.t("controls.invert_y") + i18n.rev
            }
            SettingSwitch {
                key: "controls.vibration"
                label: i18n.t("controls.vibration") + i18n.rev
            }
        }
    }

    ScrollDecorator { flickableItem: flick }

    InfoBanner {
        id: banner
        text: i18n.t("controls.calibrated") + i18n.rev
    }
}
