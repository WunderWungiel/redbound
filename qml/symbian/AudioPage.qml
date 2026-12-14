// Audio page: master, music and sound effects, each with a mute switch and a
// volume slider that is disabled while its mute is on.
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

    function masterVolumeText() {
        var revision = config.rev
        return Math.round(config.num("audio.volume") * 100) + "%"
    }

    function musicVolumeText() {
        var revision = config.rev
        return Math.round(config.num("audio.music_volume") * 100) + "%"
    }

    function soundsVolumeText() {
        var revision = config.rev
        return Math.round(config.num("audio.sounds_volume") * 100) + "%"
    }

    function masterMuted() {
        var revision = config.rev
        return config.flag("audio.mute")
    }

    function musicMuted() {
        var revision = config.rev
        return config.flag("audio.music_mute")
    }

    function soundsMuted() {
        var revision = config.rev
        return config.flag("audio.sounds_mute")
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

            SettingHeading { text: i18n.t("audio.section") + i18n.rev }

            SettingSwitch {
                key: "audio.mute"
                label: i18n.t("audio.mute") + i18n.rev
            }
            SettingSlider {
                key: "audio.volume"
                label: i18n.t("audio.volume") + i18n.rev
                valueText: page.masterVolumeText()
                enabled: !page.masterMuted()
            }

            SettingHeading { text: i18n.t("audio.section_music") + i18n.rev }

            SettingSwitch {
                key: "audio.music_mute"
                label: i18n.t("audio.mute") + i18n.rev
            }
            SettingSlider {
                key: "audio.music_volume"
                label: i18n.t("audio.volume") + i18n.rev
                valueText: page.musicVolumeText()
                enabled: !page.musicMuted()
            }

            SettingHeading { text: i18n.t("audio.section_sounds") + i18n.rev }

            SettingSwitch {
                key: "audio.sounds_mute"
                label: i18n.t("audio.mute") + i18n.rev
            }
            SettingSlider {
                key: "audio.sounds_volume"
                label: i18n.t("audio.volume") + i18n.rev
                valueText: page.soundsVolumeText()
                enabled: !page.soundsMuted()
            }
        }
    }

    ScrollDecorator { flickableItem: flick }
}
