// Audio::mix with REDBOUND_AUDIO_NO_DEVICE on WAV clips written by the test
// (44100 Hz stereo, so load() does not resample them).
#include "../../port/audio/Audio.h"
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <string>
#include <vector>
#include <sys/stat.h>
#ifdef _WIN32
#include <direct.h>
#endif

using namespace redbound;

static int failures = 0;

static void check(bool ok, const char* what) {
	printf("%s %s\n", ok ? "ok  " : "FAIL", what);
	if (!ok) ++failures;
}

static void put32(FILE* f, unsigned v) {
	for (int i = 0; i < 4; ++i) fputc((v >> (8 * i)) & 0xff, f);
}
static void put16(FILE* f, unsigned v) {
	fputc(v & 0xff, f);
	fputc((v >> 8) & 0xff, f);
}

// Constant-value 16-bit stereo 44100 Hz WAV of `frames` frames.
static void writeWav(const std::string& path, int frames, short value) {
	FILE* f = fopen(path.c_str(), "wb");
	if (!f) { printf("FAIL cannot write %s\n", path.c_str()); exit(1); }
	const unsigned data = (unsigned)frames * 4;
	fwrite("RIFF", 1, 4, f);
	put32(f, 36 + data);
	fwrite("WAVEfmt ", 1, 8, f);
	put32(f, 16);
	put16(f, 1);
	put16(f, 2);
	put32(f, 44100);
	put32(f, 44100 * 4);
	put16(f, 4);
	put16(f, 16);
	fwrite("data", 1, 4, f);
	put32(f, data);
	for (int i = 0; i < frames * 2; ++i) put16(f, (unsigned short)value);
	fclose(f);
}

static std::string dir;

static void setup() {
	dir = "test_audio_mix_data";
#ifdef _WIN32
	_mkdir(dir.c_str());
#else
	mkdir(dir.c_str(), 0755);
#endif
	writeWav(dir + "/loud.wav", 1000, 20000);
	writeWav(dir + "/short.wav", 100, 1000);
}

static bool allZero(const std::vector<int16_t>& v) {
	for (size_t i = 0; i < v.size(); ++i)
		if (v[i] != 0) return false;
	return true;
}

static void mix_sums_and_clips() {
	printf("-- mix_sums_and_clips\n");
	Audio a;
	check(a.init(dir), "init succeeds without a device");
	check(a.play("loud.wav", true) > 0, "first voice plays");
	check(a.play("loud.wav", true) > 0, "second voice plays");
	std::vector<int16_t> out(256 * 2, 0);
	a.mix(&out[0], 256);
	// 40000 is over range: soft-clipped by tanh as in 1.2.0, never wrapped.
	const int expected = (int)(32767.f * std::tanh(40000.f / 32767.f));
	bool positive = true, near = true;
	for (size_t i = 0; i < out.size(); ++i) {
		if (out[i] <= 20000) positive = false;
		if (std::abs(out[i] - expected) > 1) near = false;
	}
	check(positive, "summed samples stay above one voice, not wrapped negative");
	check(near, "summed samples are the soft-clipped value");
}

static void paused_outputs_silence() {
	printf("-- paused_outputs_silence\n");
	Audio a;
	a.init(dir);
	a.play("loud.wav", true);
	a.setPaused(true);
	std::vector<int16_t> out(256 * 2, 7);
	a.mix(&out[0], 256);
	check(allZero(out), "paused mix is all zeros");
	a.setPaused(false);
	a.mix(&out[0], 256);
	check(out[0] == 20000, "unpaused mix plays the voice again");
}

static void sounds_mute_keeps_music_gain_separate() {
	printf("-- sounds_mute_keeps_music_gain_separate\n");
	Audio a;
	a.init(dir);
	a.play("loud.wav", true);
	a.setSoundsMuted(true);
	a.setMusicMuted(false);
	std::vector<int16_t> out(256 * 2, 7);
	a.mix(&out[0], 256);
	check(allZero(out), "an effect voice with sounds muted is silent");
	a.setSoundsMuted(false);
	a.setMusicMuted(true);
	a.mix(&out[0], 256);
	check(out[0] == 20000, "music mute does not silence effects");
}

static void one_shot_voice_ends() {
	printf("-- one_shot_voice_ends\n");
	Audio a;
	a.init(dir);
	const int id = a.play("short.wav", false);
	check(id > 0 && a.isPlaying(id), "one-shot voice is playing");
	std::vector<int16_t> out(200 * 2, 7);
	a.mix(&out[0], 200);
	check(!a.isPlaying(id), "one-shot voice ended after 200 frames");
	check(out[2 * 99] == 1000 && out[2 * 100] == 0, "clip plays 100 frames then silence");
}

int main() {
	setup();
	mix_sums_and_clips();
	paused_outputs_silence();
	sounds_mute_keeps_music_gain_separate();
	one_shot_voice_ends();
	printf("%d failure(s)\n", failures);
	return failures ? 1 : 0;
}
