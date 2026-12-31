#include "src/system/core/config.h"
#include "src/system/streaming/ytmmode.h"

#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>

int main(void) {
	char path[] = "/tmp/sonix-ytmmode-XXXXXX";
	int fd = mkstemp(path);
	assert(fd >= 0);
	close(fd);

	// Nothing saved: Direct.
	config_init(path);
	ytmmode_init();
	assert(ytmmode_direct_chosen() && ytmmode_direct());

	// A choice does not reach the queue that is playing.
	ytmmode_choose(false);
	assert(!ytmmode_direct_chosen() && ytmmode_direct());
	ytmmode_activate(ytmmode_direct_chosen());
	assert(!ytmmode_direct());

	// It is on disk already, and a restart puts it in force.
	ytmmode_activate(true);
	config_init(path);
	ytmmode_init();
	assert(!ytmmode_direct_chosen() && !ytmmode_direct());

	unlink(path);
	puts("ytmmode: default, choice, activation and restart passed");
	return 0;
}
