// Host test for the ZIP reader and the arena it fills (system/core/zipread.c,
// arena.c): stored and deflated members, UTF-8 names, damaged archives, and an
// arena the kernel gives no memory to. The self-updater opens its package with
// these. mmap() is wrapped at link time so that the last case can be produced.

#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/mman.h>
#include <unistd.h>

#include "src/system/core/arena.h"
#include "src/system/core/zipread.h"

static int failures;

#define CHECK(cond)                                                                                                    \
	do {                                                                                                           \
		if (!(cond)) {                                                                                         \
			printf("test_zipread: FAIL %s:%d: %s\n", __FILE__, __LINE__, #cond);                           \
			failures++;                                                                                    \
		}                                                                                                      \
	} while (0)

// How many more mmap() calls succeed; -1 for all of them.
static int maps_left = -1;
void *__real_mmap(void *addr, size_t len, int prot, int flags, int fd, off_t off);
void *__wrap_mmap(void *addr, size_t len, int prot, int flags, int fd, off_t off) {
	if (maps_left == 0) {
		return MAP_FAILED;
	}
	if (maps_left > 0) {
		maps_left--;
	}
	return __real_mmap(addr, len, prot, flags, fd, off);
}

// PHRASE repeated PHRASES times, as a raw deflate stream.
#define PHRASE "The quick brown fox. "
#define PHRASES 40
static const uint8_t DEFLATED[] = {
	0x0b, 0xc9, 0x48, 0x55, 0x28, 0x2c, 0xcd, 0x4c, 0xce, 0x56, 0x48, 0x2a, 0xca, 0x2f,
	0xcf, 0x53, 0x48, 0xcb, 0xaf, 0xd0, 0x53, 0x08, 0x19, 0x15, 0x1c, 0x15, 0x1c, 0x15,
	0x24, 0x45, 0x10, 0x00};

#define UTF8_NAME "sonix/resource/language/\xC4\x8C" "e\xC5\xA1tina.ini"

typedef struct {
	const char *name;
	uint16_t method;
	const void *data;
	uint32_t comp, uncomp;
} member_t;

static uint8_t image[8192];
static size_t image_len;

static void put16(uint32_t v) {
	image[image_len++] = (uint8_t)v;
	image[image_len++] = (uint8_t)(v >> 8);
}
static void put32(uint32_t v) {
	put16(v & 0xFFFF);
	put16(v >> 16);
}
static void put(const void *p, size_t n) {
	memcpy(image + image_len, p, n);
	image_len += n;
}

// Builds an archive in `image`. The local headers carry an extra field that the
// directory does not, as some writers do.
static void build(const member_t *m, int count) {
	uint32_t at[8];
	image_len = 0;
	for (int i = 0; i < count; i++) {
		at[i] = (uint32_t)image_len;
		put32(0x04034b50u);
		put16(20), put16(0x800), put16(m[i].method), put32(0), put32(0);
		put32(m[i].comp), put32(m[i].uncomp);
		put16((uint32_t)strlen(m[i].name)), put16(4);
		put(m[i].name, strlen(m[i].name));
		put32(0);
		put(m[i].data, m[i].comp);
	}
	uint32_t dir = (uint32_t)image_len;
	for (int i = 0; i < count; i++) {
		put32(0x02014b50u);
		put16(20), put16(20), put16(0x800), put16(m[i].method), put32(0), put32(0xCAFE0000u + (uint32_t)i);
		put32(m[i].comp), put32(m[i].uncomp);
		put16((uint32_t)strlen(m[i].name)), put16(0), put16(0), put16(0), put16(0), put32(0), put32(at[i]);
		put(m[i].name, strlen(m[i].name));
	}
	uint32_t size = (uint32_t)image_len - dir;
	put32(0x06054b50u);
	put16(0), put16(0), put16((uint32_t)count), put16((uint32_t)count), put32(size), put32(dir), put16(0);
}

static char path[] = "/tmp/test_zipread_XXXXXX";

static bool open_image(zipread_t *zip, arena_t *arena, size_t len) {
	FILE *f = fopen(path, "wb");
	fwrite(image, 1, len, f);
	fclose(f);
	arena_init(arena, "test", 4096);
	return zipread_open(zip, path, arena);
}

int main(void) {
	int fd = mkstemp(path);
	if (fd < 0) {
		perror(path);
		return 1;
	}
	close(fd);

	const uint32_t text_len = (uint32_t)(sizeof(PHRASE) - 1) * PHRASES;
	const member_t good[] = {
		{"sonix.sh", 0, "#!/bin/sh\n", 10, 10},
		{"sonix/", 0, "", 0, 0},
		{UTF8_NAME, 8, DEFLATED, sizeof(DEFLATED), text_len},
		{"odd.bz2", 12, "xxxx", 4, 9},
	};
	zipread_t zip;
	arena_t arena;
	uint32_t size = 0;

	// The folder entry and the method nothing here can unpack are left out.
	build(good, 4);
	CHECK(open_image(&zip, &arena, image_len));
	CHECK(zip.count == 2);
	CHECK(strcmp(zipread_name(&zip, 0), "sonix.sh") == 0);
	CHECK(strcmp(zipread_name(&zip, 1), UTF8_NAME) == 0);
	CHECK(zipread_name(&zip, 2) == NULL);
	CHECK(zipread_find(&zip, "odd.bz2") == -1);
	CHECK(zipread_find(&zip, "sonix/") == -1);
	CHECK(zip.entries[1].crc32 == 0xCAFE0002u);

	// Stored: the data starts after the local header's own extra field.
	char *stored = zipread_extract(&zip, zipread_find(&zip, "sonix.sh"), &arena, 1000, &size);
	CHECK(stored && size == 10 && strcmp(stored, "#!/bin/sh\n") == 0);

	// Deflated, found by a UTF-8 name.
	int utf8 = zipread_find(&zip, UTF8_NAME);
	CHECK(utf8 == 1 && zipread_size(&zip, utf8) == text_len);
	char *text = zipread_extract(&zip, utf8, &arena, text_len, &size);
	CHECK(text && size == text_len && strlen(text) == text_len);
	for (int i = 0; text && i < PHRASES; i++) {
		CHECK(memcmp(text + (size_t)i * (sizeof(PHRASE) - 1), PHRASE, sizeof(PHRASE) - 1) == 0);
	}

	// Over the caller's limit, and an index that is not there.
	CHECK(zipread_extract(&zip, utf8, &arena, text_len - 1, &size) == NULL && size == 0);
	CHECK(zipread_extract(&zip, -1, &arena, 1000, NULL) == NULL);
	CHECK(zipread_extract(&zip, 2, &arena, 1000, NULL) == NULL);

	// No memory for the member: refused, and the archive stays usable.
	maps_left = 0;
	arena_t empty;
	arena_init(&empty, "empty", 4096);
	CHECK(zipread_extract(&zip, utf8, &empty, text_len, NULL) == NULL);
	maps_left = -1;
	CHECK(zipread_extract(&zip, utf8, &empty, text_len, NULL) != NULL);
	CHECK(arena_bytes(&empty) > 0);
	arena_destroy(&empty);
	CHECK(arena_bytes(&empty) == 0);
	zipread_close(&zip);
	CHECK(zip.count == 0 && zip.file == NULL);
	arena_destroy(&arena);

	// No memory for the directory.
	maps_left = 0;
	CHECK(!open_image(&zip, &arena, image_len));
	CHECK(zip.file == NULL);
	maps_left = -1;
	arena_destroy(&arena);

	// Damaged: cut short, no directory at all, a directory past the end of the
	// file, garbage where the directory should be, and an empty file.
	CHECK(!open_image(&zip, &arena, image_len - 1 - 22));
	arena_destroy(&arena);
	size_t whole = image_len;
	image[whole - 22 + 16 + 2] = 0x7F; // the directory's offset
	CHECK(!open_image(&zip, &arena, whole));
	arena_destroy(&arena);
	build(good, 4);
	uint32_t dir = image[whole - 22 + 16] | (uint32_t)image[whole - 22 + 17] << 8;
	image[dir] ^= 0xFF;
	CHECK(!open_image(&zip, &arena, whole));
	arena_destroy(&arena);
	memset(image, 'x', sizeof(image));
	CHECK(!open_image(&zip, &arena, sizeof(image)));
	arena_destroy(&arena);
	CHECK(!open_image(&zip, &arena, 0));
	arena_destroy(&arena);
	CHECK(!zipread_open(&zip, "/nonexistent/x.zip", &arena));

	// A damaged deflate stream, and a local header that is not one: the
	// directory still opens, the member does not.
	build(good, 4);
	uint8_t *data = NULL;
	for (size_t i = 0; i + sizeof(DEFLATED) <= image_len; i++) {
		if (memcmp(image + i, DEFLATED, sizeof(DEFLATED)) == 0) {
			data = image + i;
			break;
		}
	}
	CHECK(data != NULL);
	if (data) {
		data[0] = 0x07; // a block type that does not exist
	}
	image[0] ^= 0xFF;
	CHECK(open_image(&zip, &arena, image_len));
	CHECK(zipread_extract(&zip, 0, &arena, 1000, NULL) == NULL);
	CHECK(zipread_extract(&zip, 1, &arena, text_len, NULL) == NULL);
	zipread_close(&zip);
	arena_destroy(&arena);

	unlink(path);
	if (failures) {
		printf("test_zipread: %d failure(s)\n", failures);
		return 1;
	}
	printf("test_zipread: all checks passed\n");
	return 0;
}
