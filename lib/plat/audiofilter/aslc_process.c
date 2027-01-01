// SPDX-License-Identifier: MIT
/* libakaudiofilter/aslc_process.c: reconstructed from the machine code of Anyka's AK3918AV130
 * libakaudiofilter, which is published without its source.
 */
#include <stdint.h>
#include <string.h>

static void ak_aslc_update_xLevel(void *state, void *chan, uint32_t xLevel);
static void ak_aslc_update_kbAim(void *state, void *chan);
static uint32_t ak_aslc_getCurxMax(void *state, void *chan, int32_t *pcm, int nframes);
static int ak_aslc_update_kb(void *chan, int nframes);
static int aslc_getOutputPcm(void *state, int chan, int16_t *out, int nframes);
static int aslc_getOutputPcm32(void *state, int chan, int32_t *out, int nframes);
int ak_aslc_init(void *state);
void ak_aslc_destory(void *state);
void ak_aslc_clean(void *state);
int ak_aslc_SetMileStone(void *state, int *milestone);
int ak_aslc_SetTimeParam(void *state, void *param);
int ak_aslc_process(void *filter);

extern uintptr_t **g_sdlib_cb_V2_2;
extern uint32_t sdfilter_global_zone_mask;
extern void ak_aslc_clean(void *state);
extern unsigned int __aeabi_uidiv(unsigned int numerator, unsigned int denominator);
static uint32_t ak_aslc_getCurxMax(void *state, void *chan, int32_t *pcm, int nframes);
static void ak_aslc_update_xLevel(void *state, void *chan, uint32_t xLevel);
static void ak_aslc_update_kbAim(void *state, void *chan);
static int ak_aslc_update_kb(void *chan, int nframes);
static int aslc_getOutputPcm(void *state, int chan, int16_t *out, int nframes);
static int aslc_getOutputPcm32(void *state, int chan, int32_t *out, int nframes);

static void ak_aslc_update_xLevel(void *state, void *chan, uint32_t xLevel)
{
	char *aslc = state;
	char *ch = chan;
	uint32_t zerocnt;
	void (*printf_cb)(const char *, ...);

	if (xLevel < *(uint32_t *)(aslc + 0x24)) {
		zerocnt = *(uint32_t *)(ch + 0x18) + *(uint32_t *)(aslc + 0x18);
		*(uint32_t *)(ch + 0x18) = zerocnt;
		if (*(uint32_t *)(aslc + 0x28) < zerocnt)
			xLevel = 0x7ffff;
	} else {
		zerocnt = *(uint32_t *)(ch + 0x18);
		if (zerocnt != 0 && *(uint32_t *)(ch + 0x14) == 0x7ffff &&
		    (sdfilter_global_zone_mask & 4) != 0) {
			printf_cb = (void (*)(const char *, ...))((uintptr_t *)g_sdlib_cb_V2_2)[2];
			printf_cb("## aslc zerocnt: %d\n", zerocnt);
		}
		*(uint32_t *)(ch + 0x18) = 0;
	}
	*(uint32_t *)(ch + 0x14) = xLevel;
	*(uint32_t *)(ch + 0x28) = 1;
}

