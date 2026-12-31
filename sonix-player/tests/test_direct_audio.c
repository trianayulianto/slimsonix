#include "src/gui/streaming/ytmpage.h"
#include "src/system/audio/audio.h"
#include "src/system/playback/playlist.h"
#include "src/system/streaming/ytmcache.h"
#include "src/system/streaming/ytmmode.h"
#include "src/system/streaming/ytmrange.h"
#include <assert.h>
#include <stdatomic.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/mman.h>
#include <unistd.h>
#include "src/system/streaming/ytmdirect.h"
#include <alsa/asoundlib.h>

// Exercise the AP80 skip policy on the host's null PCM.
static atomic_int closes;
static atomic_bool switching;
snd_pcm_state_t __real_snd_pcm_state(snd_pcm_t *);
snd_pcm_state_t __wrap_snd_pcm_state(snd_pcm_t *pcm) {
	return switching ? SND_PCM_STATE_RUNNING : __real_snd_pcm_state(pcm);
}
bool __wrap_alsa_board_is_es9219(void) { return switching; }
const char *__wrap_snd_pcm_name(snd_pcm_t *pcm) {
	(void)pcm;
	return switching ? "default" : "null";
}
int __real_snd_pcm_close(snd_pcm_t *pcm);
int __wrap_snd_pcm_close(snd_pcm_t *pcm) {
	int rc = __real_snd_pcm_close(pcm);
	if (!rc) closes++;
	return rc;
}

static atomic_int scans;
static atomic_bool between, resume_scan, rejected, fail_seek;
uint64_t __real_yd_seek(ytmdirect *, long);
uint64_t __wrap_yd_seek(ytmdirect *d, long at) {
	if (atomic_exchange(&fail_seek, false)) return 0;
	if (++scans == 2 && !resume_scan) {
		between = true;
		while (!resume_scan) usleep(1000);
		assert(!__real_yd_seek(d, at));
		rejected = true;
		return 0;
	}
	return __real_yd_seek(d, at);
}
static int fd;
static atomic_bool intercept, paced;
int __real_usleep(useconds_t);
int __wrap_usleep(useconds_t delay) {
	if (delay > 1000 && delay != 10000 && intercept) {
		paced = true;
		while (intercept) __real_usleep(1000);
	}
	return __real_usleep(delay);
}
static bool aac;
static atomic_bool stall = true;
static long length;
static atomic_int held, cancelled, opened, chunks;
#include <netdb.h>
static atomic_int release_dns, returned;
int __real_getaddrinfo(const char *, const char *, const struct addrinfo *, struct addrinfo **);
int __wrap_getaddrinfo(const char *host, const char *port, const struct addrinfo *h, struct addrinfo **r) {
	if (!strcmp(host, "held.invalid")) {
		held = 1;
		while (!release_dns) usleep(1000);
		returned++;
		return EAI_FAIL;
	}
	return __real_getaddrinfo(host, port, h, r);
}
bool __wrap_ytm_track_stream_op(long id, ytm_stream_t *s, http_op_t *op) {
	opened = id;
	if (id == 2) {
		http_req_t req = {.op = op};
		char *body = NULL;
		size_t size;
		int status;
		assert(!http_request("http://held.invalid/", &req, &body, &size, 10, 5, &status));
		assert(http_op_cancelled(op));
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
	if (between && !rejected) assert(at != 0);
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
	ytmmode_activate(true);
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
	scans = 0;
	resume_scan = aac;
	audio_seek(50);
	if (!aac) {
		WAIT(between);
		// Hold the seek across a full player poll. The preview stays fixed,
		// but clients saving the actual playback position never see it.
		double actual;
		assert(audio_get_progress_with_preview(&actual, NULL) == 50 && actual < 10);
		usleep(550000);
		assert(audio_get_progress_with_preview(&actual, NULL) == 50 && actual < 10);
	}
	audio_seek(10);
	if (!aac) assert(audio_get_progress_with_preview(NULL, NULL) == 10);
	resume_scan = true;
	WAIT(progress() >= 10 && progress() < 11);
	assert(audio_get_progress_with_preview(NULL, NULL) < 0);
	if (!aac) assert(rejected);
	double before_failure = progress();
	fail_seek = true;
	audio_seek(40);
	WAIT(!fail_seek && audio_get_progress_with_preview(NULL, NULL) < 0 && progress() > before_failure);
	assert(progress() < before_failure + 2 && audio_get_status() == AUDIO_STATUS_PLAYING);
	assert(opened == 1 && !held && !ytmcache_downloading_id());
	assert(playlist_next(path, sizeof path) && !strcmp(path, two) && ytmpage_prepare_track(path));
	intercept = true;
	WAIT(paced);
	int before_skip = closes;
	switching = true;
	audio_play(path);
	intercept = false;
	WAIT(held);
	assert(closes > before_skip);
	switching = false;
	assert(progress() == 0);
	assert(playlist_prev(path, sizeof path) && !strcmp(path, one) && ytmpage_prepare_track(path));
	audio_play(path);
	WAIT(cancelled == 1 && opened == 1 && progress() > 0.05);
	assert(progress() < 1 && !audio_take_completion() && !returned);
	release_dns = 1;
	WAIT(returned == 1);
	release_dns = 0;
	audio_seek(79.75);
	WAIT(audio_take_completion());
	assert(!audio_take_completion());
	assert(playlist_next(path, sizeof path) && !strcmp(path, two));
	held = 0;
	audio_play(path);
	WAIT(held);
	assert(progress() == 0);
	audio_stop();
	WAIT(cancelled == 2);
	assert(returned == 1);
	release_dns = 1;
	WAIT(returned == 2);
	assert(!audio_take_completion());
	close(fd);
	rmdir(root);
	puts("Direct audio pause/resume, seek, next/prev, single EOF, blocked stop passed");
	return 0;
}
