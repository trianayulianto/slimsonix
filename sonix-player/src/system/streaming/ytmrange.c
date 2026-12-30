#include "ytmrange.h"
#include <stdio.h>
#include <stdlib.h>
#include <strings.h>
char *ytm_range(const char *url, const char *agent, long total, long start, size_t count, http_op_t *op, int timeout) {
	if (start < 0 || total <= start || !count || count > YTM_RANGE_MAX || count > (size_t)(total - start))
		return NULL;
	long end = start + (long)count - 1;
	char headers[400], range[96] = {0}, expected[96];
	int n = snprintf(headers, sizeof headers, "Range: bytes=%ld-%ld\r\n%s%s%s", start, end, *agent ? "User-Agent: " : "", agent, *agent ? "\r\n" : "");
	if (n < 0 || (size_t)n >= sizeof headers)
		return NULL;
	snprintf(expected, sizeof expected, "bytes %ld-%ld/%ld", start, end, total);
	http_req_t req = {.extra_headers = headers, .allow_empty_body = true, .op = op, .content_range = &range};
	int status = 0;
	char *body = NULL;
	size_t size = 0;
	if (http_request(url, &req, &body, &size, count + 1, timeout, &status) && status == 206 && size == count && !http_last_truncated() && !strcasecmp(range, expected))
		return body;
	free(body);
	return NULL;
}
