// Host test for what is loaded of a saved queue whose files are not all there
// (queuerestore.c). "Gone" is any path starting with "gone": no card, no
// database.

#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "src/system/playback/queuerestore.h"

static int failures;

#define CHECK(cond)                                              \
	do {                                                         \
		if (!(cond)) {                                           \
			printf("FAIL %s:%d: %s\n", __FILE__, __LINE__, #cond); \
			failures++;                                          \
		}                                                        \
	} while (0)

#define MAX 8

typedef struct {
	char *paths[MAX];
	int count;
} list_t;

static bool usable(const char *path) { return strncmp(path, "gone", 4) != 0; }

static int asked;
static bool usable_at(int index, void *user) {
	asked++;
	return usable(((list_t *)user)->paths[index]);
}

static list_t list(const char *const *names) {
	list_t l = {0};
	while (names[l.count]) {
		l.paths[l.count] = strdup(names[l.count]);
		l.count++;
	}
	return l;
}

static bool is(const list_t *l, const char *const *names) {
	int n = 0;
	for (; names[n]; n++) {
		if (n >= l->count || strcmp(l->paths[n], names[n]) != 0) {
			return false;
		}
	}
	return n == l->count;
}

static void drop(list_t *l) {
	for (int i = 0; i < MAX; i++) {
		free(l->paths[i]);
	}
}

#define NAMES(...) ((const char *const[]){__VA_ARGS__, NULL})

static void part_of_the_queue_is_gone(void) {
	// The start entry is there: it is still the one, at its new index.
	list_t l = list(NAMES("gone1", "a", "gone2", "b", "c"));
	int start = 3;
	l.count = queuerestore_filter(l.paths, NULL, l.count, &start, usable);
	CHECK(is(&l, NAMES("a", "b", "c")));
	CHECK(start == 1);
	CHECK(l.paths[3] == NULL && l.paths[4] == NULL);
	drop(&l);

	// Nothing gone: nothing changes.
	l = list(NAMES("a", "b", "c"));
	start = 2;
	l.count = queuerestore_filter(l.paths, NULL, l.count, &start, usable);
	CHECK(is(&l, NAMES("a", "b", "c")));
	CHECK(start == 2);
	drop(&l);
}

static void the_last_track_is_gone(void) {
	// The next one left takes over.
	list_t l = list(NAMES("a", "gone1", "gone2", "b"));
	int start = 1;
	l.count = queuerestore_filter(l.paths, NULL, l.count, &start, usable);
	CHECK(is(&l, NAMES("a", "b")));
	CHECK(start == 1);
	drop(&l);

	// None left after it: the last one before it.
	l = list(NAMES("a", "b", "gone1"));
	start = 2;
	l.count = queuerestore_filter(l.paths, NULL, l.count, &start, usable);
	CHECK(is(&l, NAMES("a", "b")));
	CHECK(start == 1);
	drop(&l);

	// The same choice in a list that is not filtered.
	l = list(NAMES("a", "gone1", "gone2", "b"));
	CHECK(queuerestore_start(l.count, 1, 100, usable_at, &l) == 3);
	CHECK(queuerestore_start(l.count, 0, 100, usable_at, &l) == 0);
	// A saved position that is no index at all starts from the top.
	CHECK(queuerestore_start(l.count, -1, 100, usable_at, &l) == 0);
	CHECK(queuerestore_start(l.count, 99, 100, usable_at, &l) == 0);
	drop(&l);
	l = list(NAMES("a", "b", "gone1", "gone2"));
	CHECK(queuerestore_start(l.count, 2, 100, usable_at, &l) == 1);
	drop(&l);
}

static void the_whole_queue_is_gone(void) {
	list_t l = list(NAMES("gone1", "gone2", "gone3"));
	CHECK(queuerestore_start(l.count, 1, 100, usable_at, &l) == -1);
	int start = 1;
	l.count = queuerestore_filter(l.paths, NULL, l.count, &start, usable);
	CHECK(l.count == 0);
	CHECK(start == 0);
	CHECK(l.paths[0] == NULL && l.paths[1] == NULL && l.paths[2] == NULL);
	drop(&l);

	CHECK(queuerestore_start(0, 0, 100, usable_at, &l) == -1);
	CHECK(queuerestore_filter(l.paths, NULL, 0, &start, usable) == 0);
}

static void slots_close_up(void) {
	// Tracks added by hand, at places 2, 5 and 9 of a longer queue, and one
	// from before places were written down.
	list_t l = list(NAMES("a", "gone1", "b", "c"));
	int slots[] = {2, 5, 9, -1};
	l.count = queuerestore_filter(l.paths, slots, l.count, NULL, usable);
	CHECK(is(&l, NAMES("a", "b", "c")));
	CHECK(slots[0] == 2 && slots[1] == 8 && slots[2] == -1);
	drop(&l);
}

static void the_search_is_bounded(void) {
	list_t l = list(NAMES("a", "gone1", "gone2", "gone3", "gone4", "gone5", "b"));
	asked = 0;
	CHECK(queuerestore_start(l.count, 3, 2, usable_at, &l) == -1);
	CHECK(asked == 4);
	CHECK(queuerestore_start(l.count, 3, 3, usable_at, &l) == 0);
	CHECK(queuerestore_start(l.count, 3, 4, usable_at, &l) == 6);
	drop(&l);
}

int main(void) {
	part_of_the_queue_is_gone();
	the_last_track_is_gone();
	the_whole_queue_is_gone();
	slots_close_up();
	the_search_is_bounded();
	if (failures) {
		return 1;
	}
	printf("queuerestore: ok\n");
	return 0;
}
