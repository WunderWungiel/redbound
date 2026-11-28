#pragma once
// Qt side of Audio: the QIODevice QAudioOutput pulls the effects mix from, the
// thread that runs the output, and the QObject that logs the output and music
// state and loops the music.
#include <QtCore/QIODevice>
#include <QtCore/QObject>
#include <QtCore/QSemaphore>
#include <QtCore/QThread>
#include <QAudio>
#include <QAudioFormat>
#include <QMediaPlayer>
#include <stdint.h>
#include <vector>

// QtMultimediaKit (Mobility 1.2) classes are in the global namespace, unlike QtSensors.

namespace redbound {

class Audio;

// Pull-mode source: every read is filled by Audio::mix. Always has data, so
// the output never runs dry for lack of it.
class MixerDevice : public QIODevice {
public:
	explicit MixerDevice(Audio* audio);
	qint64 bytesAvailable() const { return 1 << 20; }
	bool isSequential() const { return true; }

protected:
	qint64 readData(char* data, qint64 maxSize);
	qint64 writeData(const char*, qint64) { return 0; }

private:
	Audio* m_audio;
	std::vector<int16_t> m_scratch;
};

// Owns the QAudioOutput and its MixerDevice in a thread of their own, so the
// output is fed from this thread's event loop and not once per game frame
// (the game runs at 7-18 fps on the 808; one read per frame left the output
// short of data). Everything it owns is created, run and destroyed in run().
class AudioThread : public QThread {
public:
	AudioThread(Audio* audio, const QAudioFormat& fmt, int bufferBytes);
	// Starts the thread and waits until the output exists; false if it failed.
	bool startOutput();

protected:
	void run();

private:
	Audio* m_audio;
	QAudioFormat m_fmt;
	int m_bufferBytes;
	QSemaphore m_ready;
	bool m_ok;
};

class AudioWatcher : public QObject {
	Q_OBJECT
public:
	explicit AudioWatcher(QMediaPlayer* player);

public slots:
	void outputState(QAudio::State s);
	void musicStatus(QMediaPlayer::MediaStatus s);
	void musicError(QMediaPlayer::Error e);

private:
	QMediaPlayer* m_player;
	int m_stateLines;
};

}
