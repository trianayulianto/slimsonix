// Launched by tests/cached_audio.py with isolated synthetic fixtures.
#include "src/system/audio/audio.h"
#include "src/system/streaming/radio.h"
#include "src/system/streaming/ytmcache.h"
#include "src/system/streaming/ytmmode.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

static void play(const char *path, const char *expected) {
	audio_play(path);
	double position, duration;
	for (int i = 0; i < 500; i++) {
		usleep(10000);
		audio_get_progress(&position, &duration);
		if (position > 0.1)
			break;
	}
	assert(position > 0.1);
	if (expected) {
		char codec[32];
		audio_get_stream_codec(codec, sizeof codec);
		assert(!strcmp(codec, expected));
	}
	audio_stop();
	usleep(200000);
}

int __wrap_main(int argc, char **argv) {
	assert(argc == 4 && !audio_init());
	audio_set_output_device("null");
	ytmcache_set_root(".");
	ytmmode_activate(false);
	for (int i = 0; i < 2; i++) {
		ytm_stream_t s = {.kind = YTM_STREAM_FILE, .content_length = atol(argv[i + 2])};
		snprintf(s.url, sizeof s.url, "http://127.0.0.1:%s/%d", argv[1], i);
		strcpy(s.mime, i ? "audio/opus" : "audio/aac");
		char path[512];
		assert(ytmcache_start(i + 1, &s, 80, path, sizeof path));
		ytmcache_wait_idle();
		assert(ytmcache_find(i + 1, NULL, 0));
		play(path, i ? "Opus" : "AAC");
	}
	play("local.wav", NULL);
	radio_station_t station = {.name = "Synthetic", .codec = "MP3"};
	snprintf(station.url, sizeof station.url, "http://127.0.0.1:%s/2", argv[1]);
	assert(radio_play(&station));
	radio_now_t now;
	for (int i = 0; i < 500; i++) {
		usleep(10000);
		radio_get_now(&now);
		if (now.playing && now.sample_rate)
			break;
	}
	assert(now.playing && now.sample_rate);
	radio_stop();
	puts("Cached AAC, Opus, local WAV and loopback Radio passed");
	return 0;
}
