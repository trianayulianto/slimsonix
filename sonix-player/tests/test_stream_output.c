#define _GNU_SOURCE
#include <assert.h>
#include <string.h>
#include "src/system/library/mp4adts.h"
#include "src/system/library/webmogg.h"
#include "stream_silence.h" // ffmpeg anullsrc, 50ms fragmented AAC and WebM Opus

static uint8_t ref[4096];
static bool compare(void *ctx, const uint8_t *p, size_t n) {
	size_t *at = ctx;
	if (!at) return false;
	assert(n <= sizeof(ref) - *at && !memcmp(ref + *at, p, n));
	*at += n;
	return true;
}

int main(void) {
	FILE *file = fmemopen(ref, sizeof(ref), "wb");
	assert(file && !mp4adts_convert(silence_mp4, sizeof silence_mp4, file, NULL));
	size_t expected = ftell(file), at = 0;
	fclose(file);
	mp4adts_stream_t *a = mp4adts_stream_output(compare, &at);
	for (size_t i = 0; i < sizeof silence_mp4; i++) assert(!mp4adts_stream_feed(a, silence_mp4+i, 1));
	assert(at && at == expected);
	assert(mp4adts_stream_feed(a, NULL, STREAM_STAGE_MAX+1) == MP4ADTS_BROKEN);
	mp4adts_stream_end(a);
	a = mp4adts_stream_output(compare, NULL);
	assert(mp4adts_stream_feed(a, silence_mp4, sizeof silence_mp4) == MP4ADTS_WRITE_FAILED);
	mp4adts_stream_end(a);

	file = fmemopen(ref, sizeof(ref), "wb");
	assert(file && !webmogg_convert(silence_webm, sizeof silence_webm, file, NULL));
	expected = ftell(file);
	fclose(file);
	at = 0;
	webmogg_stream_t *w = webmogg_stream_output(compare, &at);
	for (size_t i = 0; i < sizeof silence_webm; i++) assert(!webmogg_stream_feed(w, silence_webm+i, 1));
	assert(at < expected && !webmogg_stream_end(w) && at == expected);
	w = webmogg_stream_output(compare, NULL);
	assert(webmogg_stream_feed(w, silence_webm, sizeof silence_webm) == WEBMOGG_WRITE_FAILED);
	assert(webmogg_stream_end(w) == WEBMOGG_WRITE_FAILED);
	w = webmogg_stream_output(compare, NULL);
	assert(webmogg_stream_feed(w, NULL, STREAM_STAGE_MAX+1) == WEBMOGG_BROKEN);
	assert(webmogg_stream_end(w) == WEBMOGG_BROKEN);
}
