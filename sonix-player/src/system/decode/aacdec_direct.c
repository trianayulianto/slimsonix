#if YTM_DIRECT
#include "aacdec.h"
#include "decode_source.h"
#include "src/system/library/mp4adts.h"
#include "src/system/streaming/ytmdirect.h"
#include <stdatomic.h>
#include <stdlib.h>
#include <string.h>

// One fragment batch, not a second ring. In addition to parser staging:
// 256 KiB ADTS, 128 KiB init/index, 8 KiB input and 8 KiB PCM.
typedef struct {
	ytmdirect *worker;
	uint64_t gen, total;
	atomic_bool cancelled;
	mp4adts_stream_t *parser;
	aacdec_t *codec;
	uint8_t prefix[MP4_PREFIX_MAX], input[8192], adts[256 * 1024];
	size_t prefix_len, pos, len;
	short pcm[4096];
	int first, count, rate, channels;
	bool failed;
} direct_aac;
_Static_assert(sizeof(direct_aac) <= 417 * 1024, "Direct AAC staging budget exceeded");

static bool emit(void *ctx, const uint8_t *p, size_t n) {
	direct_aac *a = ctx;
	if (atomic_load(&a->cancelled) || n > sizeof(a->adts) - a->len) return false;
	memcpy(a->adts + a->len, p, n);
	a->len += n;
	return true;
}

static bool restart(direct_aac *a, size_t header) {
	mp4adts_stream_end(a->parser);
	aacdec_close(a->codec);
	a->pos = a->len = a->first = a->count = 0;
	a->parser = mp4adts_stream_output(emit, a);
	a->codec = aacdec_open_adts();
	return a->codec && a->parser && !mp4adts_stream_feed(a->parser, a->prefix, header);
}

// Drain decoder before feeding, including on the last batch.
static int ready(direct_aac *a, bool wait) {
	for (;;) {
		if (atomic_load(&a->cancelled)) return SR_CANCEL;
		if (a->count) return a->count;
		int frames = aacdec_pull(a->codec, a->pcm, 4096);
		if (frames < 0) return SR_ERROR;
		if (frames) {
			int rate = aacdec_sample_rate(a->codec), channels = aacdec_channels(a->codec);
			if (rate <= 0 || channels < 1 || channels > 2 ||
				(a->rate && (rate != a->rate || channels != a->channels))) return SR_ERROR;
			a->rate = rate;
			a->channels = channels;
			a->first = 0;
			a->count = frames;
			continue;
		}
		if (a->pos < a->len) {
			int n = aacdec_fill(a->codec, a->adts + a->pos, a->len - a->pos);
			if (n <= 0) return SR_ERROR;
			a->pos += n;
			continue;
		}
		a->pos = a->len = 0;
		int n = yd_read(a->worker, a->gen, a->input, sizeof a->input, wait);
		if (n == SR_EOF) return mp4adts_complete(a->parser) ? SR_EOF : SR_ERROR;
		if (n < 0) return n;
		if (mp4adts_stream_feed(a->parser, a->input, n)) return SR_ERROR;
	}
}

static bool prime(decode_source *s) {
	direct_aac *a = s->ctx;
	mp4_point point;
	do {
		size_t room = sizeof(a->prefix) - a->prefix_len;
		if (!room) return false;
		int n = yd_read(a->worker, a->gen, a->prefix + a->prefix_len, room < 8192 ? room : 8192, true);
		if (n <= 0) return false;
		a->prefix_len += n;
		const ytm_stream_t *info = yd_info(a->worker);
		if (!info || strcmp(info->mime, "audio/aac")) return false;
		a->total = info->content_length;
	} while (!mp4_locate(a->prefix, a->prefix_len, a->total, 0, 1, &point));
	if (point.duration_ms > UINT32_MAX || !restart(a, a->prefix_len) || ready(a,true) <= 0) return false;
	s->rate = a->rate;
	s->channels = a->channels;
	s->duration_ms = point.duration_ms;
	return yd_primed(a->worker);
}

static int read_pcm(void *ctx, short *out, int frames, bool wait) {
	direct_aac *a = ctx;
	if (a->failed) return SR_ERROR;
	int n = ready(a, wait);
	if (n == SR_ERROR) a->failed = true;
	if (n <= 0) return n;
	if (n > frames) n = frames;
	memcpy(out, a->pcm + a->first * a->channels, n * a->channels * sizeof(short));
	a->first += n;
	a->count -= n;
	return n;
}

static bool seek(void *ctx, uint32_t ms) {
	direct_aac *a = ctx;
	mp4_point p;
	// Rebuild overlap and limiter history before presenting the target.
	uint32_t warm = ms < 1000 ? ms : 1000;
	if (!mp4_locate(a->prefix, a->prefix_len, a->total, ms - warm, a->rate, &p)) return false;
	p.discard += (uint64_t)warm * a->rate / 1000;
	uint64_t gen = yd_seek(a->worker, p.offset);
	if (!gen) return false;
	a->gen = gen;
	a->failed = true;
	if (!restart(a, p.init_len)) return false;
	while (ready(a,true) > 0) {
		if (p.discard < (unsigned)a->count) {
			a->first += p.discard;
			a->count -= p.discard;
			a->failed = false;
			return true;
		}
		p.discard -= a->count;
		a->count = 0;
	}
	return false;
}

static void cancel(void *ctx) {
	direct_aac *a = ctx;
	atomic_store(&a->cancelled, true);
	yd_stop(a->worker);
}

static void release(void *ctx) {
	direct_aac *a = ctx;
	yd_close(a->worker);
	mp4adts_stream_end(a->parser);
	aacdec_close(a->codec);
	free(a);
}

bool decoder_open_aac_direct(decode_source *s, ytmdirect *worker, uint64_t generation) {
	if (!worker) return false;
	direct_aac *a = calloc(1, sizeof(*a));
	if (!a) {
		yd_close(worker);
		return false;
	}
	atomic_init(&a->cancelled, false);
	a->worker = worker;
	a->gen = generation;
	*s = (decode_source){.ctx=a, .prime=prime, .read=read_pcm, .seek=seek, .cancel=cancel, .close=release};
	return decoder_open_source(s);
}
#endif
