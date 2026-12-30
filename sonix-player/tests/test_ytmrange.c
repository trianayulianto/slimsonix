#include "src/system/streaming/ytmrange.h"
#include <assert.h>
#include <limits.h>
#include <stdio.h>
#include <stdlib.h>
static int code = 206, calls;
static size_t length = 3;
static const char *header = "bytes 2-4/6";
bool http_last_truncated(void) { return false; }
bool http_request(const char *url, const http_req_t *req, char **out, size_t *len, size_t limit, int timeout, int *status) {
	(void)url;
	(void)timeout;
	calls++;
	assert(limit <= YTM_RANGE_MAX + 1);
	*status = code;
	*len = length;
	*out = malloc(length);
	snprintf(*req->content_range, 96, "%s", header);
	return true;
}
static char *read_piece(void) { return ytm_range("", "", 6, 2, 3, NULL, 1); }
int main(void) {
	char *p = read_piece();
	assert(p);
	free(p);
	code = 200;
	assert(!read_piece());
	code = 206;
	length = 2;
	assert(!read_piece());
	length = 3;
	const char *bad[] = {"", "bytes 1-3/6", "bytes 2-5/6", "bytes 2-4/7", "bytes 2-4/18446744073709551622"};
	for (unsigned i = 0; i < 5; i++) {
		header = bad[i];
		assert(!read_piece());
	}
	header = "bytes 0-65535/65536";
	length = 65536;
	p = ytm_range("", "", 65536, 0, length, NULL, 1);
	assert(p);
	free(p);
	calls = 0;
	assert(!ytm_range("", "", LONG_MAX, LONG_MAX - 1, 2, NULL, 1));
	assert(!ytm_range("", "", LONG_MAX, 0, 65537, NULL, 1));
	assert(!calls);
}
