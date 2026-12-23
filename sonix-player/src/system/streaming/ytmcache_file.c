#include "ytmcache_internal.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <unistd.h>

#include "src/system/core/lang.h"
#include "src/system/decode/growfile.h"

// The FILE shape of the YouTube Music cache: one track as a single ranged URL,
// downloaded a chunk at a time and unwrapped into the cache file as it arrives.
// The buffer is the chunk plus whatever a remuxer needs to finish one fragment:
// never the whole song, which is what used to hold playback back until the last
// byte landed.

// Small enough that the first fragment arrives quickly, large enough that a
// song's dozens of fragments cost a handful of requests rather than hundreds.
#define YTM_RANGE_CHUNK (512L * 1024L)

// A few seconds of music in hand before the decoder is allowed to start, and a
// floor so a slow network's first hiccup does not stop playback right after it
// starts. The seconds figure is turned into bytes from the track's own size and
// duration, because half a megabyte is twelve seconds of one track and four of
// another.
#define YTM_STREAM_HEAD_SECS 12
#define YTM_STREAM_HEAD_BYTES (256L * 1024L)

// A remuxer that has taken this much input and still produced nothing is not
// going to: refuse it rather than let the bounded buffer grow into the song.
#define YTM_STREAM_GUARD_BYTES (16L * 1024L * 1024L)

#define YTM_START_TIMEOUT_SECS 40
#define YTM_START_ATTEMPTS 3

// Once playback starts, three quick failures can use up all retries in
// 750 ms while there is still plenty of audio on the card. Keep the same
// writer and remuxer alive through a short outage. A silent socket should
// give way to a fresh connection before the initial reserve runs out.
#define YTM_REFILL_IDLE_SECS 5
#define YTM_REFILL_RETRY_MS 30000

// The download turn serializes FILE requests. A track change can wake a
// blocked request without waiting for its socket timeout.
static http_op_t range_op = {.mutex = PTHREAD_MUTEX_INITIALIZER, .active_fd = -1};

void ytmcache_cancel_range(void) { http_op_cancel(&range_op); }

static long long monotonic_ms(void) {
	struct timespec now;
	clock_gettime(CLOCK_MONOTONIC, &now);
	return (long long)now.tv_sec * 1000 + now.tv_nsec / 1000000;
}

// Only hand a complete range to the remuxer. A retry must neither rewind the
// output file nor feed the beginning of a broken response twice.
static bool fetch_range(download_t *d, long from, long to, bool refill, char **piece, size_t *piece_len) {
	char headers[400];
	snprintf(headers, sizeof(headers), "%s%s%sRange: bytes=%ld-%ld\r\n", d->stream.user_agent[0] ? "User-Agent: " : "",
			 d->stream.user_agent, d->stream.user_agent[0] ? "\r\n" : "", from, to);
	http_req_t req = {0};
	req.extra_headers = headers;
	req.allow_empty_body = true; // so a 206 counts as the success it is
	req.op = &range_op;
	size_t expected = (size_t)(to - from + 1);
	int timeout = refill ? YTM_REFILL_IDLE_SECS : YTM_START_TIMEOUT_SECS;
	long long retry_until = 0;
	// A 403 here is not a network failure: googlevideo refuses this signed
	// URL past the prefix it was issued for (a fresh visitor's URL served
	// only its first ~1 MB and refused every later range). Retrying the
	// same URL cannot help, but a newly minted one is a new draw. Bounded,
	// and only accepted when it describes the same file already playing.
	int remints_left = 3;
	http_op_clear(&range_op);
	for (int attempt = 1; ; attempt++) {
		if (ytmcache_current_generation() != d->generation || http_op_cancelled(&range_op)) {
			return false;
		}
		int status = 0;
		bool ok = http_request(d->stream.url, &req, piece, piece_len, expected + 1, timeout, &status);
		if (ytmcache_current_generation() != d->generation) {
			free(*piece);
			return false;
		}
		bool whole = status == 200 && from == 0 && to + 1 == d->input_total;
		if (ok && (status == 206 || whole) && *piece && *piece_len == expected) {
			return true;
		}
		const char *why = http_last_error();
		fprintf(stderr, "ytmcache: %ld range %ld-%ld attempt %d failed (HTTP %d, %zu bytes)%s%s\n",
				d->track_id, from, to, attempt, status, *piece_len, why && why[0] ? ": " : "", why ? why : "");
		free(*piece);
		*piece = NULL;
		*piece_len = 0;
		if (status == 403 && remints_left > 0) {
			remints_left--;
			ytm_stream_t *fresh = malloc(sizeof(*fresh)); // kilobytes of signed URLs: not for a small stack
			bool reminted = fresh && ytm_track_stream(d->track_id, fresh, NULL) && fresh->kind == YTM_STREAM_FILE &&
							strcmp(fresh->mime, d->stream.mime) == 0 && fresh->content_length == d->input_total;
			if (reminted) {
				fprintf(stderr, "ytmcache: %ld range %ld-%ld got 403, re-minted the stream URL (%d left)\n",
						d->track_id, from, to, remints_left);
				snprintf(d->stream.url, sizeof(d->stream.url), "%s", fresh->url);
				snprintf(d->stream.user_agent, sizeof(d->stream.user_agent), "%s", fresh->user_agent);
				free(fresh);
				if (ytmcache_current_generation() != d->generation || http_op_cancelled(&range_op)) {
					return false;
				}
				continue; // same range, fresh URL, no backoff spent on the old one
			}
			free(fresh);
		}
		bool transient = status <= 0 || status == 206 || whole || status == 408 || status == 429 || status >= 500;
		int delay_ms = attempt * 250;
		if (delay_ms > 2000) {
			delay_ms = 2000;
		}
		bool exhausted = attempt >= YTM_START_ATTEMPTS;
		if (refill) {
			long long now = monotonic_ms();
			if (attempt == 1) {
				// A slow first transfer is not time spent recovering from it.
				retry_until = now + YTM_REFILL_RETRY_MS;
			}
			exhausted = now + delay_ms > retry_until;
		}
		if (!transient || exhausted) {
			ytmcache_set_error(why && why[0] ? why : tr("ytm_cannot_reach_ytm"));
			return false;
		}
		for (int ms = 0; ms < delay_ms && !http_op_cancelled(&range_op); ms += 50) {
			usleep(50 * 1000);
		}
	}
}

