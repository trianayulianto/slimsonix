#include "src/system/streaming/streamring.h"
#include <assert.h>
#include <pthread.h>
#include <unistd.h>
static streamring *r;
static uint64_t g;
static void *blocked(void *write_mode) {
	char b;
	if (write_mode)
		assert(!sr_write(r, g, "12345", 5));
	else
		assert(sr_read(r, g, &b, 1, true) == SR_CANCEL);
	return NULL;
}
int main(void) {
	r = sr_create(3);
	assert(r);
	g = sr_reset(r);
	char b;
	assert(sr_read(r, g, &b, 1, false) == SR_EMPTY);
	assert(sr_write(r, g, "abc", 3));
	assert(sr_read(r, g, &b, 1, true) == 1 && b == 'a');
	assert(sr_write(r, g, "d", 1));
	sr_end(r, g, SR_EOF);
	for (char c = 'b'; c <= 'd'; c++)
		assert(sr_read(r, g, &b, 1, true) == 1 && b == c);
	assert(sr_read(r, g, &b, 1, true) == SR_EOF);
	for (int i = 0; i < 2; i++) {
		g = sr_reset(r);
		pthread_t t;
		assert(!pthread_create(&t, NULL, blocked, i ? r : NULL));
		usleep(20000);
		sr_end(r, g, SR_CANCEL);
		pthread_join(t, NULL);
	}
	uint64_t next = sr_reset(r);
	assert(!sr_write(r, g, "z", 1));
	sr_end(r, g, SR_EOF);
	sr_end(r, next, SR_ERROR);
	assert(sr_read(r, next, &b, 1, true) == SR_ERROR);
	sr_free(r);
}
