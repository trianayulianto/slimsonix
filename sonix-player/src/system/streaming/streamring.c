#include "streamring.h"
#include <pthread.h>
#include <stdlib.h>
#include <string.h>

struct streamring {
	pthread_mutex_t lock;
	pthread_cond_t change;
	uint64_t gen;
	size_t cap, head, used;
	int state;
	unsigned char bytes[];
};
streamring *sr_create(size_t capacity) {
	if (!capacity || capacity > STREAMRING_CAP)
		return NULL;
	streamring *r = calloc(1, sizeof(*r) + capacity);
	if (!r)
		return NULL;
	r->cap = capacity;
	if (!pthread_mutex_init(&r->lock, NULL)) {
		if (!pthread_cond_init(&r->change, NULL))
			return r;
		pthread_mutex_destroy(&r->lock);
	}
	free(r);
	return NULL;
}
void sr_free(streamring *r) {
	pthread_cond_destroy(&r->change);
	pthread_mutex_destroy(&r->lock);
	free(r);
}
static void notify(streamring *r) {
	pthread_cond_broadcast(&r->change);
	pthread_mutex_unlock(&r->lock);
}
uint64_t sr_reset(streamring *r) {
	pthread_mutex_lock(&r->lock);
	uint64_t gen = ++r->gen;
	r->used = r->head = 0;
	r->state = SR_EMPTY;
	notify(r);
	return gen;
}
void sr_end(streamring *r, uint64_t gen, int reason) {
	pthread_mutex_lock(&r->lock);
	if (gen == r->gen && (r->state == SR_EMPTY || reason == SR_CANCEL))
		r->state = reason;
	notify(r);
}
bool sr_write(streamring *r, uint64_t gen, const void *data, size_t len) {
	const unsigned char *src = data;
	pthread_mutex_lock(&r->lock);
	while (len && gen == r->gen && r->state == SR_EMPTY) {
		if (r->used == r->cap) {
			pthread_cond_wait(&r->change, &r->lock);
			continue;
		}
		size_t tail = (r->head + r->used) % r->cap, n = r->cap - r->used;
		if (n > r->cap - tail)
			n = r->cap - tail;
		if (n > len)
			n = len;
		memcpy(r->bytes + tail, src, n);
		src += n;
		len -= n;
		r->used += n;
		pthread_cond_broadcast(&r->change);
	}
	notify(r);
	return !len;
}
int sr_read(streamring *r, uint64_t gen, void *data, size_t len, bool wait) {
	if (!len)
		return SR_ERROR;
	pthread_mutex_lock(&r->lock);
	while (wait && gen == r->gen && !r->used && r->state == SR_EMPTY)
		pthread_cond_wait(&r->change, &r->lock);
	int result = gen == r->gen ? r->state : SR_CANCEL;
	if (result != SR_CANCEL && r->used) {
		size_t n = r->used < len ? r->used : len;
		if (n > r->cap - r->head)
			n = r->cap - r->head;
		memcpy(data, r->bytes + r->head, n);
		r->head = (r->head + n) % r->cap;
		r->used -= n;
		result = n;
	}
	notify(r);
	return result;
}