static void ak_aslc_update_kbAim(void *state, void *chan)
{
	char *aslc = state;
	char *ch = chan;
	uint32_t *stone;
	uint16_t nstone;
	uint32_t xLevel;
	uint32_t kbAim;
	uint32_t kbCur;
	uint32_t step;
	int last;
	int i;
	uint32_t x0;
	uint32_t y0;
	uint32_t x1;
	uint32_t y1;
	uint32_t slope;

	if (*(uint32_t *)(ch + 0x28) == 0)
		return;

	stone = *(uint32_t **)(aslc + 0x88);
	nstone = *(uint16_t *)(aslc + 0x8c);
	*(uint32_t *)(ch + 0x28) = 0;
	xLevel = *(uint32_t *)(ch + 0x14);
	if (xLevel == 0) {
		kbAim = (uint32_t)(*(int32_t *)(aslc + 0x2c) >> 3);
	} else if (xLevel <= stone[0]) {
		kbAim = (stone[1] << 12) / stone[0];
	} else {
		last = (int)nstone - 1;
		if (xLevel > stone[last * 2]) {
			kbAim = (uint32_t)((int32_t)(stone[last * 2 + 1] << 12) /
					   (int32_t)xLevel);
		} else {
			i = 0;
			if (last > 0) {
				do {
					if (xLevel >= stone[i * 2] &&
					    xLevel <= stone[i * 2 + 2])
						break;
					i++;
				} while (i < last);
			}
			i++;
			y0 = stone[i * 2 - 1];
			x0 = stone[i * 2 - 2];
			y1 = stone[i * 2 + 1];
			x1 = stone[i * 2];
			slope = ((y1 - y0) << 12) / (x1 - x0);
			kbAim = ((xLevel - x0) * slope + (y0 << 12)) / xLevel;
		}
	}

	*(uint32_t *)(ch + 8) = kbAim;
	kbCur = *(uint32_t *)(ch + 4);
	if (kbAim < kbCur)
		step = (*(uint32_t *)(aslc + 0xc) * (kbCur - kbAim)) >> 2;
	else
		step = (*(uint32_t *)(aslc + 0x10) * (kbAim - kbCur)) >> 4;
	if (step == 0)
		step = 1;
	*(uint32_t *)(ch + 0xc) = step;
}

static uint32_t ak_aslc_getCurxMax(void *state, void *chan, int32_t *pcm, int nframes)
{
	int32_t channels;
	int32_t n;
	int32_t i;
	int32_t sample;
	uint32_t mag;
	uint32_t maxv;

	(void)chan;
	if (*(int32_t *)state == 2) {
		channels = *(int32_t *)((char *)state + 0x20);
		n = channels * nframes;
		if (n == 0)
			return 0;
		maxv = 0;
		i = 0;
		do {
			sample = *pcm++;
			mag = (uint32_t)sample;
			mag = mag - (mag >> 31);
			mag ^= (uint32_t)((int32_t)mag >> 31);
			if ((int32_t)maxv < (int32_t)mag)
				maxv = mag;
			i++;
		} while (i != n);
		return maxv;
	}
	if (nframes <= 0)
		return 0;
	channels = *(int32_t *)((char *)state + 0x20);
	maxv = 0;
	i = 0;
	do {
		sample = *pcm;
		pcm += channels;
		mag = (uint32_t)sample;
		mag = mag - (mag >> 31);
		mag ^= (uint32_t)((int32_t)mag >> 31);
		if ((int32_t)maxv < (int32_t)mag)
			maxv = mag;
		i++;
	} while (i != nframes);
	return maxv;
}

static int ak_aslc_update_kb(void *chan, int nframes)
{
	char *ch = chan;
	uint32_t *out;
	uint32_t kbCur;
	uint32_t kbAim;
	uint32_t acc;
	uint32_t step;
	uint32_t delta;
	int i;

	out = *(uint32_t **)ch;
	kbCur = *(uint32_t *)(ch + 4);
	kbAim = *(uint32_t *)(ch + 8);
	if (kbCur > kbAim) {
		if (nframes < 1) {
			nframes = 0;
		} else {
			i = 0;
			do {
				acc = *(uint32_t *)(ch + 16);
				step = *(uint32_t *)(ch + 12);
				delta = (acc + step) >> 18;
				if (delta != 0) {
					*(uint32_t *)(ch + 16) = 0;
					if (delta < kbCur) {
						kbCur = kbCur - delta;
						kbAim = *(uint32_t *)(ch + 8);
						if (kbCur > kbAim) {
							*out++ = kbCur;
							i++;
							continue;
						}
					} else {
						kbCur = *(uint32_t *)(ch + 8);
					}
					kbAim = *(uint32_t *)(ch + 8);
					kbCur = kbAim;
					if (nframes > i) {
						do {
							*out++ = kbAim;
							i++;
						} while (i != nframes);
					} else {
						nframes = i;
					}
					break;
				}
				*(uint32_t *)(ch + 16) = acc + step;
				*out++ = kbCur;
				i++;
			} while (i != nframes);
		}
	} else if (kbCur < kbAim) {
		if (nframes < 1) {
			nframes = 0;
		} else {
			i = 0;
			do {
				acc = *(uint32_t *)(ch + 16);
				step = *(uint32_t *)(ch + 12);
				delta = (acc + step) >> 18;
				if (delta == 0) {
					*(uint32_t *)(ch + 16) = acc + step;
					*out++ = kbCur;
					i++;
					continue;
				}
				kbCur = kbCur + delta;
				*(uint32_t *)(ch + 16) = 0;
				kbAim = *(uint32_t *)(ch + 8);
				if (kbCur < kbAim) {
					*out++ = kbCur;
					i++;
					continue;
				}
				if (nframes > i) {
					do {
						*out++ = kbAim;
						i++;
					} while (i != nframes);
				} else {
					nframes = i;
				}
				kbCur = kbAim;
				break;
			} while (i != nframes);
		}
	} else if (nframes < 1) {
		nframes = 0;
	} else {
		i = 0;
		do {
			*out++ = kbCur;
			i++;
		} while (i != nframes);
	}
	*(uint32_t *)(ch + 4) = kbCur;
	return nframes;
}

