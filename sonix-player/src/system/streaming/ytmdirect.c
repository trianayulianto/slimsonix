#include "ytmdirect.h"
#include "ytmrange.h"
#include <stdlib.h>
#include <stdio.h>
#include <string.h>
#include <time.h>

struct ytmdirect {
	pthread_mutex_t lock;
	pthread_cond_t change;
	pthread_t producer, timer;
	http_op_t op;
	streamring *ring;
	ytm_stream_t info;
	ytm_stream_t *renewed; // Producer only; yd_info stays immutable.
	long track, offset;
	char client[32]; // the client that minted the current source; renewals rotate past it
	uint64_t gen;
	bool ready, stop, interrupted;
 bool resolved;
 void (*detach)(void);
	int64_t deadline, startup;
};
static int64_t now(void) {
	struct timespec t;
	clock_gettime(CLOCK_MONOTONIC, &t);
	return (int64_t)t.tv_sec * 1000 + t.tv_nsec / 1000000;
}
static void until(ytmdirect *d, int64_t ms) {
	struct timespec t = {ms / 1000, (ms % 1000) * 1000000};
	pthread_cond_timedwait(&d->change, &d->lock, &t);
}
// A socket timeout alone cannot bound a trickling response.
static void *watch(void *arg) {
	ytmdirect *d = arg;
	pthread_mutex_lock(&d->lock);
	while (!d->stop) {
		int64_t limit = d->deadline;
		if (limit && d->startup && d->startup < limit)
			limit = d->startup;
		if (!limit)
			pthread_cond_wait(&d->change, &d->lock);
		else if (now() < limit)
			until(d, limit);
		else {
			http_op_cancel(&d->op);
			d->deadline = 0;
		}
	}
	pthread_mutex_unlock(&d->lock);
	return NULL;
}
static void arm(ytmdirect *d, int64_t deadline) {
	http_op_clear(&d->op);
	d->deadline = deadline;
	pthread_cond_broadcast(&d->change);
}
static bool active(ytmdirect *d, uint64_t g) { return !d->stop && !d->interrupted && d->gen == g; }
// Enter and leave holding lock. Seek may invalidate either unlocked section.
static void pump(ytmdirect *d, uint64_t g) {
	long at = d->offset, total = d->info.content_length;
	int retries = 0, renewals = 0;
	int64_t recovery = 0;
	while (active(d, g) && at < total) {
		size_t n = total - at > YTM_RANGE_MAX ? YTM_RANGE_MAX : (size_t)(total - at);
		int64_t deadline = now() + 5000;

		if (recovery && recovery < deadline)
			deadline = recovery;
		if (now() >= deadline || (d->startup && now() >= d->startup))
			break;
		arm(d, deadline);
		pthread_mutex_unlock(&d->lock);
		// A signed URL can be limited to a prefix of the file (403 past ~1 MB),
		// so a re-mint is a new draw, not a guarantee: allow up to three per
		// stall episode, like the cache, before giving up. Each re-mint starts
		// at the client after the one that minted the current source: asking
		// the same client again draws the same capped URL (seen on the device
		// as three renewals all stuck at byte 1048576). Resolve outside the
		// armed deadline -- the watcher would cancel the resolution op -- and
		// give the fresh URL its own window, still bounded by the recovery
		// deadline and the startup limit.
		if (retries >= 2 && renewals < 3) {
			renewals++;
			pthread_mutex_lock(&d->lock);
			d->deadline = 0;
			pthread_cond_broadcast(&d->change);
			pthread_mutex_unlock(&d->lock);
			ytm_stream_t *fresh = calloc(1, sizeof(*fresh));
			bool ok = fresh && ytm_track_stream_op_from(d->track, fresh, &d->op, d->client[0] ? d->client : NULL) &&
				fresh->kind == YTM_STREAM_FILE && fresh->content_length == total &&
				!strcmp(fresh->mime, d->info.mime) && !strcmp(fresh->codecs, d->info.codecs) && fresh->url[0];
			const char *minted = ok ? ytm_last_stream_client() : NULL;
			pthread_mutex_lock(&d->lock);
			if (ok && minted)
				snprintf(d->client, sizeof(d->client), "%s", minted);
			if (ok && active(d, g) && !http_op_cancelled(&d->op) &&
				(!recovery || now() < recovery) && (!d->startup || now() < d->startup)) {
				free(d->renewed);
				d->renewed = fresh;
				retries = 0;
				fprintf(stderr, "YTM Direct: renewed source at byte %ld\n", at);
				deadline = now() + 5000;
				if (recovery && recovery < deadline)
					deadline = recovery;
				if (d->startup && d->startup < deadline)
					deadline = d->startup;
				arm(d, deadline);
			} else {
				free(fresh);
			}
			if (!active(d, g)) return;
			pthread_mutex_unlock(&d->lock);
		}
		const ytm_stream_t *source = d->renewed ? d->renewed : &d->info;
		char *chunk = now() < deadline && !http_op_cancelled(&d->op) ?
			ytm_range(source->url, source->user_agent, total, at, n, &d->op, 5) : NULL;
		pthread_mutex_lock(&d->lock);
		d->deadline = 0;
		if (!active(d, g)) {
			free(chunk);
			return;
		}
		if ((d->startup && now() >= d->startup) || !chunk || now() >= deadline || http_op_cancelled(&d->op)) {
			free(chunk);
			int64_t failed = now();
			if (!recovery)
				recovery = failed + 10000;
			if (retries++ >= 3 || failed >= recovery || (d->startup && failed >= d->startup))
				break;
			int64_t wake = failed + 250;
			if (wake > recovery)
				wake = recovery;
			if (d->startup && wake > d->startup)
				wake = d->startup;
			while (active(d, g) && now() < wake)
				until(d, wake);
			continue;
		}
		pthread_mutex_unlock(&d->lock);
		bool written = sr_write(d->ring, g, chunk, n);
		free(chunk);
		pthread_mutex_lock(&d->lock);
		if (!written)
			return;
		at += (long)n;
		recovery = 0;
		retries = 0;
		renewals = 0;
	}
	if (active(d, g))
		sr_end(d->ring, g, at == total ? SR_EOF : SR_ERROR);
}
static void *produce(void *arg) {
	ytmdirect *d = arg;
	pthread_mutex_lock(&d->lock);
	int64_t start = d->startup = now() + 20000;
	if (d->stop)
		goto done;
	arm(d, start);
	pthread_mutex_unlock(&d->lock);
	bool ok = ytm_track_stream_op(d->track, &d->info, &d->op);
	const char *minted = ok ? ytm_last_stream_client() : NULL;
	if (minted)
		snprintf(d->client, sizeof(d->client), "%s", minted);
	pthread_mutex_lock(&d->lock);
 d->resolved=true;
 pthread_cond_broadcast(&d->change);
	d->deadline = 0;
	if (d->stop)
		goto done;
	if (!ok || now() >= start || http_op_cancelled(&d->op) || d->info.kind != YTM_STREAM_FILE || d->info.content_length <= 0 || (strcmp(d->info.mime, "audio/aac") && strcmp(d->info.mime, "audio/opus"))) {
		sr_end(d->ring, d->gen, SR_ERROR);
		goto done;
	}
	d->ready = true;
	while (!d->stop) {
		uint64_t g = d->gen;
		pump(d, g);
		while (!d->stop && d->gen == g)
			pthread_cond_wait(&d->change, &d->lock);
	}
done:
	pthread_mutex_unlock(&d->lock);
	return NULL;
}
const ytm_stream_t *yd_info(ytmdirect *d) {
	pthread_mutex_lock(&d->lock);
	const ytm_stream_t *info = d->ready && !d->stop ? &d->info : NULL;
	pthread_mutex_unlock(&d->lock);
	return info;
}
int yd_read(ytmdirect *d, uint64_t gen, void *buf, size_t len, bool wait) { return sr_read(d->ring, gen, buf, len, wait); }
uint64_t yd_seek(ytmdirect *d, long at) {
	pthread_mutex_lock(&d->lock);
	uint64_t g = 0;
	if (!d->stop && !d->interrupted && d->ready && at >= 0 && at < d->info.content_length) {
		http_op_cancel(&d->op);
		d->deadline = 0;
		d->offset = at;
		g = d->gen = sr_reset(d->ring);
		pthread_cond_broadcast(&d->change);
	}
	pthread_mutex_unlock(&d->lock);
	return g;
}
void yd_stop(ytmdirect *d) {
	pthread_mutex_lock(&d->lock);
	d->stop = true;
	http_op_cancel(&d->op);
	sr_end(d->ring, d->gen, SR_CANCEL);
	pthread_cond_broadcast(&d->change);
	pthread_mutex_unlock(&d->lock);
}
static void release(ytmdirect *d) {
	http_op_destroy(&d->op);
	pthread_cond_destroy(&d->change);
	pthread_mutex_destroy(&d->lock);
	sr_free(d->ring);
	free(d->renewed);
	free(d);
}
void yd_close(ytmdirect *d) {
 if(d->detach)d->detach();
	yd_stop(d);
	pthread_join(d->producer, NULL);
	pthread_join(d->timer, NULL);
	release(d);
}
ytmdirect *yd_open(long track, uint64_t *generation) {
	ytmdirect *d = calloc(1, sizeof(*d));
	if (!d)
		return NULL;
	d->ring = sr_create(STREAMRING_CAP);
	if (!d->ring) {
		free(d);
		return NULL;
	}
	d->track = track;
	*generation = d->gen = sr_reset(d->ring);
	pthread_condattr_t attr;
	if (pthread_mutex_init(&d->lock, NULL))
		goto fail;
	if (pthread_condattr_init(&attr))
		goto mutex;
	int rc = pthread_condattr_setclock(&attr, CLOCK_MONOTONIC) || pthread_cond_init(&d->change, &attr);
	pthread_condattr_destroy(&attr);
	if (rc)
		goto mutex;
	http_op_init(&d->op);
	d->op.async_dns = true;
	if (!pthread_create(&d->timer, NULL, watch, d)) {
		if (!pthread_create(&d->producer, NULL, produce, d))
			return d;
		yd_stop(d);
		pthread_join(d->timer, NULL);
	}
	release(d);
	return NULL;
mutex:
	pthread_mutex_destroy(&d->lock);
fail:
	sr_free(d->ring);
	free(d);
	return NULL;
}
const ytm_stream_t *yd_wait_info(ytmdirect *d,void (*detach)(void)){
 pthread_mutex_lock(&d->lock);
 d->detach=detach;
 while(!d->resolved && !d->stop)pthread_cond_wait(&d->change,&d->lock);
 pthread_mutex_unlock(&d->lock);
 return yd_info(d);
}

bool yd_primed(ytmdirect *d) {
	pthread_mutex_lock(&d->lock);
	bool ok = d->ready && !d->stop && now() < d->startup;
	if (ok) {
		d->startup = 0;
		pthread_cond_broadcast(&d->change);
	}
	pthread_mutex_unlock(&d->lock);
	return ok;
}

// Only the serial playback thread can begin the next seek. Until then
// reject every cluster scan/restart, not just reads of the old generation.
void yd_seek_interrupted(ytmdirect *d, bool interrupted) {
	pthread_mutex_lock(&d->lock);
	d->interrupted = interrupted;
	if (interrupted) {
		http_op_cancel(&d->op);
		d->deadline = 0;
		sr_end(d->ring, d->gen, SR_CANCEL);
		pthread_cond_broadcast(&d->change);
	}
	pthread_mutex_unlock(&d->lock);
}
