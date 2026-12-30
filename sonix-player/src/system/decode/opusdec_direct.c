#if YTM_DIRECT
#include "decode_source.h"
#include "src/system/library/webmogg.h"
#include "src/system/streaming/ytmdirect.h"
#include <opus/opusfile.h>
#include <stdlib.h>
#include <string.h>

typedef struct {
	ytmdirect *worker;
	uint64_t gen, total;
	webmogg_stream_t *parser;
	OggOpusFile *codec;
	webm_index index;
	uint32_t scale, duration;
	uint16_t skip;
	uint8_t prefix[128 * 1024], input[8192], ogg[512 * 1024];
	size_t init, pos, len;
	bool wait, failed;
	int status, first, count;
	short pcm[2048];
} direct_opus;
_Static_assert(sizeof(direct_opus) < 686 * 1024, "Opus staging and index budget");

static bool emit(void *ctx, const uint8_t *data, size_t n) {
	direct_opus *a = ctx;
	if (n > sizeof a->ogg - a->len)
		return false;
	memcpy(a->ogg + a->len, data, n);
	a->len += n;
	return true;
}

static int pull(void *ctx, unsigned char *dst, int size) {
	direct_opus *a = ctx;
	while (a->pos == a->len) {
		if (!a->parser)
			return 0;
		a->pos = a->len = 0;
		int n = yd_read(a->worker, a->gen, a->input, sizeof a->input, a->wait);
		a->status = n;
		if (n < 0)
			return -1;
		if (!n) {
			int err = webmogg_stream_end(a->parser);
			a->parser = NULL;
			if (err) {
				a->status = SR_ERROR;
				return -1;
			}
		} else if (webmogg_stream_feed(a->parser, a->input, n))
			return -1;
	}
	if ((size_t)size > a->len - a->pos)
		size = a->len - a->pos;
	memcpy(dst, a->ogg + a->pos, size);
	a->pos += size;
	return size;
}

static int ready(direct_opus *a, bool wait) {
	if (a->count)
		return a->count;
	a->wait = wait;
	int n = op_read_stereo(a->codec, a->pcm, 2048);
	if (n < 0)
		return a->status == SR_EMPTY || a->status == SR_CANCEL ? a->status : SR_ERROR;
	if (!n && a->parser)
		return SR_ERROR;
	a->first = 0;
	return a->count = n;
}

static void reset(direct_opus *a) {
	if (a->codec)
		op_free(a->codec);
	a->codec = NULL;
	webmogg_stream_end(a->parser);
	a->parser = NULL;
	a->pos = a->len = a->count = 0;
}
static bool start(direct_opus *a, size_t len) {
	reset(a);
	a->parser = webmogg_stream_output(emit, a);
	if (webmogg_stream_feed(a->parser, a->prefix, len))
		return false;
	a->wait = true;
	OpusFileCallbacks cb = {.read = pull};
	a->codec = op_open_callbacks(a, &cb, NULL, 0, NULL);
	if (!a->codec)
		return false;
	a->skip = op_head(a->codec, -1)->pre_skip;
	return ready(a, true) > 0;
}
static bool prime(decode_source *s) {
	direct_opus *a = s->ctx;
	size_t len = 0;
	do {
		if (len == sizeof a->prefix)
			return false;
		int n = yd_read(a->worker, a->gen, a->prefix + len, sizeof a->prefix - len, true);
		if (n <= 0)
			return false;
		len += n;
	} while (!webm_init_length(a->prefix, len, &a->init, &a->scale));
	const ytm_stream_t *info = yd_info(a->worker);
	if (!info || strcmp(info->mime, "audio/opus") || info->duration_secs <= 0 || info->duration_secs > 4294967)
		return false;
	a->total = info->content_length;
	a->index.next = a->init;
	s->duration_ms = a->duration = (uint32_t)info->duration_secs * 1000;
	s->channels = 2;
	s->rate = 48000;
	return start(a, len) && yd_primed(a->worker);
}
static int read_pcm(void *ctx, short *out, int frames, bool wait) {
	direct_opus *a = ctx;
	if (a->failed)
		return SR_ERROR;
	int n = ready(a, wait);
	if (n == SR_ERROR)
		a->failed = true;
	if (n <= 0)
		return n;
	if (n > frames)
		n = frames;
	memcpy(out, a->pcm + 2 * a->first, n * 2 * sizeof(short));
	a->first += n;
	a->count -= n;
	return n;
}
// Fetch only missing cluster headers. Keep the bounded index across seeks.
static bool seek(void *ctx, uint32_t ms) {
	direct_opus *a = ctx;
	uint64_t offset, discard;
	a->failed = true;
	while (!webm_locate(&a->index, a->total, a->duration, ms, a->skip, 250, &offset, &discard)) {
		uint64_t at = a->index.next;
		if (at >= a->total || !(a->gen = yd_seek(a->worker, at)))
			return false;
		size_t len = 0;
		do {
			if (len == sizeof a->input)
				return false;
			int n = yd_read(a->worker, a->gen, a->input + len, sizeof a->input - len, true);
			if (n <= 0)
				return false;
			len += n;
			if (len >= 4 && !memcmp(a->input, "\x1c\x53\xbb\x6b", 4)) { // trailing Cues
				a->total = at;
				break;
			}
		} while (!webm_cluster(&a->index, a->input, len, at, a->total, a->scale));
	}
	a->gen = yd_seek(a->worker, offset);
	if (!a->gen || !start(a, a->init))
		return false;
	while (discard >= (unsigned)a->count) {
		discard -= a->count;
		a->count = 0;
		if (ready(a, true) <= 0)
			return false;
	}
	a->first += discard;
	a->count -= discard;
	a->failed = false;
	return true;
}
static void cancel(void *ctx) { yd_stop(((direct_opus *)ctx)->worker); }
static void release(void *ctx) {
	direct_opus *a = ctx;
	yd_close(a->worker);
	reset(a);
	free(a);
}
bool decoder_open_opus_direct(decode_source *s, ytmdirect *worker, uint64_t generation) {
	if (!worker)
		return false;
	direct_opus *a = calloc(1, sizeof *a);
	if (!a) {
		yd_close(worker);
		return false;
	}
	a->worker = worker;
	a->gen = generation;
	*s = (decode_source){.ctx = a, .prime = prime, .read = read_pcm, .seek = seek, .cancel = cancel, .close = release};
	return decoder_open_source(s);
}
#endif