static int aslc_getOutputPcm(void *state, int chan, int16_t *out, int nframes)
{
	char *aslc = state;
	int32_t *pcm;
	int32_t *gain;
	int32_t *gain_r;
	int32_t mode;
	int32_t prod;
	int32_t sample;
	int i;

	if (nframes < 1)
		return 0;
	pcm = (int32_t *)(*(uintptr_t *)(aslc + 0x9c) +
			  (uintptr_t)(*(int32_t *)(aslc + 0x20) * chan) * 4);
	gain = (int32_t *)(*(uintptr_t *)(aslc + 0x30) +
			   (uintptr_t)(*(int32_t *)(aslc + 0x94) << 2));
	mode = *(int32_t *)aslc;
	if (mode == 1) {
		gain_r = (int32_t *)(*(uintptr_t *)(aslc + 0x5c) +
				     (uintptr_t)(*(int32_t *)(aslc + 0x94) << 2));
		i = 0;
		do {
			prod = *gain++ * *pcm++;
			sample = prod >> 12;
			if ((prod >> 31) != (prod >> 27))
				sample = (prod >> 31) ^ 0x7fff;
			*out++ = (int16_t)sample;
			prod = *gain_r++ * *pcm++;
			sample = prod >> 12;
			if ((prod >> 31) != (prod >> 27))
				sample = (prod >> 31) ^ 0x7fff;
			*out++ = (int16_t)sample;
			i++;
		} while (i != nframes);
	} else if (mode == 0) {
		i = 0;
		do {
			prod = *gain++ * *pcm++;
			sample = prod >> 12;
			if ((prod >> 31) != (prod >> 27))
				sample = (prod >> 31) ^ 0x7fff;
			*out++ = (int16_t)sample;
			i++;
		} while (i != nframes);
	} else if (mode == 2) {
		i = 0;
		do {
			int32_t g = *gain++;

			prod = g * *pcm++;
			sample = prod >> 12;
			if ((prod >> 31) != (prod >> 27))
				sample = (prod >> 31) ^ 0x7fff;
			*out++ = (int16_t)sample;
			prod = g * *pcm++;
			sample = prod >> 12;
			if ((prod >> 31) != (prod >> 27))
				sample = (prod >> 31) ^ 0x7fff;
			*out++ = (int16_t)sample;
			i++;
		} while (i != nframes);
	}
	*(int32_t *)(aslc + 0x94) += nframes;
	return nframes;
}

