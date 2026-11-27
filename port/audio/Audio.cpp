#define DR_WAV_IMPLEMENTATION
#define DR_MP3_IMPLEMENTATION
#include "dr_wav.h"
#include "dr_mp3.h"
#include "Audio.h"
#include <algorithm>
#include <cctype>
#include <cstdio>
#include <dirent.h>
#include <sys/stat.h>
#include <cmath>
#include <QtCore/QMutexLocker>

namespace redbound {

static const int RATE = 44100;

static std::string lower(std::string s) {
	for (size_t i = 0; i < s.size(); ++i) s[i] = (char)tolower((unsigned char)s[i]);
	return s;
}

static void indexDir(const std::string& dir, std::map<std::string, std::string>& out, int depth) {
	if (depth > 6) return;
	DIR* d = opendir(dir.c_str());
	if (!d) return;
	while (struct dirent* e = readdir(d)) {
		const std::string n = e->d_name;
		if (n == "." || n == "..") continue;
		const std::string p = dir + "/" + n;
		struct stat st;
		if (stat(p.c_str(), &st) != 0) continue;
		if (S_ISDIR(st.st_mode)) { indexDir(p, out, depth + 1); continue; }
		const std::string l = lower(n);
		if (l.size() > 4 && (l.compare(l.size() - 4, 4, ".wav") == 0 || l.compare(l.size() - 4, 4, ".mp3") == 0))
			if (!out.count(l)) out[l] = p;
	}
	closedir(d);
}

Audio::Audio()
    : m_open(false), m_nextId(1), m_muted(false), m_musicMuted(false), m_soundsMuted(false), m_paused(false), m_master(1.f),
      m_musicVolume(1.f), m_soundsVolume(1.f) {}

Audio::~Audio() {}

bool Audio::init(const std::string& dataRoot) {
	indexDir(dataRoot, m_index, 0);
	printf("Audio: %d sound and music files indexed; no output device yet (Task 7), the game runs silent\n", (int)m_index.size());
	return false;
}

Audio::ClipPtr Audio::load(const std::string& name) {
	const std::string key = lower(name.substr(name.find_last_of("/\\") == std::string::npos ? 0 : name.find_last_of("/\\") + 1));
	std::map<std::string, ClipPtr>::iterator c = m_cache.find(key);
	if (c != m_cache.end()) return c->second;
	std::map<std::string, std::string>::iterator it = m_index.find(key);
	if (it == m_index.end()) {
		fprintf(stderr, "Audio: '%s' not found\n", name.c_str());
		m_cache[key] = ClipPtr();
		return ClipPtr();
	}
	unsigned int channels = 0, rate = 0;
	drwav_uint64 frames = 0;
	int16_t* pcm = 0;
	bool mp3 = key.size() > 4 && key.compare(key.size() - 4, 4, ".mp3") == 0;
	if (mp3) {
		drmp3_config cfg;
		drmp3_uint64 f = 0;
		pcm = drmp3_open_file_and_read_pcm_frames_s16(it->second.c_str(), &cfg, &f, 0);
		channels = cfg.channels;
		rate = cfg.sampleRate;
		frames = f;
	} else {
		pcm = drwav_open_file_and_read_pcm_frames_s16(it->second.c_str(), &channels, &rate, &frames, 0);
	}
	if (!pcm || !channels || !rate) {
		fprintf(stderr, "Audio: could not decode '%s'\n", it->second.c_str());
		m_cache[key] = ClipPtr();
		return ClipPtr();
	}
	ClipPtr clip(new Clip);
	const double step = (double)rate / RATE;
	const size_t outFrames = (size_t)((double)frames / step);
	clip->samples.resize(outFrames * 2);
	for (size_t i = 0; i < outFrames; ++i) {
		const double src = i * step;
		const size_t a = (size_t)src;
		const size_t b = std::min((size_t)frames - 1, a + 1);
		const float t = (float)(src - a);
		for (int ch = 0; ch < 2; ++ch) {
			const unsigned sc = channels == 1 ? 0 : (unsigned)ch;
			const float va = pcm[a * channels + sc], vb = pcm[b * channels + sc];
			clip->samples[i * 2 + ch] = (int16_t)(va + (vb - va) * t);
		}
	}
	if (mp3) drmp3_free(pcm, 0); else drwav_free(pcm, 0);
	m_cache[key] = clip;
	return clip;
}

int Audio::play(const std::string& name, bool loop, float volume) {
	if (!m_open) return -1;
	ClipPtr clip = load(name);
	if (!clip || clip->samples.empty()) return -1;
	QMutexLocker lk(&m_mutex);
	Voice v;
	v.clip = clip;
	v.name = lower(name);
	v.pos = 0;
	v.loop = loop;
	v.volume = volume;
	v.id = m_nextId++;
	v.music = false;
	m_voices.push_back(v);
	return v.id;
}

// Caller holds m_mutex.
void Audio::removeVoices(bool musicOnly, bool effectsNamed, const std::string& name, int id) {
	for (size_t i = 0; i < m_voices.size();) {
		const Voice& v = m_voices[i];
		const bool drop = musicOnly ? v.music : effectsNamed ? (!v.music && v.name == name) : v.id == id;
		if (drop) m_voices.erase(m_voices.begin() + i);
		else ++i;
	}
}

void Audio::stop(const std::string& name) {
	QMutexLocker lk(&m_mutex);
	removeVoices(false, true, lower(name), 0);
}

void Audio::stopVoice(int id) {
	QMutexLocker lk(&m_mutex);
	removeVoices(false, false, std::string(), id);
}

bool Audio::isPlaying(int id) const {
	QMutexLocker lk(&m_mutex);
	for (size_t i = 0; i < m_voices.size(); ++i)
		if (m_voices[i].id == id) return true;
	return false;
}

void Audio::setVoiceVolume(int id, float volume) {
	QMutexLocker lk(&m_mutex);
	for (size_t i = 0; i < m_voices.size(); ++i)
		if (m_voices[i].id == id) m_voices[i].volume = volume;
}

void Audio::playMusic(const std::string& name, float volume) {
	if (!m_open) return;
	ClipPtr clip = load(name);
	if (!clip || clip->samples.empty()) return;
	QMutexLocker lk(&m_mutex);
	removeVoices(true, false, std::string(), 0);
	Voice v;
	v.clip = clip;
	v.name = lower(name);
	v.pos = 0;
	v.loop = true;
	v.volume = volume;
	v.id = m_nextId++;
	v.music = true;
	m_voices.push_back(v);
}

void Audio::stopMusic() {
	QMutexLocker lk(&m_mutex);
	removeVoices(true, false, std::string(), 0);
}

void Audio::mix(int16_t* out, int frames) {
	if (m_paused) {
		std::fill(out, out + (size_t)frames * 2, (int16_t)0);
		return;
	}
	std::vector<float> acc((size_t)frames * 2, 0.f);
	const float musicGain = m_musicMuted ? 0.f : m_musicVolume;
	const float soundsGain = m_soundsMuted ? 0.f : m_soundsVolume;
	{
		QMutexLocker lk(&m_mutex);
		for (size_t n = 0; n < m_voices.size(); ++n) {
			Voice& v = m_voices[n];
			const float gain = v.volume * (v.music ? musicGain : soundsGain);
			const std::vector<int16_t>& s = v.clip->samples;
			const size_t total = s.size() / 2;
			for (int i = 0; i < frames; ++i) {
				if (v.pos >= total) {
					if (!v.loop) break;
					v.pos = 0;
				}
				acc[i * 2] += s[v.pos * 2] * gain;
				acc[i * 2 + 1] += s[v.pos * 2 + 1] * gain;
				++v.pos;
			}
		}
		for (size_t n = 0; n < m_voices.size();) {
			if (!m_voices[n].loop && m_voices[n].pos >= m_voices[n].clip->samples.size() / 2) m_voices.erase(m_voices.begin() + n);
			else ++n;
		}
	}
	const float master = m_muted ? 0.f : m_master;
	for (int i = 0; i < frames * 2; ++i) {
		float x = acc[i] * master;
		if (x > 32767.f || x < -32768.f) x = 32767.f * std::tanh(x / 32767.f);
		out[i] = (int16_t)std::max(-32768.f, std::min(32767.f, x));
	}
}

}
