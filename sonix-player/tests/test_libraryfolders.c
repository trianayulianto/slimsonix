// Host test for the folder the music scan leaves alone (library.h): episodes
// left on a card by a player that had podcasts must not become tracks.

#include <stdio.h>
#include <string.h>

#include "src/system/library/library.h"

static int failures;

#define CHECK(cond)                                              \
	do {                                                         \
		if (!(cond)) {                                           \
			printf("FAIL %s:%d: %s\n", __FILE__, __LINE__, #cond); \
			failures++;                                          \
		}                                                        \
	} while (0)

int main(void) {
	// The name is on cards already in use: it cannot change.
	CHECK(strcmp(LIBRARY_PODCAST_FOLDER, "Podcast") == 0);

	CHECK(library_is_podcast_folder("Podcast"));
	CHECK(library_is_podcast_folder("podcast"));
	CHECK(library_is_podcast_folder("PODCAST"));

	CHECK(!library_is_podcast_folder("Podcasts"));
	CHECK(!library_is_podcast_folder("Podcast 2"));
	CHECK(!library_is_podcast_folder("Pod"));
	CHECK(!library_is_podcast_folder("Music"));
	CHECK(!library_is_podcast_folder(""));

	if (failures == 0) {
		printf("test_libraryfolders: ok\n");
	}
	return failures != 0;
}
