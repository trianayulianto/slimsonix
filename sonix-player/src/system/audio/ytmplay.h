#pragma once
#include "src/system/decode/decode.h"
#include "src/system/streaming/ytmcache.h"
#include "src/system/streaming/ytmmode.h"
// The YouTube Music track behind `path` when it is to be played Direct, else 0.
static inline long direct_id(const char *path) { return ytmmode_direct() ? ytmcache_track_id(path) : 0; }
void direct_cancel(void);
void direct_interrupt_seek(void);
void direct_seeking(bool state);
void direct_arm(void);
decoder_t *direct_open(long id, const char *path);
