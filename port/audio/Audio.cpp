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
#ifndef REDBOUND_AUDIO_NO_DEVICE
#include "MixerDevice.h"
#include <QAudioDeviceInfo>
#include <QAudioFormat>
#include <QAudioOutput>
#include <QMediaContent>
#include <QtCore/QUrl>
#endif

namespace redbound {

static const int RATE = 44100;

static std::string lower(std::string s) {
	for (size_t i = 0; i < s.size(); ++i) s[i] = (char)tolower((unsigned char)s[i]);
	return s;
}

static std::string baseKey(const std::string& name) {
	const size_t slash = name.find_last_of("/\\");
	return lower(slash == std::string::npos ? name : name.substr(slash + 1));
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

#ifndef REDBOUND_AUDIO_NO_DEVICE
struct Audio::Device {
	AudioThread* effects;
	QMediaPlayer* player;
	AudioWatcher* watcher;
	Device() : effects(0), player(0), watcher(0) {}
	~Device() {
		// The output thread mixes from Audio: stopped before Audio goes away.
		if (effects) {
			effects->quit();
			effects->wait();
		}
		delete effects;
		if (player) player->stop();
		delete watcher;
		delete player;
	}
};
#else
struct Audio::Device {};
#endif

Audio::Audio()
    : m_open(false), m_device(0), m_nextId(1), m_muted(false), m_musicMuted(false), m_soundsMuted(false), m_paused(false),
      m_musicPlaying(false), m_master(1.f), m_musicVolume(1.f), m_soundsVolume(1.f), m_musicTrackVolume(0.7f) {}

Audio::~Audio() { delete m_device; }

bool Audio::init(const std::string& dataRoot) {
	indexDir(dataRoot, m_index, 0);
	printf("Audio: %d sound and music files indexed\n", (int)m_index.size());
#ifdef REDBOUND_AUDIO_NO_DEVICE
	m_open = true;
#else
	m_device = new Device;
	QAudioFormat fmt;
	fmt.setFrequency(RATE);
	fmt.setChannels(2);
	fmt.setSampleSize(16);
	fmt.setCodec(QString::fromLatin1("audio/pcm"));
	fmt.setByteOrder(QAudioFormat::LittleEndian);
	fmt.setSampleType(QAudioFormat::SignedInt);
	if (!QAudioDeviceInfo::defaultOutputDevice().isFormatSupported(fmt))
		printf("Audio: the default output does not list 44100 Hz stereo s16le; trying anyway\n");
	m_device->player = new QMediaPlayer;
	m_device->watcher = new AudioWatcher(m_device->player);
	QObject::connect(m_device->player, SIGNAL(mediaStatusChanged(QMediaPlayer::MediaStatus)), m_device->watcher,
	                 SLOT(musicStatus(QMediaPlayer::MediaStatus)));
	QObject::connect(m_device->player, SIGNAL(error(QMediaPlayer::Error)), m_device->watcher,
	                 SLOT(musicError(QMediaPlayer::Error)));
	// 250 ms: granted as is on the 808 (Task 0).
	m_device->effects = new AudioThread(this, fmt, RATE * 4 / 4);
	m_open = m_device->effects->startOutput();
	if (!m_open) printf("Audio: no effects output; the game continues without sound effects\n");
#endif
	return m_open;
}

Audio::ClipPtr Audio::load(const std::string& name) {
	const std::string key = baseKey(name);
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
	int peak = 0;
	double sumSq = 0.0;
	for (size_t i = 0; i < clip->samples.size(); ++i) {
		const int s = clip->samples[i];
		peak = std::max(peak, s < 0 ? -s : s);
		sumSq += (double)s * s;
	}
	const double rms = clip->samples.empty() ? 0.0 : std::sqrt(sumSq / clip->samples.size());
	printf("Audio: loaded %s (%u Hz, %u ch, %d ms) peak %d rms %d\n", key.c_str(), rate, channels, (int)(outFrames * 1000 / RATE), peak,
	       (int)rms);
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
	m_voices.push_back(v);
	return v.id;
}

// Caller holds m_mutex.
void Audio::removeVoices(bool effectsNamed, const std::string& name, int id) {
	for (size_t i = 0; i < m_voices.size();) {
		const Voice& v = m_voices[i];
		const bool drop = effectsNamed ? v.name == name : v.id == id;
		if (drop) m_voices.erase(m_voices.begin() + i);
		else ++i;
	}
}

void Audio::stop(const std::string& name) {
	QMutexLocker lk(&m_mutex);
	removeVoices(true, lower(name), 0);
}

void Audio::stopVoice(int id) {
	QMutexLocker lk(&m_mutex);
	removeVoices(false, std::string(), id);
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
	std::map<std::string, std::string>::iterator it = m_index.find(baseKey(name));
	if (it == m_index.end()) {
		fprintf(stderr, "Audio: music '%s' not found\n", name.c_str());
		return;
	}
	m_musicTrackVolume = volume;
	m_musicPlaying = true;
#ifndef REDBOUND_AUDIO_NO_DEVICE
	if (!m_device || !m_device->player) return;
	m_device->player->stop();
	// Must be absolute (LaunchOptions makes the data dir so): the media server
	// opens the file in its own process.
	const QString path = QString::fromUtf8(it->second.c_str());
	m_device->player->setMedia(QMediaContent(QUrl::fromLocalFile(path)));
	printf("Audio: music %s\n", path.toUtf8().constData());
#endif
	applyMusicState();
}

void Audio::stopMusic() {
	m_musicPlaying = false;
#ifndef REDBOUND_AUDIO_NO_DEVICE
	if (m_device && m_device->player) m_device->player->stop();
#endif
}

// Music volume is master * music * track (0-100); it plays unless paused or stopped.
void Audio::applyMusicState() {
#ifndef REDBOUND_AUDIO_NO_DEVICE
	if (!m_device || !m_device->player) return;
	QMediaPlayer* p = m_device->player;
	const float gain = (m_muted || m_musicMuted) ? 0.f : m_master * m_musicVolume * clamp01(m_musicTrackVolume);
	p->setVolume((int)(gain * 100.f + 0.5f));
	if (!m_musicPlaying) return;
	if (m_paused) {
		if (p->state() == QMediaPlayer::PlayingState) p->pause();
	} else if (p->state() != QMediaPlayer::PlayingState) {
		p->play();
	}
#endif
}

void Audio::setMuted(bool m) {
	{
		QMutexLocker lk(&m_mutex);
		m_muted = m;
	}
	applyMusicState();
}

void Audio::setMasterVolume(float v) {
	{
		QMutexLocker lk(&m_mutex);
		m_master = clamp01(v);
	}
	applyMusicState();
}

void Audio::setMusicMuted(bool m) {
	m_musicMuted = m;
	applyMusicState();
}

void Audio::setMusicVolume(float v) {
	m_musicVolume = clamp01(v);
	applyMusicState();
}

void Audio::setSoundsMuted(bool m) {
	QMutexLocker lk(&m_mutex);
	m_soundsMuted = m;
}

void Audio::setSoundsVolume(float v) {
	QMutexLocker lk(&m_mutex);
	m_soundsVolume = clamp01(v);
}

void Audio::setPaused(bool p) {
	{
		QMutexLocker lk(&m_mutex);
		m_paused = p;
	}
	applyMusicState();
}

bool Audio::paused() const {
	QMutexLocker lk(&m_mutex);
	return m_paused;
}

bool Audio::muted() const {
	QMutexLocker lk(&m_mutex);
	return m_muted;
}

void Audio::mix(int16_t* out, int frames) {
	QMutexLocker lk(&m_mutex);
	if (m_paused) {
		std::fill(out, out + (size_t)frames * 2, (int16_t)0);
		return;
	}
	m_acc.assign((size_t)frames * 2, 0.f);
	const float soundsGain = m_soundsMuted ? 0.f : m_soundsVolume;
	for (size_t n = 0; n < m_voices.size(); ++n) {
		Voice& v = m_voices[n];
		const float gain = v.volume * soundsGain;
		const std::vector<int16_t>& s = v.clip->samples;
		const size_t total = s.size() / 2;
		for (int i = 0; i < frames; ++i) {
			if (v.pos >= total) {
				if (!v.loop) break;
				v.pos = 0;
			}
			m_acc[i * 2] += s[v.pos * 2] * gain;
			m_acc[i * 2 + 1] += s[v.pos * 2 + 1] * gain;
			++v.pos;
		}
	}
	for (size_t n = 0; n < m_voices.size();) {
		if (!m_voices[n].loop && m_voices[n].pos >= m_voices[n].clip->samples.size() / 2) m_voices.erase(m_voices.begin() + n);
		else ++n;
	}
	const float master = m_muted ? 0.f : m_master;
	for (int i = 0; i < frames * 2; ++i) {
		float x = m_acc[i] * master;
		if (x > 32767.f || x < -32768.f) x = 32767.f * std::tanh(x / 32767.f);
		out[i] = (int16_t)std::max(-32768.f, std::min(32767.f, x));
	}
}

}
