#ifndef ZIPREAD_H
#define ZIPREAD_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>

#include "src/system/core/arena.h"

// ---------------------------------------------------------------------------
// One member of a ZIP at a time
//
// Reads the central directory once -- names and offsets, a few dozen bytes per
// entry, in the caller's arena -- so that the caller can read one member at a
// time and an archive is never in memory whole. The self-updater
// (system/device/sonixpkg.c) opens its package with it and inflates the members.
//
// It is written here rather than taken from a library because the player
// already has the expensive half: tinfl, miniz's inflate, which decodes every
// PNG cover on the card (src/system/image/miniz). What a ZIP adds on top of
// inflate is a directory format, and that is a few hundred lines. Linking a
// second copy of inflate -- which is what adding minizip would do -- would cost
// more code than this file is.
//
// What is deliberately missing: writing, encryption, ZIP64 beyond the size
// fields, multi-disk archives, and anything to do with the data descriptor.
// None of it appears in the files the player opens.
// ---------------------------------------------------------------------------

typedef struct {
	uint32_t name_offset; // into the archive's name pool
	uint32_t local_offset; // where the local header sits in the file
	uint32_t comp_size;
	uint32_t uncomp_size;
	uint32_t crc32; // as the directory gives it; the self-updater checks it
	uint16_t method; // 0 stored, 8 deflate; nothing else is accepted
} zipread_entry_t;

typedef struct {
	FILE *file;
	zipread_entry_t *entries;
	uint32_t count;
	char *names; // every name, NUL-separated, in one block
	arena_t *arena; // where the directory lives; NOT owned
} zipread_t;

// Reads the central directory of `path` into `arena`. False when the file is
// not a ZIP, is damaged, or lists more than the reader accepts.
bool zipread_open(zipread_t *zip, const char *path, arena_t *arena);

// Closes the file. The directory dies with the arena, not here.
void zipread_close(zipread_t *zip);

const char *zipread_name(const zipread_t *zip, uint32_t index);

#endif /* ZIPREAD_H */