static int aslc_getOutputPcm32(void *state, int chan, int32_t *out, int nframes)
{
	char *aslc = state;
	int32_t *pcm;
	int32_t *gain;
	int32_t *gain_r;
	int32_t mode;
	int i;

	if (nframes < 1)
		return 0;
	pcm = (int32_t *)(*(uintptr_t *)(aslc + 0x9c) +
			  (uintptr_t)(*(int32_t *)(aslc + 0x20) * chan) * 4);
	gain = (int32_t *)(*(uintptr_t *)(aslc + 0x30) +
			   (uintptr_t)(*(int32_t *)(aslc + 0x94) << 2));
	mode = *(int32_t *)aslc;
	if (mode == 1) {
		gain_r = (int32_t *)(*(uintptr_t *)(aslc + 0x5c) +
				     (uintptr_t)(*(int32_t *)(aslc + 0x94) << 2));
		i = 0;
		do {
			*out++ = (*gain++ * *pcm++) >> 12;
			*out++ = (*gain_r++ * *pcm++) >> 12;
			i++;
		} while (i != nframes);
	} else if (mode == 0) {
		i = 0;
		do {
			*out++ = (*gain++ * *pcm++) >> 12;
			i++;
		} while (i != nframes);
	} else if (mode == 2) {
		i = 0;
		do {
			int32_t g = *gain++;

			*out++ = (g * *pcm++) >> 12;
			*out++ = (g * *pcm++) >> 12;
			i++;
		} while (i != nframes);
	}
	*(int32_t *)(aslc + 0x94) += nframes;
	return nframes;
}

int ak_aslc_init(void *state)
{
	char *aslc = state;

	*(int32_t *)(aslc + 0x20) = 1;
	*(int32_t *)aslc = 0;
	*(int32_t *)(aslc + 0x24) = 0;
	*(uint32_t *)(aslc + 0x28) =
		((uint32_t)(*(int32_t *)(aslc + 0x1c) * 50)) / 1000u;
	*(int32_t *)(aslc + 0x98) = 2;
	return 0;
}

void ak_aslc_destory(void *state)
{
	void *buf;
	void (*free_cb)(void *);

	buf = *(void **)((char *)state + 0x88);
	if (buf != 0) {
		free_cb = (void (*)(void *))((uintptr_t *)g_sdlib_cb_V2_2)[1];
		free_cb(buf);
		*(void **)((char *)state + 0x88) = 0;
		*(uint16_t *)((char *)state + 0x8c) = 0;
	}
	buf = *(void **)((char *)state + 0x30);
	if (buf != 0) {
		free_cb = (void (*)(void *))((uintptr_t *)g_sdlib_cb_V2_2)[1];
		free_cb(buf);
		*(void **)((char *)state + 0x30) = 0;
	}
	buf = *(void **)((char *)state + 0x5c);
	if (buf == 0)
		return;
	free_cb = (void (*)(void *))((uintptr_t *)g_sdlib_cb_V2_2)[1];
	free_cb(buf);
	*(void **)((char *)state + 0x5c) = 0;
}

void ak_aslc_clean(void *state)
{
	char *aslc = state;
	uint32_t nbytes = *(uint32_t *)(aslc + 0x18) << 2;
	void *buf;

	buf = *(void **)(aslc + 0x30);
	if (buf != 0) {
		memset(aslc + 0x30, 0, 0x2c);
		*(void **)(aslc + 0x30) = buf;
		memset(buf, 0, nbytes);
		*(int32_t *)(aslc + 0x34) = *(int32_t *)(aslc + 0x2c) >> 3;
	}
	buf = *(void **)(aslc + 0x5c);
	if (buf != 0) {
		memset(aslc + 0x5c, 0, 0x2c);
		*(void **)(aslc + 0x5c) = buf;
		memset(buf, 0, nbytes);
		*(int32_t *)(aslc + 0x60) = *(int32_t *)(aslc + 0x2c) >> 3;
	}
	*(int32_t *)(aslc + 0x94) = 0;
	if (*(int32_t *)(aslc + 0x9c) != 0) {
		*(int32_t *)(aslc + 0xa4) = 0;
		*(int32_t *)(aslc + 0xa8) = 0;
		*(int32_t *)(aslc + 0x90) = 0;
	}
}

