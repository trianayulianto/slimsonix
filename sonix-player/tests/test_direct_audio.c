#include "src/gui/streaming/ytmpage.h"
#include "src/system/audio/audio.h"
#include "src/system/playback/playlist.h"
#include "src/system/streaming/ytmcache.h"
#include "src/system/streaming/ytmrange.h"
#include <assert.h>
#include <stdatomic.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/mman.h>
#include <unistd.h>
static int fd;
static bool aac;
static atomic_bool stall = true;
static long length;
static atomic_int held, cancelled, opened, chunks;
bool __wrap_ytm_track_stream_op(long id, ytm_stream_t *s, http_op_t *op) {
	opened = id;
	if (id == 2) {
		held = 1;
		while (!http_op_cancelled(op))
			usleep(1000);
		cancelled++;
		return false;
	}
	s->kind = YTM_STREAM_FILE;
	s->content_length = length;
	s->duration_secs = 80;
	strcpy(s->mime, aac ? "audio/aac" : "audio/opus");
	return true;
}
char *__wrap_ytm_range(const char *url, const char *agent, long total, long at, size_t n, http_op_t *op,
					   int timeout) {
	assert(total == length);
	chunks++;
	while (at == 65536 && stall) {
		if (http_op_cancelled(op))
			return NULL;
		usleep(1000);
	}
	char *b = malloc(n);
	assert(b && pread(fd, b, n, at) == (ssize_t)n);
	return b;
}
static double progress(void) {
	double t, d;
	audio_get_progress(&t, &d);
	return t;
}
#define WAIT(expr)                                                                                                \
	do {                                                                                                          \
		int i = 0;                                                                                                \
		while (!(expr) && ++i < 500)                                                                              \
			usleep(10000);                                                                                        \
		assert(i < 500);                                                                                          \
	} while (0)
int __wrap_main(int argc, char **argv) {
	aac = argc > 1 && !strcmp(argv[1], "aac");
	fd = memfd_create("test", 0);
	char cmd[512];
	const char *options =
		aac ? "-c:a aac -movflags empty_moov+default_base_moof+global_sidx -frag_duration 1000000 -f mp4"
			: "-c:a libopus -cluster_time_limit 1000 -f webm";
	snprintf(cmd, sizeof cmd,
			 "ffmpeg -loglevel error -y -f lavfi -i anoisesrc=r=48000:d=80:seed=42 "
			 "-ac 2 -b:a 192k %s /proc/self/fd/%d",
			 options, fd);
	assert(fd >= 0 && !system(cmd));
	length = lseek(fd, 0, SEEK_END);
	char root[] = "/tmp/sonix-audio-XXXXXX", one[512], two[512];
	assert(mkdtemp(root));
	ytmcache_set_root(root);
	ytmcache_path(1, "audio/aac", one, sizeof one);
	ytmcache_path(2, "audio/aac", two, sizeof two);
	assert(ytmcache_track_id(one) == 1);
	assert(!audio_init());
	audio_set_output_device("null");
	const char *list[] = {one, two};
	char path[512];
	playlist_load_paths_ordered(list, 2, 0);
	assert(ytmpage_prepare_track(one) && ytmcache_network_wanted());
	audio_play(one);
	WAIT(progress() > 0.1);
	char codec[32];
	audio_get_stream_codec(codec, sizeof codec);
	assert(!strcmp(codec, aac ? "AAC" : "Opus"));
	// Hold the second range until the first has drained. The cursor must
	// remain stationary, then advance from that point without a new play.
	double frozen = progress();
	for (int i = 0; i < 40; i++) {
		usleep(150000);
		if (progress() == frozen)
			break;
		frozen = progress();
	}
	usleep(200000);
	assert(frozen == progress() && frozen > 1 && audio_get_status() == AUDIO_STATUS_PLAYING);
	stall = false;
	WAIT(progress() > frozen);
	assert(progress() < frozen + 0.5);
	audio_pause();
	WAIT(chunks >= 18);
	usleep(300000);
	double pos = progress();
	usleep(300000);
	assert(progress() == pos);
	audio_resume();
	WAIT(progress() > pos + 0.05);
	audio_seek(50);
	audio_seek(10);
	WAIT(progress() >= 10 && progress() < 11);
	assert(opened == 1 && !held && !ytmcache_downloading_id());
	assert(playlist_next(path, sizeof path) && !strcmp(path, two) && ytmpage_prepare_track(path));
	audio_play(path);
	WAIT(held);
	assert(playlist_prev(path, sizeof path) && !strcmp(path, one) && ytmpage_prepare_track(path));
	audio_play(path);
	WAIT(cancelled == 1 && opened == 1 && progress() > 0.05);
	assert(progress() < 1 && !audio_take_completion());
	audio_seek(79.75);
	WAIT(audio_take_completion());
	assert(!audio_take_completion());
	assert(playlist_next(path, sizeof path) && !strcmp(path, two));
	held = 0;
	audio_play(path);
	WAIT(held);
	audio_stop();
	WAIT(cancelled == 2);
	assert(!audio_take_completion());
	close(fd);
	rmdir(root);
	puts("Direct audio pause/resume, seek, next/prev, single EOF, blocked stop passed");
	return 0;
}
