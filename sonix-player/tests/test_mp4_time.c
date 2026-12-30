#include <assert.h>
#include "src/system/library/mp4adts.h"

int main(void) {
	uint8_t d[68] = {0,0,0,68,'s','i','d','x', [19]=100, [27]=2, [31]=3,
		[35]=70, [39]=100, [47]=210, [51]=200, [59]=50, [63]=50};
	mp4_point p;
	assert(mp4_locate(d,68,400,1250,48000,&p) && p.offset == 140 && p.discard == 12000);
	assert(mp4_locate(d,68,400,3490,48000,&p) && p.offset == 350 && p.discard == 23520);
	assert(mp4_locate(d,68,400,0,48000,&p) && p.offset == 70 && p.duration_ms == 3500);
	assert(!mp4_locate(d,68,400,3500,48000,&p));
	assert(!mp4_locate(d,68,399,0,48000,&p));
	assert(!mp4_locate(d,67,400,0,48000,&p));
	assert(!mp4_locate(d,MP4_PREFIX_MAX+1,999999,0,48000,&p));
	d[56] = 128;
	assert(!mp4_locate(d,68,400,0,48000,&p));
	d[19] = 0;
	assert(!mp4_locate(d,68,400,0,48000,&p));
}
