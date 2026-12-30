// getaddrinfo cannot be interrupted. Keep abandoned calls independent of
// playback storage. Fail fast at capacity rather than queuing behind DNS.
typedef struct {
	bool busy, abandoned, done;
	char host[256], service[16];
	struct addrinfo hints, *result;
} dns_job;
static pthread_mutex_t dns_lock = PTHREAD_MUTEX_INITIALIZER;
static dns_job jobs[4];

static void *lookup(void *arg) {
	dns_job *job = arg;
	pthread_detach(pthread_self());
	struct addrinfo *result = NULL;
	if (getaddrinfo(job->host, job->service, &job->hints, &result))
		result = NULL;
	pthread_mutex_lock(&dns_lock);
	if (job->abandoned) {
		if (result) freeaddrinfo(result);
		job->busy = false;
	} else {
		job->result = result;
		job->done = true;
	}
	pthread_mutex_unlock(&dns_lock);
	return NULL;
}

static struct addrinfo *direct_lookup(const char *host, const char *service, struct addrinfo hints, http_op_t *op) {
	if (http_op_cancelled(op)) return NULL;
	pthread_mutex_lock(&dns_lock);
	struct addrinfo *result = NULL;
	for (size_t i = 0; i < sizeof jobs / sizeof jobs[0]; i++) {
		dns_job *job = &jobs[i];
		if (job->busy) continue;
		*job = (dns_job){.busy = true, .hints = hints};
		snprintf(job->host, sizeof job->host, "%s", host);
		snprintf(job->service, sizeof job->service, "%s", service);
		pthread_t thread;
		if (!pthread_create(&thread, NULL, lookup, job)) {
			while (!job->done && !http_op_cancelled(op)) {
				pthread_mutex_unlock(&dns_lock);
				usleep(5000);
				pthread_mutex_lock(&dns_lock);
			}
			if (!job->done) {
				job->abandoned = true;
				break;
			}
			result = job->result;
		}
		job->busy = false;
		break;
	}
	pthread_mutex_unlock(&dns_lock);
	return result;
}
