#pragma once
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>

// Direct only: at most 512 KiB pending input (+ 64 KiB Ogg page).
#define STREAM_STAGE_MAX (512u * 1024)
// Consume synchronously; false terminates conversion.
typedef bool (*stream_write_fn)(void *, const uint8_t *, size_t);
typedef struct {
	stream_write_fn write;
	void *ctx;
} stream_output;

static inline bool stream_emit(stream_output out, const uint8_t *p, size_t n) {
	return out.write ? out.write(out.ctx, p, n) : fwrite(p, 1, n, out.ctx) == n;
}
