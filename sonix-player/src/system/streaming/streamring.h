#pragma once
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#define STREAMRING_CAP (1024u * 1024u)
typedef struct streamring streamring;
enum { SR_EOF = 0, SR_EMPTY = -1, SR_ERROR = -2, SR_CANCEL = -3 };
streamring *sr_create(size_t capacity);
void sr_free(streamring *r);	  // after joining users
uint64_t sr_reset(streamring *r); // call before first use
void sr_end(streamring *r, uint64_t gen, int reason);
bool sr_write(streamring *r, uint64_t gen, const void *data, size_t len);
// Positive byte count or SR_*; wait only for first available byte.
int sr_read(streamring *r, uint64_t gen, void *data, size_t len, bool wait);