int ak_aslc_SetMileStone(void *state, int *milestone)
{
	char *aslc = state;
	void (*printf_cb)(const char *, ...);
	void *(*malloc_cb)(unsigned int);
	void (*free_cb)(void *);
	int count;
	int i;
	int kept;
	uint32_t *dst;
	uint32_t *old;
	int *src;

	count = milestone[0];
	if ((sdfilter_global_zone_mask & 0x10) != 0) {
		printf_cb = (void (*)(const char *, ...))((uintptr_t *)g_sdlib_cb_V2_2)[2];
		printf_cb("## aslc setMileStone:\n");
		if (count > 0) {
			src = milestone;
			for (i = 0; i < count; i++) {
				printf_cb = (void (*)(const char *, ...))((uintptr_t *)g_sdlib_cb_V2_2)[2];
				printf_cb("##\t(%d, %d)\n", src[1], src[2]);
				src += 2;
			}
		}
	}

	if (count > (int)*(uint16_t *)(aslc + 0x8c)) {
		malloc_cb = (void *(*)(unsigned int))((uintptr_t *)g_sdlib_cb_V2_2)[0];
		dst = malloc_cb((unsigned int)count << 3);
		memset(dst, 0, (unsigned int)count << 3);
		if (count <= 0) {
			kept = 0;
			goto replace;
		}
	} else {
		dst = *(uint32_t **)(aslc + 0x88);
		if (count <= 0) {
			kept = 0;
			goto store;
		}
	}

	dst[0] = (uint32_t)milestone[1];
	dst[1] = (uint32_t)milestone[2];
	kept = 1;
	src = milestone;
	for (i = 0; i < count; i++) {
		if (dst[(kept - 1) * 2] < (uint32_t)src[1]) {
			dst[kept * 2] = (uint32_t)src[1];
			dst[kept * 2 + 1] = (uint32_t)src[2];
			kept++;
		}
		src += 2;
	}

replace:
	old = *(uint32_t **)(aslc + 0x88);
	if (dst != old) {
		*(uint32_t **)(aslc + 0x88) = dst;
		if (old != 0) {
			free_cb = (void (*)(void *))((uintptr_t *)g_sdlib_cb_V2_2)[1];
			free_cb(old);
		}
	}
store:
	*(uint16_t *)(aslc + 0x8c) = (uint16_t)kept;
	return 0;
}

