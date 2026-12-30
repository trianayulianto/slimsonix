bool webm_cluster(webm_index *idx, const uint8_t *d, size_t len, uint64_t offset, uint64_t total, uint32_t scale_ns) {
	uint32_t id;
	size_t pos;
	uint64_t size;
	bool unknown;
	if (!idx || !d || !scale_ns || idx->count >= WEBM_POINTS || offset > total || len > total - offset ||
		(idx->count && offset != idx->next) ||
		peek_header(d,len,0,&id,&pos,&size,&unknown) != EL_READY || id != ID_CLUSTER || unknown ||
		size > total - offset - pos) return false;
	uint64_t end = offset + pos + size;
	if (len > end - offset) len = end - offset;
	while (pos < len) {
		if (peek_header(d,len,pos,&id,&pos,&size,&unknown) != EL_READY || unknown || size > len-pos) return false;
		if (id == 0xe7) {
			if (!size || size > 8) return false;
			uint64_t ticks = read_uint(d,pos,pos+size);
			if (ticks > UINT64_MAX / scale_ns / 48) return false;
			uint64_t frame = ticks * scale_ns * 48 / 1000000;
			if (idx->count && frame <= idx->points[idx->count-1].frame) return false;
			idx->points[idx->count++] = (webm_point){offset,frame};
			idx->next = end;
			return true;
		}
		pos += size;
	}
	return false;
}

bool webm_locate(const webm_index *idx, uint64_t total, uint32_t duration_ms, uint32_t ms,
				 uint16_t pre_skip, uint32_t preroll_ms, uint64_t *offset, uint64_t *discard) {
	if (!idx || !idx->count || idx->count > WEBM_POINTS || idx->next > total || ms >= duration_ms) return false;
	uint64_t target = (uint64_t)ms * 48;
	uint64_t warm = (uint64_t)preroll_ms * 48 + pre_skip;
	uint64_t start = target > warm ? target - warm : 0;
	unsigned i = idx->count - 1;
	if (idx->next != total && idx->points[i].frame < start) return false;
	while (i && idx->points[i].frame > start) i--;
	if (idx->points[i].frame > target) return false;
	*offset = idx->points[i].offset;
	*discard = target - idx->points[i].frame;
	return true;
}

// Direct retains only the initialization bytes before the first Cluster.
bool webm_init_length(const uint8_t *d, size_t len, size_t *init, uint32_t *scale) {
	uint32_t id;
	size_t p, end;
	bool unknown;
	uint64_t size;
	if (peek_element(d, len, 0, &id, &p, &end, &unknown) != EL_READY || id != ID_EBML || unknown || peek_header(d, len, end, &id, &p, &size, &unknown) != EL_READY || id != ID_SEGMENT)
		return false;
	*scale = 1000000;
	while (p < len) {
		size_t at = p;
		if (peek_header(d, len, p, &id, &p, &size, &unknown) != EL_READY || unknown)
			return false;
		if (id == ID_CLUSTER) {
			*init = at;
			return true;
		}
		if (size > len - p)
			return false;
		end = p + size;
		if (id == 0x1549a966)
			while (p < end) { // Info
				if (peek_header(d, end, p, &id, &p, &size, &unknown) != EL_READY || unknown || size > end - p)
					return false;
				if (id == 0x2ad7b1) {
					if (!size || size > 4)
						return false;
					*scale = read_uint(d, p, p + size);
				}
				p += size;
			}
		p = end;
	}
	return false;
}
