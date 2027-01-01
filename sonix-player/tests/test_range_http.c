#include "src/system/streaming/ytmrange.h"
#include <assert.h>
#include <arpa/inet.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

const char *tr(const char *s) { return s; }
const char *config_get(const char *section, const char *key, const char *fallback) {
	(void)section;
	(void)key;
	return fallback;
}
static int listener;
static void *respond(void *suffix) {
	int fd = accept(listener, NULL, NULL);
	assert(fd >= 0);
	char request[2048] = {0};
	for (size_t i = 0; !strstr(request, "\r\n\r\n"); i++)
		assert(i + 1 < sizeof request && read(fd, request + i, 1) == 1);
	assert(strstr(request, "Range: bytes=1-3"));
	assert(dprintf(fd, "HTTP/1.1 206 Partial Content\r\nContent-Range: bytes 1-3/6\r\n"
					   "Transfer-Encoding: chunked\r\n\r\n3\r\nabc\r\n%s", (char *)suffix) > 0);
	close(fd);
	return NULL;
}
// A play history report: address and cookie are thousands of characters each,
// and both have to arrive whole.
static void *respond_long(void *expected) {
	int fd = accept(listener, NULL, NULL);
	assert(fd >= 0);
	static char request[16384];
	for (size_t i = 0; !strstr(request, "\r\n\r\n"); i++)
		assert(i + 1 < sizeof request && read(fd, request + i, 1) == 1);
	assert(strstr(request, expected) && strstr(request, "c-end\r\n"));
	assert(dprintf(fd, "HTTP/1.0 204 No Content\r\n\r\n") > 0);
	close(fd);
	return NULL;
}

static void check_long_request(const char *base) {
	char url[5000], tail[] = "a-end HTTP/1.0\r\n", cookie[6200];
	int n = snprintf(url, sizeof url, "%s?", base);
	memset(url + n, 'a', 4000);
	strcpy(url + n + 4000, "a-end");
	memset(cookie, 'c', 6000);
	memcpy(cookie, "Cookie: ", 8);
	strcpy(cookie + 6000, "c-end\r\n");
	http_req_t req = {.method = "GET", .extra_headers = cookie, .allow_empty_body = true};
	pthread_t thread;
	assert(!pthread_create(&thread, NULL, respond_long, tail));
	char *body = NULL;
	size_t len = 0;
	int status = 0;
	assert(http_request(url, &req, &body, &len, 1024, 2, &status) && status == 204);
	free(body);
	pthread_join(thread, NULL);
	// Longer than the limit is refused, not sent cut short.
	memset(url + n, 'a', 4200);
	strcpy(url + n + 4200, "a-end");
	body = NULL;
	assert(!http_request(url, &req, &body, &len, 1024, 2, &status) && status == 0);
}

// Two hops on the same listener: a redirect to `location`, then a 204.
typedef struct {
	const char *location;
	bool keeps_credentials;
} redirect_case_t;

static void read_request(int fd, char *request, size_t size) {
	memset(request, 0, size);
	for (size_t i = 0; !strstr(request, "\r\n\r\n"); i++)
		assert(i + 1 < size && read(fd, request + i, 1) == 1);
}

static void *respond_redirect(void *arg) {
	const redirect_case_t *c = arg;
	char request[2048];
	int fd = accept(listener, NULL, NULL);
	assert(fd >= 0);
	read_request(fd, request, sizeof request);
	assert(strstr(request, "\r\nCookie: secret\r\n") && strstr(request, "\r\nauthorization: secret\r\n"));
	assert(dprintf(fd, "HTTP/1.0 302 Found\r\nLocation: %s\r\n\r\n", c->location) > 0);
	close(fd);
	fd = accept(listener, NULL, NULL);
	assert(fd >= 0);
	read_request(fd, request, sizeof request);
	assert(strstr(request, "GET /next HTTP/1.0\r\n") && strstr(request, "\r\nX-Kept: yes\r\n"));
	assert(!!strstr(request, "secret") == c->keeps_credentials);
	assert(dprintf(fd, "HTTP/1.0 204 No Content\r\n\r\n") > 0);
	close(fd);
	return NULL;
}

