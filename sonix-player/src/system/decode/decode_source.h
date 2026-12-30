#pragma once
#include "src/system/streaming/streamring.h"

// Signed PCM frame counts: only SR_EOF advances the queue. Single reader;
// cancel may run concurrently. Join reader before closing or reusing storage.
typedef struct decode_source {
	void *ctx;
	uint32_t rate, channels, duration_ms;
	bool (*prime)(struct decode_source *);
	int (*read)(void *, short *pcm, int frames, bool wait);
	bool (*seek)(void *, uint32_t ms); // true only once PCM is ready
	void (*cancel)(void *);
	void (*close)(void *);
} decode_source;

// Takes ownership even on failure. Adapter must provide a close operation.
bool decoder_open_source(decode_source *s);
int decoder_source_read(decode_source *s, short *pcm, int frames, bool wait);
bool decoder_source_seek(decode_source *s, uint32_t ms);
void decoder_source_cancel(decode_source *s);
void decoder_source_close(decode_source *s);

#if YTM_DIRECT
struct ytmdirect;
// Takes ownership of resolved worker, including on failure. Caller retains
// the worker pointer for yd_stop during blocking open (synchronize lifetime).
bool decoder_open_aac_direct(decode_source *s, struct ytmdirect *worker, uint64_t generation);
bool decoder_open_opus_direct(decode_source *s, struct ytmdirect *worker, uint64_t generation);
#endif
