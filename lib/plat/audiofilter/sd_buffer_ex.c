// SPDX-License-Identifier: MIT
/* libakaudiofilter/sd_buffer_ex.c: reconstructed from the machine code of Anyka's AK3918AV130
 * libakaudiofilter, which is published without its source.
 */
#include <stdint.h>
#include <string.h>

void *sdbufex_get_rp_1_2(void *ex, int len, void **cb);
void sdbufex_update_rp_1_2(uint32_t **buffer);
void *sd_frame_in_get_rp_1_2(void *frame, int len, void **cb);
int sd_frame_in_update_rp_1_2(void *frame, int len);
void *sd_frame_out_get_wp_1_2(void *frame, int nbytes, void **cb);
int sd_frame_out_update_wp_1_2(void *frame, int nbytes);

extern const char STR_MALLOC_FAIL_V2_2[];
extern int sdbuf_get_dataLen__1_2(int *buf);
extern void *sdbuf_get_continuous_read_ptr__1_2(int *buf, int *len);
extern void sdbuf_destroy__1_2(int *buf, void **cb);
extern int sdbuf_init__1_2(int *buf, int size, void **cb);
extern int sdbuf_copy__1_2(int *buf, void *dst, int len, int flag);
extern void sdbuf_update_rp__1_2(uint32_t *buffer);

void *sdbufex_get_rp_1_2(void *ex, int len, void **cb)
{
	int *main_buf = *(int **)ex;
	int *cache = *((int **)ex + 1);
	void *ptr;
	int contig_len;

	if (sdbuf_get_dataLen__1_2(main_buf) < len)
		return 0;

	ptr = sdbuf_get_continuous_read_ptr__1_2(main_buf, &contig_len);
	if (len <= contig_len)
		return ptr;

	if ((uint32_t)len > (uint32_t)cache[2]) {
		sdbuf_destroy__1_2(cache, cb);
		if (sdbuf_init__1_2(cache, len, cb) == 0) {
			((void (*)(const char *, const char *))cb[2])(
				STR_MALLOC_FAIL_V2_2, "cache");
			return 0;
		}
	}

	cache[0] = 0;
	cache[1] = 0;
	sdbuf_copy__1_2(main_buf, (void *)cache[3], len, 1);
	cache[1] = cache[1] + len;
	return (void *)cache[3];
}

void sdbufex_update_rp_1_2(uint32_t **buffer)
{
    sdbuf_update_rp__1_2(*buffer);
}

void *sd_frame_in_get_rp_1_2(void *frame, int len, void **cb)
{
	int *in = *(int **)frame;
	int *cache = *((int **)frame + 1);
	int contig;
	int need;
	int ncopy;

	*((unsigned char *)frame + 8) = 0;

	if (cache[1] == cache[0]) {
		contig = in[1] - in[0];
		if (contig >= len) {
			*((unsigned char *)frame + 8) = 1;
			return (char *)in[3] + in[0];
		}
		if (cache[3] == 0 && sdbuf_init__1_2(cache, len, cb) == 0) {
			((void (*)(const char *, const char *))cb[2])(
				STR_MALLOC_FAIL_V2_2, "in frame");
			return 0;
		}
		memcpy((void *)cache[3], (char *)in[3] + in[0], (size_t)contig);
		in[0] = in[0] + contig;
		cache[0] = 0;
		cache[1] = contig;
		return 0;
	}

	need = cache[0] - cache[1] + len;
	if (need != 0) {
		ncopy = in[1] - in[0];
		if (ncopy >= need)
			ncopy = need;
		memcpy((char *)cache[3] + cache[1], (char *)in[3] + in[0],
		       (size_t)ncopy);
		in[0] = in[0] + ncopy;
		cache[1] = cache[1] + ncopy;
		if ((uint32_t)len > (uint32_t)(cache[1] - cache[0]))
			return 0;
	}

	*((unsigned char *)frame + 8) = 2;
	return (void *)cache[3];
}

int sd_frame_in_update_rp_1_2(void *frame, int len)
{
	uint8_t mode = *((uint8_t *)frame + 8);

	if (mode == 1) {
		int *rp = *(int **)frame;

		*rp = *rp + len;
	} else if (mode == 2) {
		int *pair = *((int **)frame + 1);

		pair[0] = pair[0] + len;
		if (pair[0] == pair[1]) {
			pair[0] = 0;
			pair[1] = 0;
		}
	}
	return 1;
}

void *sd_frame_out_get_wp_1_2(void *frame, int nbytes, void **cb)
{
	int *out = *(int **)frame;
	int *cache = *((int **)frame + 1);
	uint32_t space;

	if (cache[1] != cache[0])
		return 0;

	cache[0] = 0;
	cache[1] = 0;
	*((unsigned char *)frame + 8) = 0;

	space = (uint32_t)out[2] - (uint32_t)out[1];
	if (space >= (uint32_t)nbytes) {
		*((unsigned char *)frame + 8) = 1;
		return (char *)out[3] + out[1];
	}

	if (cache[3] == 0 && sdbuf_init__1_2(cache, nbytes, cb) == 0) {
		((void (*)(const char *, const char *))cb[2])(
			STR_MALLOC_FAIL_V2_2, "out frame");
		return 0;
	}

	*((unsigned char *)frame + 8) = 2;
	return (void *)cache[3];
}

int sd_frame_out_update_wp_1_2(void *frame, int nbytes)
{
	uint32_t *out = *(uint32_t **)frame;
	signed char mode = *(signed char *)((char *)frame + 8);
	uint32_t *in;
	int produced;
	int space;
	int ncopy;

	if (mode == 1) {
		out[1] = out[1] + (uint32_t)nbytes;
	} else if (mode == 2) {
		in = *(uint32_t **)((char *)frame + 4);
		in[1] = in[1] + (uint32_t)nbytes;
		produced = (int)(in[1] - in[0]);
		space = (int)(out[2] - out[1]);
		ncopy = space;
		if (space >= produced)
			ncopy = produced;
		memcpy((char *)out[3] + out[1], (char *)in[3] + in[0], (size_t)ncopy);
		out[1] = out[1] + (uint32_t)ncopy;
		in[0] = in[0] + (uint32_t)ncopy;
	}
	return 1;
}