int ak_aslc_SetTimeParam(void *state, void *param)
{
	char *aslc = state;
	char *times = param;
	void (*printf_cb)(const char *, ...);
	void *(*malloc_cb)(unsigned int);
	void (*free_cb)(void *);
	int old_looklen;
	int look_ahead_ms;
	int sample_rate;
	int looklen;
	int half;
	int nsamp;
	int nbytes;
	int max_lenin;
	int cap;
	void *buf;

	old_looklen = *(int32_t *)(aslc + 0x14);
	look_ahead_ms = *(int32_t *)(times + 0x10);
	if ((sdfilter_global_zone_mask & 0x10) != 0) {
		printf_cb = (void (*)(const char *, ...))((uintptr_t *)g_sdlib_cb_V2_2)[2];
		printf_cb("## times: (%d, %d, %d) ms\n", look_ahead_ms,
			  *(int32_t *)(times + 0x14), *(int32_t *)(times + 0x18));
	}

	sample_rate = *(int32_t *)(aslc + 0x1c);
	looklen = (int)(((uint64_t)0x10624dd3u *
			 (uint32_t)(sample_rate * look_ahead_ms)) >> 38);
	if (looklen == 0) {
		looklen = 1;
		*(int32_t *)(aslc + 0x14) = 1;
		half = 1;
	} else {
		*(int32_t *)(aslc + 0x14) = looklen;
		half = (looklen + 1) >> 1;
		if (half == 0)
			half = 1;
	}
	*(int32_t *)(aslc + 0x18) = half;

	if (*(int32_t *)(times + 0x14) != 0) {
		nsamp = (int)(((uint64_t)0x10624dd3u *
			       (uint32_t)(sample_rate * *(int32_t *)(times + 0x14))) >> 38);
		if (nsamp < 1)
			nsamp = 1;
		*(int32_t *)(aslc + 0xc) = 0xfffff / (nsamp >> 1);
	}
	if (*(int32_t *)(times + 0x18) != 0) {
		nsamp = (int)(((uint64_t)0x10624dd3u *
			       (uint32_t)(sample_rate * *(int32_t *)(times + 0x18))) >> 38);
		if (nsamp < 1)
			nsamp = 1;
		*(int32_t *)(aslc + 0x10) = 0x3fffff / (nsamp >> 1);
	}

	if (old_looklen == looklen)
		return 0;

	buf = *(void **)(aslc + 0x30);
	if (buf != 0) {
		free_cb = (void (*)(void *))((uintptr_t *)g_sdlib_cb_V2_2)[1];
		free_cb(buf);
	}
	nbytes = half << 2;
	malloc_cb = (void *(*)(unsigned int))((uintptr_t *)g_sdlib_cb_V2_2)[0];
	buf = malloc_cb((unsigned int)nbytes);
	*(void **)(aslc + 0x30) = buf;
	if (buf == 0) {
		if ((sdfilter_global_zone_mask & 1) != 0) {
			printf_cb = (void (*)(const char *, ...))((uintptr_t *)g_sdlib_cb_V2_2)[2];
			printf_cb("## err: malloc failed, Lsz=%d\n", nbytes);
		}
		return -1;
	}

	buf = *(void **)(aslc + 0x5c);
	if (buf != 0) {
		free_cb = (void (*)(void *))((uintptr_t *)g_sdlib_cb_V2_2)[1];
		free_cb(buf);
		/* stock leaves +0x5c dangling unless mode == 1 reallocates it */
	}
	if (*(int32_t *)aslc == 1) {
		malloc_cb = (void *(*)(unsigned int))((uintptr_t *)g_sdlib_cb_V2_2)[0];
		buf = malloc_cb((unsigned int)nbytes);
		*(void **)(aslc + 0x5c) = buf;
		if (buf == 0) {
			if ((sdfilter_global_zone_mask & 1) != 0) {
				printf_cb = (void (*)(const char *, ...))((uintptr_t *)g_sdlib_cb_V2_2)[2];
				printf_cb("## err: malloc failed, Rsz=%d\n", nbytes);
			}
			return -1;
		}
	}

	max_lenin = *(uint16_t *)(aslc + 0x8e);
	if (max_lenin != 0) {
		buf = *(void **)(aslc + 0x9c);
		if (buf != 0) {
			free_cb = (void (*)(void *))((uintptr_t *)g_sdlib_cb_V2_2)[1];
			free_cb(buf);
		}
		cap = max_lenin + *(int32_t *)(aslc + 0x14);
		nbytes = cap * *(int32_t *)(aslc + 0x20) * 4;
		if ((sdfilter_global_zone_mask & 4) != 0) {
			printf_cb = (void (*)(const char *, ...))((uintptr_t *)g_sdlib_cb_V2_2)[2];
			printf_cb("## maxLenin=%d, looklen=%d, sz=%d\n",
				  max_lenin, *(int32_t *)(aslc + 0x14), nbytes);
		}
		malloc_cb = (void *(*)(unsigned int))((uintptr_t *)g_sdlib_cb_V2_2)[0];
		buf = malloc_cb((unsigned int)nbytes);
		if (buf == 0) {
			if ((sdfilter_global_zone_mask & 1) != 0) {
				printf_cb = (void (*)(const char *, ...))((uintptr_t *)g_sdlib_cb_V2_2)[2];
				printf_cb("## err: malloc failed, maxLenin=%d, looklen=%d, sz=%d\n",
					  max_lenin, *(int32_t *)(aslc + 0x14), nbytes);
			}
			return -1;
		}
		*(void **)(aslc + 0x9c) = buf;
		*(int32_t *)(aslc + 0xa0) = cap;
	}

	ak_aslc_clean(aslc);
	return 0;
}

