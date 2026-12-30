#include "src/system/streaming/ytmdirect.h"
#include "src/system/streaming/ytmrange.h"
#include <assert.h>
#include <stdatomic.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
static atomic_int jump, requests, held;
static int mode, resolves;
int __real_clock_gettime(clockid_t, struct timespec *);
int __wrap_clock_gettime(clockid_t id, struct timespec *t) {
	int rc = __real_clock_gettime(id, t);
	if (id == CLOCK_MONOTONIC)
		t->tv_sec += jump;
	return rc;
}
bool ytm_track_stream_op(long track, ytm_stream_t *s, http_op_t *op) {
	assert(track == 42 && op);
	if (mode >= 5 && mode <= 7) jump = 17;
	int r = ++resolves;
	// Mode 8: the first re-mint draws another limited URL ("stale"); only
	// the second one is usable. Every other mode gets a good URL at once.
	strcpy(s->url, r == 1 ? "original" : (mode == 8 && r == 2 ? "stale" : "fresh"));
	s->kind = YTM_STREAM_FILE;
	strcpy(s->mime, "audio/opus");
	s->content_length = 65540;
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
	assert(total == 65540 && timeout == 5);
	int i = ++requests;
	if (mode >= 5 && mode <= 7 && i <= 2) jump = i == 1 ? 18 : (mode == 6 ? 21 : 19);
	if (mode == 0) {
		assert(at == (i == 1 ? 0 : 65536));
		if (i >= 2 && !strcmp(url, "original"))
			return NULL;
	}
	if (mode == 8) {
		if (i >= 2 && (!strcmp(url, "original") || !strcmp(url, "stale")))
			return NULL;
	}
	if (mode == 1) {
		if (i == 2)
			jump = 11;
		return NULL;
	}
	if (mode == 2 && at != 65539) {
		held++;
		while (!http_op_cancelled(op))
			usleep(1000);
		if (at == 4)
			return NULL;
	}
	if (mode == 3) {
		held++;
		while (!http_op_cancelled(op))
			usleep(1000);
		return NULL;
	}
	if (mode == 4)
		return NULL;
	char *buf = malloc(n);
	memset(buf, at % 256, n);
	return buf;
}
int main(void) {
	char buf[65536];
	uint64_t g;
	for (mode = 0; mode <= 8; mode++) {
		resolves = jump = requests = held = 0;
		ytmdirect *d = yd_open(42, &g);
		assert(d);
		if (mode >= 5 && mode <= 7) {
			assert(yd_read(d, g, buf, sizeof buf, true) == 65536);
			assert(yd_read(d, g, buf, sizeof buf, true) == (mode == 6 ? SR_ERROR : 4));
			if (mode == 7) jump = 21; // slow decode
			assert(yd_primed(d) == (mode == 5));
			if (mode == 5) {
				jump = 30;
				g = yd_seek(d, 65536);
				assert(yd_read(d, g, buf, sizeof buf, true) == 4);
			}
		}
		if (mode == 0) {
			assert(yd_read(d, g, buf, sizeof buf, true) == 65536);
			assert(yd_read(d, g, buf, sizeof buf, true) == 4);
			assert(yd_read(d, g, buf, 1, true) == SR_EOF && requests == 4 && resolves == 2);
			assert(!strcmp(yd_info(d)->url, "original"));
			assert(!strcmp(yd_info(d)->mime, "audio/opus"));
		}
		if (mode == 1) {
			// The clock jump at request 2 expires the recovery window.
			assert(yd_read(d, g, buf, 1, true) == SR_ERROR && requests == 2 && resolves == 1);
		}
		if (mode == 8) {
			assert(yd_read(d, g, buf, sizeof buf, true) == 65536);
			assert(yd_read(d, g, buf, sizeof buf, true) == 4);
			assert(yd_read(d, g, buf, 1, true) == SR_EOF && requests == 6 && resolves == 3);
			assert(!strcmp(yd_info(d)->url, "original"));
		}
		if (mode == 2) {
			while (!held)
				usleep(1000);
			uint64_t first = yd_seek(d, 4);
			while (held < 2)
				usleep(1000);
			uint64_t second = yd_seek(d, 65539);
			assert(yd_read(d, g, buf, 1, true) == SR_CANCEL);
			assert(yd_read(d, first, buf, 1, true) == SR_CANCEL);
			assert(yd_read(d, second, buf, 1, true) == 1 && buf[0] == 3);
			assert(yd_read(d, second, buf, 1, true) == SR_EOF);
		}
		if (mode >= 3 && mode <= 4) {
			while (!requests)
				usleep(1000);
			usleep(10000);
			yd_stop(d);
			assert(yd_read(d, g, buf, 1, true) == SR_CANCEL);
		}
		yd_close(d);
		if (mode >= 3 && mode <= 4)
			assert(requests == 1);
	}
}
