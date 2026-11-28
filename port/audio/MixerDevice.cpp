#include "MixerDevice.h"
#include "Audio.h"
#include <QAudioOutput>
#include <cstdio>
#include <cstring>

namespace redbound {

MixerDevice::MixerDevice(Audio* audio) : m_audio(audio) {}

qint64 MixerDevice::readData(char* data, qint64 maxSize) {
	const int frames = (int)(maxSize / 4);
	if (frames <= 0) return 0;
	// Mixed into an aligned buffer: Qt's pointer is not guaranteed 2-byte aligned.
	if ((int)m_scratch.size() < frames * 2) m_scratch.resize((size_t)frames * 2);
	m_audio->mix(&m_scratch[0], frames);
	memcpy(data, &m_scratch[0], (size_t)frames * 4);
	return (qint64)frames * 4;
}

AudioThread::AudioThread(Audio* audio, const QAudioFormat& fmt, int bufferBytes)
    : m_audio(audio), m_fmt(fmt), m_bufferBytes(bufferBytes), m_ok(false) {
	// Symbian's default thread stack is small; DevSound and the mixer want more.
	setStackSize(64 * 1024);
}

bool AudioThread::startOutput() {
	start(QThread::HighPriority);
	if (!m_ready.tryAcquire(1, 5000)) {
		printf("Audio: the output thread did not start in 5 s\n");
		return false;
	}
	return m_ok;
}

void AudioThread::run() {
	// Created here so they belong to this thread and its event loop drives them.
	AudioWatcher watcher(0);
	QAudioOutput output(m_fmt);
	QObject::connect(&output, SIGNAL(stateChanged(QAudio::State)), &watcher, SLOT(outputState(QAudio::State)));
	output.setBufferSize(m_bufferBytes);
	MixerDevice mixer(m_audio);
	mixer.open(QIODevice::ReadOnly);
	output.start(&mixer);
	printf("Audio: output %d Hz, buffer %d bytes, period %d, state %d, error %d (own thread)\n", output.format().frequency(),
	       output.bufferSize(), output.periodSize(), (int)output.state(), (int)output.error());
	m_ok = output.error() == QAudio::NoError;
	m_ready.release();
	if (m_ok) exec();
	output.stop();
}

AudioWatcher::AudioWatcher(QMediaPlayer* player) : m_player(player), m_stateLines(0) {}

void AudioWatcher::outputState(QAudio::State s) {
	// IdleState is an underrun; capped so a stuck output cannot fill the log.
	if (m_stateLines >= 40) return;
	if (++m_stateLines == 40) printf("Audio: output state %d (no more state lines)\n", (int)s);
	else {
		QAudioOutput* out = qobject_cast<QAudioOutput*>(sender());
		printf("Audio: output state %d, error %d\n", (int)s, out ? (int)out->error() : -1);
	}
}

void AudioWatcher::musicStatus(QMediaPlayer::MediaStatus s) {
	if (s == QMediaPlayer::EndOfMedia) {
		m_player->setPosition(0);
		m_player->play();
	} else if (s == QMediaPlayer::InvalidMedia) {
		printf("Audio: music file is invalid media\n");
	}
}

void AudioWatcher::musicError(QMediaPlayer::Error e) {
	printf("Audio: music error %d (%s)\n", (int)e, m_player->errorString().toUtf8().constData());
}

}
