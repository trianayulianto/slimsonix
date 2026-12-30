#include <assert.h>
#include "src/system/library/webmogg.h"

int main(void) {
	webm_index idx = {0};
	uint8_t h[] = {0x1f,0x43,0xb6,0x75,0x94,0xe7,0x82,0,0};
	uint64_t offset, skip;
#define SEEK(ms) webm_locate(&idx,200,3000,ms,312,80,&offset,&skip)
#define ADD(at) webm_cluster(&idx,h,sizeof h,at,200,1000000)
	assert(ADD(100) && idx.next == 125 && !SEEK(2999));
	assert(!ADD(125)); // duplicate timestamp
	h[4] = 0xad; h[7] = 3; h[8] = 232;
	assert(ADD(125) && idx.next == 175);
	h[4] = 0x94; h[7] = 7; h[8] = 208;
	assert(ADD(175));
	assert(SEEK(1500) && offset == 125 && skip == 24000);
	assert(SEEK(2999) && offset == 175 && skip == 999*48);
	assert(SEEK(1084) && offset == 100 && skip == 1084*48);
	assert(!SEEK(3000));
	idx.count = WEBM_POINTS;
	assert(!ADD(200));
	idx.count = 0;
	h[4] = 0xff;
	assert(!ADD(100));
	h[4] = 0x94; h[6] = 0x89;
	assert(!ADD(100));
}
