#pragma once
#include <QtCore/QMutex>
#include <QtCore/QSharedPointer>
#include <map>
#include <stdint.h>
#include <string>
#include <vector>

namespace redbound {

// Effects are decoded once (dr_wav/dr_mp3, resampled to 44100 Hz) and mixed by
// mix(), which MixerDevice feeds to a QAudioOutput (44100 Hz, stereo, s16le).
// Music is a QMediaPlayer on the file, looped by restarting on EndOfMedia.
// With REDBOUND_AUDIO_NO_DEVICE (desktop tests) there is neither: init() only
// indexes the files and the test calls mix() itself.
class Audio {
public:
	Audio();
	~Audio();

	bool init(const std::string& dataRoot);

	int play(const std::string& name, bool loop = false, float volume = 1.f);
	void stop(const std::string& name);
	void stopVoice(int id);
	bool isPlaying(int id) const;
	void setVoiceVolume(int id, float volume);

	void playMusic(const std::string& name, float volume = 0.7f);
	void stopMusic();

	void setMuted(bool m);
	void setMasterVolume(float v);
	void setMusicMuted(bool m);
	void setMusicVolume(float v);
	void setSoundsMuted(bool m);
	void setSoundsVolume(float v);
	void setPaused(bool p);
	bool paused() const;
	bool muted() const;
	bool ok() const { return m_open; }

	// Fills `frames` stereo frames of effects (music is not in it). Called by
	// MixerDevice from the event loop, and by tests directly.
	void mix(int16_t* out, int frames);

private:
	struct Clip { std::vector<int16_t> samples; };
	typedef QSharedPointer<Clip> ClipPtr;
	struct Voice { ClipPtr clip; std::string name; size_t pos; bool loop; float volume; int id; };
	struct Device;

	Audio(const Audio&);
	Audio& operator=(const Audio&);

	bool m_open;
	Device* m_device;
	std::map<std::string, std::string> m_index;
	std::map<std::string, ClipPtr> m_cache;
	std::vector<Voice> m_voices;
	std::vector<float> m_acc;
	mutable QMutex m_mutex;
	int m_nextId;
	static float clamp01(float v) { return v < 0.f ? 0.f : (v > 1.f ? 1.f : v); }
	bool m_muted, m_musicMuted, m_soundsMuted, m_paused, m_musicPlaying;
	float m_master, m_musicVolume, m_soundsVolume, m_musicTrackVolume;

	ClipPtr load(const std::string& name);
	void removeVoices(bool effectsNamed, const std::string& name, int id);
	void applyMusicState();
};

}
