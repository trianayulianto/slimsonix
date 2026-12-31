#define _GNU_SOURCE
#include "src/system/decode/decode.h"
#include "src/system/streaming/ytmdirect.h"
#include "src/system/streaming/ytmrange.h"
#include <assert.h>
#include <math.h>
#include <stdatomic.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/mman.h>
#include <unistd.h>

// Test-only RAM file, shared with ffmpeg and the fake Range endpoint.
static int fd;
static long length;
static atomic_int hold, waiting;
static atomic_long last_seek;

bool ytm_track_stream_op(long track, ytm_stream_t *s, http_op_t *op) {
	assert(track == (hold ? 2 : 1) && op);
	s->kind = YTM_STREAM_FILE;
	strcpy(s->mime, "audio/opus");
	s->content_length = length;
	s->duration_secs = 80;
	return true;
}

bool ytm_track_stream_op_from(long track, ytm_stream_t *s, http_op_t *op, const char *after_client) {
	(void)after_client; // the fake draws the same URL whatever client it is asked from
	return ytm_track_stream_op(track, s, op);
}
const char *ytm_last_stream_client(void) { return "visionos"; }

char *ytm_range(const char *url, const char *agent, long total, long at, size_t n, http_op_t *op, int timeout) {
	(void)url;
	(void)agent;
	(void)timeout;
	assert(total == length);
	if (at % 65536)
		last_seek = at;
	if (hold && at >= 262144) {
		waiting = 1;
		while (!http_op_cancelled(op))
			usleep(1000);
		return NULL;
	}
	char *buf = malloc(n);
	assert(buf && pread(fd, buf, n, at) == (ssize_t)n);
	return buf;
}

static void open_track(decode_source *s) {
	uint64_t gen;
	ytmdirect *d = yd_open(hold ? 2 : 1, &gen);
	assert(d && decoder_open_opus_direct(s, d, gen));
	assert(s->rate == 48000 && s->channels == 2 && s->duration_ms >= 80000);
}

static void *drain(void *ctx) {
	short buf[2048];
	int n;
	do
		n = decoder_source_read(ctx, buf, 1024, true);
	while (n > 0);
	assert(n == SR_CANCEL);
	return NULL;
}

int main(void) {
	if (system("command -v ffmpeg >/dev/null")) {
		puts("SKIP direct Opus integration: needs ffmpeg");
		return 0;
	}
	fd = memfd_create("opus-test", 0);
	assert(fd >= 0);
	char cmd[512];
	snprintf(cmd, sizeof cmd,
			 "ffmpeg -loglevel error -y -f lavfi -i anoisesrc=r=48000:d=80:seed=42 "
			 "-ac 2 -c:a libopus -b:a 160k -cluster_time_limit 1000 -f webm /proc/self/fd/%d",
			 fd);
	assert(!system(cmd));
	length = lseek(fd, 0, SEEK_END);
	assert(length > STREAMRING_CAP);
	decode_source s;
	open_track(&s);
	short *ref = calloc(81 * 48000 * 2, sizeof(short));
	assert(ref);
	int frames = 0, n;
	while ((n = decoder_source_read(&s, ref + frames * 2, 1024, true)) > 0) {
		frames += n;
		assert(frames < 81 * 48000 - 1024);
	}
	assert(n == SR_EOF && frames == 80 * 48000 + 960 - 312);
	uint32_t times[] = {51750, 5500, 79750};
	for (unsigned i = 0; i < 3; i++) {
		last_seek = 0;
		assert(decoder_source_seek(&s, times[i]) && last_seek > 0);
		int at = times[i] * 48;
		short pcm[2048];
		double match[41] = {0}, power = 0, reference[41] = {0};
		for (int j = 0; j < 8; j++) {
			n = decoder_source_read(&s, pcm, 1024, true);
			assert(n > 0);
			if (j >= 4)
				for (int k = 0; k < n * 2; k++) {
					// Compare within 20 ms for cluster timestamp rounding.
					power += (double)pcm[k] * pcm[k];
					for (int lag = -20; lag <= 20; lag++) {
						match[lag + 20] += (double)pcm[k] * ref[2 * at + k + lag * 96];
						reference[lag + 20] += (double)ref[2 * at + k + lag * 96] * ref[2 * at + k + lag * 96];
					}
				}
			at += n;
		}
		int best = 0;
		for (int l = 1; l < 41; l++)
			if (match[l] > match[best])
				best = l;
		double correlation = match[best] / sqrt(power * reference[best]);
		printf("%u ms: PCM correlation %.4f within 20 ms\n", times[i], correlation);
		assert(correlation > 0.9);
	}
	assert(!decoder_source_seek(&s, s.duration_ms));
	short pcm[2048];
	assert(decoder_source_read(&s, pcm, 1024, true) > 0);
	decoder_source_close(&s);
	hold = 1;
	open_track(&s);
	assert(decoder_source_read(&s, pcm, 1024, true) > 0);
	pthread_t reader;
	assert(!pthread_create(&reader, NULL, drain, &s));
	for (int i = 0; i < 2000 && !waiting; i++)
		usleep(1000);
	assert(waiting);
	usleep(50000);
	decoder_source_cancel(&s);
	pthread_join(reader, NULL);
	decoder_source_close(&s);
	free(ref);
	close(fd);
	puts("Direct Opus: linear EOF, three PCM seeks, restart and cancel passed");
}