int ak_aslc_process(void *filter)
{
	char *aslc;
	char *pcm_io;
	void *out;
	int n_in;
	int sample_bytes;
	int max_out;
	int chan;
	int pending;
	int n;
	int produced;
	int looklen;
	int half;
	int remain;
	int nframes;
	int32_t *pcm;
	void *chan_l;
	void *chan_r;
	uint32_t xlevel;
	int channels;

	aslc = *(char **)((char *)filter + 0x40);
	n_in = *(int32_t *)(aslc + 0xa8);
	pcm_io = *(char **)((char *)filter + 0x38);
	out = *(void **)(pcm_io + 0x10);
	sample_bytes = *(int32_t *)(aslc + 0x98);
	max_out = (int)__aeabi_uidiv((unsigned int)*(int32_t *)(pcm_io + 0x14),
				    (unsigned int)sample_bytes);
	max_out = (int)__aeabi_uidiv((unsigned int)max_out,
				    (unsigned int)*(int32_t *)(aslc + 0x20));
	chan = *(int32_t *)(aslc + 0xa4);
	pending = *(int32_t *)(aslc + 0x90);
	n = max_out < pending ? max_out : pending;
	produced = 0;
	if (n != 0) {
		*(int32_t *)(aslc + 0x90) = pending - n;
		if (sample_bytes == 2)
			produced = aslc_getOutputPcm(aslc, chan, out, n);
		else
			produced = aslc_getOutputPcm32(aslc, chan, out, n);
		chan += produced;
		if (produced >= max_out)
			goto finish;
	}

	looklen = *(int32_t *)(aslc + 0x14);
	if (n_in - chan < looklen)
		goto finish;

	chan_l = aslc + 0x30;
	chan_r = aslc + 0x5c;
	do {
		channels = *(int32_t *)(aslc + 0x20);
		pcm = (int32_t *)(*(char **)(aslc + 0x9c) + chan * channels * 4);
		xlevel = ak_aslc_getCurxMax(aslc, chan_l, pcm, looklen);
		ak_aslc_update_xLevel(aslc, chan_l, xlevel);
		ak_aslc_update_kbAim(aslc, chan_l);
		half = *(int32_t *)(aslc + 0x18);
		ak_aslc_update_kb(chan_l, half);
		if (*(int32_t *)aslc == 1) {
			pcm = (int32_t *)(*(char **)(aslc + 0x9c) +
					  (chan * channels + 1) * 4);
			xlevel = ak_aslc_getCurxMax(aslc, chan_r, pcm, looklen);
			ak_aslc_update_xLevel(aslc, chan_r, xlevel);
			ak_aslc_update_kbAim(aslc, chan_r);
			ak_aslc_update_kb(chan_r, half);
		}
		*(int32_t *)(aslc + 0x94) = 0;
		remain = max_out - produced;
		nframes = half;
		if (nframes > remain) {
			*(int32_t *)(aslc + 0x90) = nframes - remain;
			nframes = remain;
		}
		if (remain <= 0)
			break;
		channels = *(int32_t *)(aslc + 0x20);
		if (*(int32_t *)(aslc + 0x98) == 2)
			n = aslc_getOutputPcm(aslc, chan,
					      (int16_t *)out + produced * channels,
					      nframes);
		else
			n = aslc_getOutputPcm32(aslc, chan,
						(int32_t *)out + produced * channels,
						nframes);
		chan += n;
		produced += n;
		looklen = *(int32_t *)(aslc + 0x14);
	} while (n_in - chan >= looklen);

finish:
	n_in = *(int32_t *)(aslc + 0xa8);
	if (n_in > chan && chan > 0) {
		channels = *(int32_t *)(aslc + 0x20);
		memmove(*(void **)(aslc + 0x9c),
			*(char **)(aslc + 0x9c) + chan * channels * 4,
			(size_t)((n_in - chan) * channels * 4));
		*(int32_t *)(aslc + 0xa8) = n_in - chan;
		chan = 0;
	} else if (n_in == chan) {
		*(int32_t *)(aslc + 0xa8) = 0;
	}
	*(int32_t *)(aslc + 0xa4) = chan;
	return produced * *(int32_t *)(aslc + 0x20);
}

/* hidden in the stock object */
__asm__(".hidden ak_aslc_init");
__asm__(".hidden ak_aslc_destory");
__asm__(".hidden ak_aslc_clean");
__asm__(".hidden ak_aslc_SetMileStone");
__asm__(".hidden ak_aslc_SetTimeParam");
__asm__(".hidden ak_aslc_process");
