// Script the last range of a prebuffered file. The raw fallback makes the
// bytes reaching the writer observable without needing an encoded fixture.
#include <assert.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <unistd.h>

#include "src/system/streaming/ytmcache_internal.h"

static unsigned generation;
static int calls;
static int elapsed_ms;
static enum { RECOVER, OUTAGE, SLOW_DROP, STALLED, EXHAUST, STARTUP, DENIED, REMINT, CANCEL, CANCEL_WAIT } scenario;

// Reproduce a Wi-Fi outage without sleeping through it in the host test.
int __wrap_clock_gettime(clockid_t id, struct timespec *ts) {
	assert(id == CLOCK_MONOTONIC);
	ts->tv_sec = elapsed_ms / 1000;
	ts->tv_nsec = (elapsed_ms % 1000) * 1000000L;
	return 0;
}

int __wrap_usleep(useconds_t us) {
	elapsed_ms += (int)(us / 1000);
	if (scenario == CANCEL_WAIT && elapsed_ms == 1000) {
		generation++;
		ytmcache_cancel_range();
	}
	return 0;
}

// Only REMINT scripts a successful re-mint; every other scenario keeps the
// old behaviour (DENIED still fails on the first 403).
bool ytm_stream_again(long id, ytm_stream_t *stream) {
	(void)id;
	if (scenario != REMINT) {
		return false;
	}
	snprintf(stream->url, sizeof(stream->url), "http://fake/99");
	snprintf(stream->user_agent, sizeof(stream->user_agent), "fake-agent");
	return true;
}

unsigned ytmcache_current_generation(void) { return generation; }
void ytmcache_set_error(const char *what) { (void)what; }
const char *tr(const char *key) { return key; }
const char *http_last_error(void) { return NULL; }

bool http_request(const char *url, const http_req_t *req, char **out, size_t *len, size_t limit, int timeout,
				  int *status) {
	assert(limit >= 4 && req->op && !http_op_cancelled(req->op));
	assert(strstr(req->extra_headers, "Range: bytes=4-7\r\n"));
	assert(*out == NULL && *len == 0);
	calls++;
	assert(calls <= 30);
	if (scenario == SLOW_DROP && calls == 1) {
		// A slow response kept delivering bytes until it was cut short.
		elapsed_ms += 32000;
		*status = 206;
		return false;
	}
	if (scenario == STALLED) {
		assert(timeout > 0 && timeout < 12);
		elapsed_ms += timeout * 1000;
		*status = 0;
		return false;
	}
	// The new address is asked for as the client it was issued to.
	assert(scenario != REMINT || calls == 1 ||
		   (!strcmp(url, "http://fake/99") && strstr(req->extra_headers, "User-Agent: fake-agent\r\n")));
	if (scenario == REMINT && calls == 1) {
		*status = 403;
		return false;
	}
	if (scenario == DENIED || scenario == EXHAUST || scenario == STARTUP || scenario == CANCEL_WAIT ||
		(scenario == OUTAGE && elapsed_ms < 4000) || (scenario == RECOVER && calls == 1)) {
		*status = scenario == DENIED ? 403 : 503;
		return false;
	}
	if (scenario == CANCEL) {
		// A late success after Next must not be committed to the old file.
		generation++;
		ytmcache_cancel_range();
	}
	*status = 206;
	*out = strdup(scenario == RECOVER && calls == 2 ? "xx" : "tail");
	*len = strlen(*out);
	return true;
}

static void check(bool success) {
	calls = 0;
	elapsed_ms = 0;
	download_t d = {.file_mode = 2, .generation = generation, .input_total = 8, .input_done = 4, .done = 4};
	d.f = tmpfile();
	assert(d.f && fwrite("head", 1, 4, d.f) == 4);
	bool finished;
	assert(ytmcache_pump_file(&d, scenario == STARTUP ? 8 : 0, &finished) == success);
	assert(finished == success);
	assert(d.input_done == (success ? 8 : 4) && d.done == d.input_done);
	rewind(d.f);
	char actual[10] = {0};
	assert(fread(actual, 1, sizeof(actual), d.f) == (size_t)d.done);
	assert(!strcmp(actual, success ? "headtail" : "head"));
	fclose(d.f);
}

int main(void) {
	scenario = CANCEL;
	check(false);
	assert(calls == 1);
	scenario = RECOVER;
	check(true);
	assert(calls == 3);
	scenario = OUTAGE;
	check(true);
	assert(elapsed_ms >= 4000 && elapsed_ms < 6000);
	scenario = SLOW_DROP;
	check(true);
	assert(calls == 2);
	scenario = CANCEL_WAIT;
	check(false);
	assert(elapsed_ms == 1000);
	scenario = EXHAUST;
	check(false);
	assert(elapsed_ms >= 27000 && elapsed_ms <= 30000);
	scenario = STALLED;
	check(false);
	assert(elapsed_ms >= 27000 && elapsed_ms <= 35000);
	scenario = STARTUP;
	check(false);
	assert(calls == 3 && elapsed_ms == 750);
	scenario = DENIED;
	check(false);
	assert(calls == 1);
	scenario = REMINT;
	check(true);
	assert(calls == 2);
	puts("ytmcache file: OK");
	return 0;
}
