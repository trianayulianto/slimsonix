#pragma once
#include "src/system/decode/decode.h"
#if YTM_DIRECT
#include "src/system/streaming/ytmcache.h"
static inline long direct_id(const char *path) { return ytmcache_track_id(path); }
void direct_cancel(void);
void direct_interrupt_seek(void);
void direct_seeking(bool state);
void direct_arm(void);
decoder_t *direct_open(long id);
#else
static inline long direct_id(const char *path) {
	(void)path;
	return 0;
}
static inline void direct_cancel(void) {}
static inline void direct_interrupt_seek(void) {}
static inline void direct_seeking(bool state) { (void)state; }
static inline void direct_arm(void) {}
static inline decoder_t *direct_open(long id) {
	(void)id;
	return NULL;
}
#endif