// How much output to have before the decoder may start. Fixed floor, raised to
// a dozen seconds of this track when its size and duration are known.
long ytmcache_prebuffer_target(const download_t *d, int duration_secs) {
	long want = YTM_STREAM_HEAD_BYTES;
	if (d->input_total > 0 && duration_secs > 0) {
		long per_sec = d->input_total / duration_secs;
		long floor_bytes = per_sec * YTM_STREAM_HEAD_SECS;
		if (floor_bytes > want) {
			want = floor_bytes;
		}
	}
	if (d->input_total > 0 && want > d->input_total) {
		want = d->input_total;
	}
	return want;
}

// Downloads until `until` bytes of OUTPUT are on the card (or the whole track,
// with until == 0), feeding each chunk to the remuxer. `*finished` is set when
// the last input byte arrived.
bool ytmcache_pump_file(download_t *d, long until, bool *finished) {
	*finished = false;

	if (d->input_total <= 0) {
		ytmcache_set_error(tr("ytm_no_track_address"));
		return false;
	}

	// Only the background pump enters with a prebuffer already on disk.
	bool refill = until == 0 && d->done > 0;
	for (;;) {
		if (until != 0 && d->done >= until) {
			return true; // prebuffered enough: the rest may continue elsewhere
		}
		if (d->input_done >= d->input_total) {
			*finished = true;
			return true;
		}
		long from = d->input_done;
		long to = from + YTM_RANGE_CHUNK - 1;
		if (to >= d->input_total) {
			to = d->input_total - 1;
		}

		char *piece = NULL;
		size_t piece_len = 0;
		if (!fetch_range(d, from, to, refill, &piece, &piece_len)) {
			return false;
		}

		if (d->file_mode == 0) {
			mp4adts_result_t r = mp4adts_stream_feed(d->adts, (const uint8_t *)piece, piece_len);
			free(piece);
			if (r == MP4ADTS_NOT_FRAGMENTED) {
				d->fallback_m4a = true;
				return false;
			}
			if (r != MP4ADTS_OK) {
				ytmcache_set_error(r == MP4ADTS_WRITE_FAILED ? tr("card_write_failed") : tr("ytm_format_unsupported"));
				return false;
			}
		} else if (d->file_mode == 1) {
			webmogg_result_t r = webmogg_stream_feed(d->webm, (const uint8_t *)piece, piece_len);
			free(piece);
			if (r != WEBMOGG_OK) {
				ytmcache_set_error(r == WEBMOGG_WRITE_FAILED ? tr("card_write_failed") : tr("ytm_format_unsupported"));
				return false;
			}
		} else {
			// Ordinary MP4 fallback: the bytes are the file.
			if (fwrite(piece, 1, piece_len, d->f) != piece_len) {
				fprintf(stderr, "ytmcache: write failed (card full?)\n");
				free(piece);
				return false;
			}
			free(piece);
		}

		d->input_done += (long)piece_len;

		// Push out what was written before announcing it: without the fflush a
		// reader would go looking on the card for bytes still sitting in the
		// stdio buffer.
		if (fflush(d->f) != 0 || (d->done = ftell(d->f)) < 0) {
			ytmcache_set_error(tr("card_write_failed"));
			return false;
		}
		growfile_progress(d->path, d->done);

		if (d->done == 0 && d->input_done > YTM_STREAM_GUARD_BYTES) {
			fprintf(stderr, "ytmcache: %ld took %ld KB with no audio produced\n", d->track_id, d->input_done / 1024);
			ytmcache_set_error(tr("ytm_format_unsupported"));
			return false;
		}
	}
}
