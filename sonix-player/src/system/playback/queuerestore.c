#include "queuerestore.h"

#include <stdlib.h>

int queuerestore_filter(char **paths, int *slots, int count, int *start, bool (*usable)(const char *path)) {
	int kept = 0;
	int wanted = start ? *start : 0;
	int moved_to = -1;

	for (int i = 0; i < count; i++) {
		if (!paths[i] || !usable(paths[i])) {
			free(paths[i]);
			paths[i] = NULL;
			continue;
		}
		if (moved_to < 0 && i >= wanted) {
			moved_to = kept;
		}
		char *path = paths[i];
		paths[i] = NULL;
		paths[kept] = path;
		if (slots) {
			int dropped = i - kept;
			slots[kept] = slots[i] < 0 ? slots[i] : slots[i] - dropped;
		}
		kept++;
	}

	if (start) {
		*start = moved_to >= 0 ? moved_to : (kept > 0 ? kept - 1 : 0);
	}
	return kept;
}

int queuerestore_start(int count, int start, int reach, bool (*usable)(int index, void *user), void *user) {
	if (start < 0 || start >= count) {
		start = 0;
	}
	for (int i = start; i < count && i - start < reach; i++) {
		if (usable(i, user)) {
			return i;
		}
	}
	for (int i = start - 1; i >= 0 && start - i <= reach; i--) {
		if (usable(i, user)) {
			return i;
		}
	}
	return -1;
}
