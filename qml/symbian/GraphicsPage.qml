// Graphics page: performance options applied on close or every frame, and
// texture options applied at the next level start.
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

    function renderScaleText() {
        var revision = config.rev
        return Math.round(config.num("graphics.render_scale") * 100) + "%"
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

            SettingHeading { text: i18n.t("graphics.section_performance") + i18n.rev }

            SettingSlider {
                key: "graphics.render_scale"
                label: i18n.t("graphics.render_scale") + i18n.rev
                valueText: page.renderScaleText()
            }
            SettingChoice {
                key: "graphics.fps_limit"
                label: i18n.t("graphics.fps_limit") + i18n.rev
                choiceLabels: [
                    "30",
                    "60",
                    i18n.t("graphics.fps_unlimited") + i18n.rev
                ]
            }
            SettingSwitch {
                key: "graphics.show_fps"
                label: i18n.t("graphics.show_fps") + i18n.rev
            }
            SettingSwitch {
                key: "graphics.water_reflection"
                label: i18n.t("graphics.water_reflection") + i18n.rev
            }

            SettingHeading { text: i18n.t("graphics.section_textures") + i18n.rev }

            SettingChoice {
                key: "graphics.texture_format"
                label: i18n.t("graphics.texture_format") + i18n.rev
                choiceLabels: [
                    i18n.t("graphics.texture_16bit") + i18n.rev,
                    i18n.t("graphics.texture_32bit") + i18n.rev
                ]
            }
            SettingChoice {
                key: "graphics.texture_scale"
                label: i18n.t("graphics.texture_scale") + i18n.rev
                choiceLabels: [
                    i18n.t("graphics.texture_full") + i18n.rev,
                    i18n.t("graphics.texture_half") + i18n.rev
                ]
            }
            SettingNote { text: i18n.t("graphics.next_level") + i18n.rev }
        }
    }

    ScrollDecorator { flickableItem: flick }
}
