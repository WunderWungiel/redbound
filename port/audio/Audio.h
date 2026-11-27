#pragma once
#include <QtCore/QMutex>
#include <QtCore/QSharedPointer>
#include <map>
#include <stdint.h>
#include <string>
#include <vector>

namespace redbound {

// Effects are decoded once and mixed by mix(). Task 5 state: no output device
// yet (QAudioOutput and QMediaPlayer arrive in Task 7), so ok() is false and
// play() does nothing.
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

	void setMuted(bool m) { m_muted = m; }
	void setMasterVolume(float v) { m_master = clamp01(v); }
	void setMusicMuted(bool m) { m_musicMuted = m; }
	void setMusicVolume(float v) { m_musicVolume = clamp01(v); }
	void setSoundsMuted(bool m) { m_soundsMuted = m; }
	void setSoundsVolume(float v) { m_soundsVolume = clamp01(v); }
	void setPaused(bool p) { m_paused = p; }
	bool paused() const { return m_paused; }
	bool muted() const { return m_muted; }
	bool ok() const { return m_open; }

private:
	struct Clip { std::vector<int16_t> samples; };
	typedef QSharedPointer<Clip> ClipPtr;
	struct Voice { ClipPtr clip; std::string name; size_t pos; bool loop; float volume; int id; bool music; };

	bool m_open;
	std::map<std::string, std::string> m_index;
	std::map<std::string, ClipPtr> m_cache;
	std::vector<Voice> m_voices;
	mutable QMutex m_mutex;
	int m_nextId;
	static float clamp01(float v) { return v < 0.f ? 0.f : (v > 1.f ? 1.f : v); }
	bool m_muted, m_musicMuted, m_soundsMuted, m_paused;
	float m_master, m_musicVolume, m_soundsVolume;

	ClipPtr load(const std::string& name);
	void mix(int16_t* out, int frames);
	void removeVoices(bool musicOnly, bool effectsNamed, const std::string& name, int id);
};

}
