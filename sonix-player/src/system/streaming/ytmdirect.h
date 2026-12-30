#pragma once
#include "streamring.h"
#include "ytm.h"
// One instance per track. Only the producer touches the resolved URLs.
// Startup incl. resolver 20s; each validated chunk 5s; three retries
// (250ms waits), at most 10s from first failure. No timer during backpressure.
// Ring 1 MiB + one 64 KiB range (+ sentinel and NUL); resolver responses
// retain YTM_BODY_LIMIT (6 MiB each, before audio), excluding parser/TLS.
typedef struct ytmdirect ytmdirect;
ytmdirect *yd_open(long track, uint64_t *generation);
bool yd_primed(ytmdirect *d); // once, after decoding first PCM
// Immutable until close. NULL until resolved. Dispatch by mime, never path.
const ytm_stream_t *yd_info(ytmdirect *d);
uint64_t yd_seek(ytmdirect *d, long source_offset); // 0 on rejection
int yd_read(ytmdirect *d, uint64_t gen, void *buf, size_t len, bool wait);
void yd_stop(ytmdirect *d);	 // wakes readers and producer
void yd_close(ytmdirect *d); // after readers have exited
const ytm_stream_t *yd_wait_info(ytmdirect *d, void (*detach)(void));
void yd_seek_interrupted(ytmdirect *d, bool interrupted);