static void check_redirect_credentials(const char *base, int port) {
	char elsewhere[64];
	snprintf(elsewhere, sizeof elsewhere, "http://localhost:%d/next", port);
	redirect_case_t cases[] = {{"/next", true}, {elsewhere, false}};
	http_req_t req = {.extra_headers = "Cookie: secret\r\nX-Kept: yes\r\nauthorization: secret\r\n",
					  .allow_empty_body = true};
	for (size_t i = 0; i < sizeof cases / sizeof cases[0]; i++) {
		pthread_t thread;
		assert(!pthread_create(&thread, NULL, respond_redirect, &cases[i]));
		char *body = NULL;
		size_t len = 0;
		int status = 0;
		assert(http_request(base, &req, &body, &len, 1024, 2, &status) && status == 204);
		free(body);
		pthread_join(thread, NULL);
	}
}

// A refused request is logged without its query.
static void *respond_refused(void *unused) {
	(void)unused;
	char request[2048];
	int fd = accept(listener, NULL, NULL);
	assert(fd >= 0);
	read_request(fd, request, sizeof request);
	assert(strstr(request, "GET /ping?sig=private HTTP/1.0\r\n"));
	assert(dprintf(fd, "HTTP/1.0 403 Forbidden\r\n\r\n") > 0);
	close(fd);
	return NULL;
}

static void check_log_without_query(const char *base) {
	char url[128], logged[512] = {0};
	snprintf(url, sizeof url, "%sping?sig=private", base);
	FILE *log = tmpfile();
	int saved = dup(STDERR_FILENO);
	assert(log && saved >= 0);
	fflush(stderr);
	assert(dup2(fileno(log), STDERR_FILENO) >= 0);
	pthread_t thread;
	int made = pthread_create(&thread, NULL, respond_refused, NULL);
	char *body = NULL;
	size_t len = 0;
	int status = 0;
	bool ok = !made && http_request(url, NULL, &body, &len, 1024, 2, &status);
	if (!made) pthread_join(thread, NULL);
	fflush(stderr);
	dup2(saved, STDERR_FILENO);
	close(saved);
	rewind(log);
	size_t got = fread(logged, 1, sizeof logged - 1, log);
	fclose(log);
	assert(!made && !ok && status == 403 && got > 0);
	assert(strstr(logged, "/ping -> status 403") && !strstr(logged, "private"));
}

int main(void) {
	struct sockaddr_in addr = {.sin_family = AF_INET, .sin_addr.s_addr = htonl(INADDR_LOOPBACK)};
	socklen_t len = sizeof addr;
	listener = socket(AF_INET, SOCK_STREAM, 0);
	assert(listener >= 0 && !bind(listener, (void *)&addr, len) && !listen(listener, 1));
	assert(!getsockname(listener, (void *)&addr, &len));
	char url[64];
	snprintf(url, sizeof url, "http://127.0.0.1:%d/", ntohs(addr.sin_port));
	char *ends[] = {"0\r\n\r\n", "0\r\nX-Test: ok\r\n\r\n", "", "0\r\n", "3\r\nx", "bad!\r\n\r\n", "0\n\n"};
	for (size_t i = 0; i < sizeof ends / sizeof ends[0]; i++) {
		pthread_t thread;
		assert(!pthread_create(&thread, NULL, respond, ends[i]));
		char *body = ytm_range(url, "", 6, 1, 3, NULL, 2);
		assert(i < 2 ? body && !memcmp(body, "abc", 3) : !body);
		free(body);
		pthread_join(thread, NULL);
	}
	check_long_request(url);
	check_redirect_credentials(url, ntohs(addr.sin_port));
	check_log_without_query(url);
	close(listener);
}
