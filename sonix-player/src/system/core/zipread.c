#include "zipread.h"

#include <stdlib.h>
#include <string.h>

// The end-of-central-directory record, and how far back from the end of the
// file it may sit. It is 22 bytes plus a comment of up to 64 KB; most files
// have none, but reading the last 66 KB costs one seek and removes the question.
#define EOCD_SIGNATURE 0x06054b50u
#define EOCD_MIN 22u
#define EOCD_SEARCH (66u * 1024u)

#define CDH_SIGNATURE 0x02014b50u
#define CDH_MIN 46u

// What this refuses to open at all: the numbers exist so that a damaged file
// cannot ask for an arena the size of the card.
#define ZIP_MAX_ENTRIES 8192u
#define ZIP_MAX_DIRECTORY (4u * 1024u * 1024u)

static uint16_t read16(const uint8_t *p) { return (uint16_t)(p[0] | (p[1] << 8)); }

static uint32_t read32(const uint8_t *p) {
	return (uint32_t)p[0] | ((uint32_t)p[1] << 8) | ((uint32_t)p[2] << 16) | ((uint32_t)p[3] << 24);
}

static bool read_at(FILE *f, long offset, void *into, size_t size) {
	return fseek(f, offset, SEEK_SET) == 0 && fread(into, 1, size, f) == size;
}

// Finds the end-of-central-directory record by scanning backwards for its
// signature. Backwards because a stored file could contain those four bytes,
// and the real record is the last one.
static bool find_eocd(FILE *f, long file_size, uint32_t *count, uint32_t *dir_size, uint32_t *dir_offset) {
	size_t window = (size_t)(file_size < (long)EOCD_SEARCH ? file_size : (long)EOCD_SEARCH);
	if (window < EOCD_MIN) {
		return false;
	}

	uint8_t *tail = malloc(window);
	if (!tail) {
		return false;
	}
	if (!read_at(f, file_size - (long)window, tail, window)) {
		free(tail);
		return false;
	}

	bool found = false;
	for (size_t back = EOCD_MIN; back <= window; back++) {
		const uint8_t *p = tail + window - back;
		if (read32(p) != EOCD_SIGNATURE) {
			continue;
		}
		*count = read16(p + 10);
		*dir_size = read32(p + 12);
		*dir_offset = read32(p + 16);
		found = true;
		break;
	}

	free(tail);
	return found;
}

bool zipread_open(zipread_t *zip, const char *path, arena_t *arena) {
	memset(zip, 0, sizeof(*zip));
	zip->arena = arena;

	zip->file = fopen(path, "rb");
	if (!zip->file) {
		return false;
	}
	if (fseek(zip->file, 0, SEEK_END) != 0) {
		zipread_close(zip);
		return false;
	}
	long file_size = ftell(zip->file);
	if (file_size < (long)EOCD_MIN) {
		zipread_close(zip);
		return false;
	}

	uint32_t count = 0, dir_size = 0, dir_offset = 0;
	if (!find_eocd(zip->file, file_size, &count, &dir_size, &dir_offset)) {
		zipread_close(zip);
		return false;
	}
	if (count == 0 || count > ZIP_MAX_ENTRIES || dir_size > ZIP_MAX_DIRECTORY ||
		(long)dir_offset + (long)dir_size > file_size) {
		zipread_close(zip);
		return false;
	}

	// The whole directory at once: it is small, and walking it with one read
	// per entry would be a few hundred seeks on a microSD.
	uint8_t *dir = malloc(dir_size);
	if (!dir) {
		zipread_close(zip);
		return false;
	}
	if (!read_at(zip->file, (long)dir_offset, dir, dir_size)) {
		free(dir);
		zipread_close(zip);
		return false;
	}

	zip->entries = arena_calloc(arena, count, sizeof(zipread_entry_t));
	// One block for every name, so an archive with two hundred members is one
	// allocation and not two hundred. dir_size bounds it: a name cannot be
	// longer than the record that holds it.
	zip->names = arena_alloc(arena, dir_size + 1u);
	if (!zip->entries || !zip->names) {
		free(dir);
		zipread_close(zip);
		return false;
	}

	uint32_t name_used = 0;
	uint32_t kept = 0;
	size_t at = 0;
	for (uint32_t i = 0; i < count && at + CDH_MIN <= dir_size; i++) {
		const uint8_t *h = dir + at;
		if (read32(h) != CDH_SIGNATURE) {
			break;
		}
		uint16_t method = read16(h + 10);
		uint32_t crc = read32(h + 16);
		uint32_t comp = read32(h + 20);
		uint32_t uncomp = read32(h + 24);
		uint16_t name_len = read16(h + 28);
		uint16_t extra_len = read16(h + 30);
		uint16_t comment_len = read16(h + 32);
		uint32_t local = read32(h + 42);

		size_t record = CDH_MIN + (size_t)name_len + extra_len + comment_len;
		if (at + record > dir_size) {
			break;
		}

		// A directory entry, or something this cannot decompress. Skipped
		// rather than refused: one odd member does not spoil the rest.
		bool usable = name_len > 0 && h[CDH_MIN + name_len - 1] != '/' && (method == 0 || method == 8);
		if (usable) {
			zipread_entry_t *e = &zip->entries[kept];
			e->name_offset = name_used;
			e->local_offset = local;
			e->comp_size = comp;
			e->uncomp_size = uncomp;
			e->crc32 = crc;
			e->method = method;

			memcpy(zip->names + name_used, h + CDH_MIN, name_len);
			name_used += name_len;
			zip->names[name_used++] = '\0';
			kept++;
		}

		at += record;
	}

	free(dir);
	zip->count = kept;
	if (!kept) {
		zipread_close(zip);
		return false;
	}
	return true;
}

void zipread_close(zipread_t *zip) {
	if (zip->file) {
		fclose(zip->file);
		zip->file = NULL;
	}
	// entries and names belong to the arena; whoever owns that frees them.
	zip->entries = NULL;
	zip->names = NULL;
	zip->count = 0;
}

const char *zipread_name(const zipread_t *zip, uint32_t index) {
	if (index >= zip->count) {
		return NULL;
	}
	return zip->names + zip->entries[index].name_offset;
}
