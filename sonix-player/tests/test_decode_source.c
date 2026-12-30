#include <assert.h>
#include "src/system/decode/decode.h"

static int result, closed;
static bool prime(decode_source *s) { return s->rate != 0; }
static int pull(void *ctx, short *pcm, int n, bool wait) {
	(void)ctx; (void)pcm; (void)n; (void)wait;
	return result;
}
static bool seek(void *ctx, uint32_t ms) { (void)ctx; return ms == 500; }
static void cancel(void *ctx) { (void)ctx; result = SR_CANCEL; }
static void release(void *ctx) { (void)ctx; closed++; }

int main(void) {
	short pcm[2];
	decode_source fake = {NULL,48000,2,1000,prime,pull,seek,cancel,release};
	decode_source s = fake;
	assert(decoder_open_source(&s));
	int advances = 0;
	for (result = SR_ERROR; result <= 1; result++) {
		int n = decoder_source_read(&s,pcm,1,false);
		assert(n == result);
		advances += n == SR_EOF;
	}
	assert(advances == 1 && decoder_source_seek(&s,500) && !decoder_source_seek(&s,1000));
	decoder_source_cancel(&s);
	assert(decoder_source_read(&s,pcm,1,true) == SR_CANCEL);
	decoder_source_close(&s);
	decoder_source_close(&s);
	assert(closed == 1);
	fake.rate = 0;
	assert(!decoder_open_source(&fake));
	decoder_source_close(&fake);
	assert(closed == 2);
}
