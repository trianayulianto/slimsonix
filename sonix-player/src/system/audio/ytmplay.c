#include "ytmplay.h"
#include <stdio.h>
#include "src/system/streaming/ytmdirect.h"
#include "src/system/streaming/ytmstats.h"
#include <string.h>
// Playback thread owns the worker, including on failed prime. The UI only
// borrows it under lock; never hold the lock across network I/O or join.
static pthread_mutex_t lock = PTHREAD_MUTEX_INITIALIZER;
static ytmdirect *active;
static bool cancelled, seeking;
void direct_arm(void) {
	pthread_mutex_lock(&lock);
	cancelled = seeking = false;
	pthread_mutex_unlock(&lock);
}
void direct_cancel(void) {
	pthread_mutex_lock(&lock);
	cancelled = true;
	if (active)
		yd_stop(active);
	pthread_mutex_unlock(&lock);
}
void direct_interrupt_seek(void) {
	pthread_mutex_lock(&lock);
	if (active && seeking)
		yd_seek_interrupted(active, true);
	pthread_mutex_unlock(&lock);
}
void direct_seeking(bool state) {
	pthread_mutex_lock(&lock);
	seeking = state;
	if (state && active)
		yd_seek_interrupted(active, false);
	pthread_mutex_unlock(&lock);
}
static void detach(void) {
	pthread_mutex_lock(&lock);
	active = NULL;
	pthread_mutex_unlock(&lock);
}
decoder_t *direct_open(long id, const char *path) {
	uint64_t gen;
	ytmdirect *worker = yd_open(id, &gen);
	if (!worker)
		return NULL;
	pthread_mutex_lock(&lock);
	active = worker;
	if (cancelled)
		yd_stop(worker);
	pthread_mutex_unlock(&lock);
	const ytm_stream_t *info = yd_wait_info(worker, detach);
	if (!info) {
		yd_close(worker);
		return NULL;
	}
	// The play history is reported from here: only the resolver has the URLs.
	ytmstats_arm(path, info->play_url, info->watch_url);
	bool opus = !strcmp(info->mime, "audio/opus");
	fprintf(stderr, "YTM Direct: actual=%s\n", info->mime);
	decode_source source;
	bool ok = opus ? decoder_open_opus_direct(&source, worker, gen) : decoder_open_aac_direct(&source, worker, gen);
	return ok ? decoder_from_direct(source, opus) : NULL;
}
