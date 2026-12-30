#include "decode_source.h"

bool decoder_open_source(decode_source *s) {
	if (s && s->close && s->read && s->seek && s->cancel && s->prime && s->prime(s) &&
		s->rate && s->channels && s->channels <= 2 && s->duration_ms) return true;
	decoder_source_close(s);
	return false;
}

int decoder_source_read(decode_source *s, short *pcm, int frames, bool wait) {
	if (!s || !s->read || !pcm || frames <= 0) return SR_ERROR;
	return s->read(s->ctx, pcm, frames, wait);
}

bool decoder_source_seek(decode_source *s, uint32_t ms) {
	return s && s->seek && ms < s->duration_ms && s->seek(s->ctx, ms);
}

void decoder_source_cancel(decode_source *s) {
	if (s && s->cancel) s->cancel(s->ctx);
}

void decoder_source_close(decode_source *s) {
	if (!s || !s->close) return;
	s->close(s->ctx);
	*s = (decode_source){0};
}
