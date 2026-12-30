#pragma once
#include "src/system/net/http.h"
#define YTM_RANGE_MAX 65536u
// Caller owns the returned chunk; NULL publishes no bytes.
char *ytm_range(const char *url, const char *agent, long total, long start, size_t count, http_op_t *op, int timeout);
