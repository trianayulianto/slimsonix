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
	close(listener);
}
