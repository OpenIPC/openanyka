// SPDX-License-Identifier: MIT
/* libakaudiofilter/intersect.c: reconstructed from the machine code of Anyka's AK3918AV130
 * libakaudiofilter, which is published without its source.
 */
#include <stdint.h>
#include <string.h>

static void freeHashMap(void *hash);
void intersect_deinit(void *intersect);
void *intersect_init(int nfreq);
void intersect(void *intersect, short *idx_a, int n_a, short *idx_b, short n_b);

extern uintptr_t **g_sdlib_cb_V2_2;
static void freeHashMap(void *hash);
extern void intersect_deinit(void *intersect);

static void freeHashMap(void *hash)
{
	void (*free_cb)(void *);

	if (hash == 0)
		return;
	if (*(void **)hash != 0) {
		free_cb = (void (*)(void *))((uintptr_t *)g_sdlib_cb_V2_2)[1];
		free_cb(*(void **)hash);
	}
	free_cb = (void (*)(void *))((uintptr_t *)g_sdlib_cb_V2_2)[1];
	free_cb(hash);
}

void intersect_deinit(void *intersect)
{
	void (*free_cb)(void *);
	void *out;

	if (intersect == 0)
		return;
	freeHashMap(*(void **)intersect);
	out = *(void **)((char *)intersect + 4);
	if (out != 0) {
		free_cb = (void (*)(void *))((uintptr_t *)g_sdlib_cb_V2_2)[1];
		free_cb(out);
	}
	free_cb = (void (*)(void *))((uintptr_t *)g_sdlib_cb_V2_2)[1];
	free_cb(intersect);
}

void *intersect_init(int nfreq)
{
	void *(*malloc_cb)(unsigned int);
	void *intersect;
	void *hash;
	void *buckets;
	void *out;
	unsigned int bucket_bytes;
	unsigned int out_bytes;

	malloc_cb = (void *(*)(unsigned int))((uintptr_t *)g_sdlib_cb_V2_2)[0];
	intersect = malloc_cb(12);
	if (intersect == 0)
		return 0;
	memset(intersect, 0, 12);
	*(uint16_t *)((char *)intersect + 8) = 0;

	malloc_cb = (void *(*)(unsigned int))((uintptr_t *)g_sdlib_cb_V2_2)[0];
	hash = malloc_cb(8);
	if (hash == 0) {
		freeHashMap(hash);
		*(void **)intersect = 0;
		intersect_deinit(intersect);
		return 0;
	}
	memset(hash, 0, 8);
	*(uint16_t *)((char *)hash + 4) = (uint16_t)nfreq;

	bucket_bytes = (unsigned int)nfreq << 2;
	malloc_cb = (void *(*)(unsigned int))((uintptr_t *)g_sdlib_cb_V2_2)[0];
	buckets = malloc_cb(bucket_bytes);
	if (buckets == 0) {
		*(void **)hash = 0;
		freeHashMap(hash);
		*(void **)intersect = 0;
		intersect_deinit(intersect);
		return 0;
	}
	memset(buckets, 0, bucket_bytes);
	*(void **)hash = buckets;
	*(void **)intersect = hash;

	out_bytes = (unsigned int)nfreq << 1;
	malloc_cb = (void *(*)(unsigned int))((uintptr_t *)g_sdlib_cb_V2_2)[0];
	out = malloc_cb(out_bytes);
	if (out == 0) {
		*(void **)((char *)intersect + 4) = 0;
		intersect_deinit(intersect);
		return 0;
	}
	memset(out, 0, out_bytes);
	*(void **)((char *)intersect + 4) = out;
	return intersect;
}

/*
 * Hash-set intersection of two short index lists.
 * intersect+0: hash { buckets at +0, nfreq as signed short at +4 }
 * intersect+4: output short array
 * intersect+8: output count as signed short
 * Each bucket is 4 bytes: key short at +0, live flag short at +2.
 * Remainder addressing sign-extends the low 16 bits of idivmod's
 * remainder, matching lsl #16 / asr #14.
 */
void intersect(void *intersect, short *idx_a, int n_a, short *idx_b, short n_b)
{
	void *hash;
	short *buckets;
	short *out;
	int16_t nfreq;
	int16_t count;
	int16_t rem;
	int i;
	int off;
	short val;

	if (n_a < 1) {
		*(short *)((char *)intersect + 8) = 0;
		return;
	}

	hash = *(void **)intersect;
	nfreq = *(int16_t *)((char *)hash + 4);
	memset(*(void **)hash, 0, (int)nfreq << 2);

	hash = *(void **)intersect;
	buckets = *(short **)hash;
	nfreq = *(int16_t *)((char *)hash + 4);
	for (i = 0; i < n_a; i++) {
		val = idx_a[i];
		rem = (int16_t)(val % nfreq);
		off = (int)rem * 2;
		buckets[off] = val;
		buckets[off + 1] = 1;
	}

	count = 0;
	if (n_b >= 1) {
		out = *(short **)((char *)intersect + 4);
		for (i = 0; i < n_b; i++) {
			val = idx_b[i];
			nfreq = *(int16_t *)((char *)hash + 4);
			rem = (int16_t)(val % nfreq);
			off = (int)rem * 2;
			if (buckets[off] != val)
				continue;
			if (buckets[off + 1] == 0)
				continue;
			out[count] = buckets[off];
			count = (int16_t)(count + 1);
			nfreq = *(int16_t *)((char *)hash + 4);
			rem = (int16_t)(val % nfreq);
			off = (int)rem * 2;
			buckets[off] = val;
			buckets[off + 1] = 0;
		}
	}
	*(short *)((char *)intersect + 8) = count;
}

/* hidden in the stock object */
__asm__(".hidden intersect_deinit");
__asm__(".hidden intersect_init");
__asm__(".hidden intersect");
