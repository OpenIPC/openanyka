// SPDX-License-Identifier: MIT
/* libakaudiofilter/howling_detection.c: reconstructed from the machine code of Anyka's AK3918AV130
 * libakaudiofilter, which is published without its source.
 */
#include <stdint.h>
#include <string.h>

static int32_t hd_qadd(int32_t a, int32_t b);
static int32_t hd_qsub(int32_t a, int32_t b);
static int32_t atan_poly(int32_t x);
static int atan_bits(int32_t ratio);
static int32_t atan_recip(int32_t ratio, int bits);
static int calculateAngle(int y, int x);
int papr(int *mag, int nfreq, short *bands, int *means, int thresh, short *idx);
int ptpr(int *mag, int n, int thresh, short *idx);
int pnpr(int *mag, int nfreq, short *bands, int thresh, short *idx);
int phpr(int *mag, int n, int thresh, short *idx);
int ipmp(unsigned short *hist, int nfreq, int nframes, int thresh, short *idx);
int imsd(int *mag, short *idx, int n, int hist, int thresh, short *out);
void unwrap(int *phase, int n, int thresh);
int screening(int *mag, short *cur, short *hist, int nfreq, short *idx, short nidx, short *out);
void howlingDetectionDeInit(void *state);
void *howlingDetectionInit(int fft_size, void *params, int sample_rate);
static int32_t howling_qadd(int32_t a, int32_t b);
static int32_t howling_smulwb(int32_t rn, int16_t rm);
void howlingDetection(void *state, void *pcm, int len);
void *howlingDetectionGetDecisionFeature(void *state);
int howlingDetectionSetParams(void *state, void *params);
void *howlingDetectionGetInputBuf(void *state, short *len);
void *howlingDetectionGetWinBuf(void *state, short *len);
void *howlingDetectionGetFreqDataBuf(void *state);
void *howlingDetectionGetPowerBuf(void *state);

static int calculateAngle(int y, int x);
extern void unwrap(int *phase, int n, int thresh);
extern uintptr_t **g_sdlib_cb_V2_2;
extern void intersect_deinit(void *intersect);
extern void fftDeInit(void *fft);
extern void howlingDetectionDeInit(void *state);
extern void *intersect_init(int nfreq);
extern void *fftInit(int fft_size);
extern uint32_t sdfilter_global_zone_mask;
extern void fftProcess(void *fft, int16_t *in, int16_t *out);
extern int ak_log10(int x);
extern int papr(int *mag, int nfreq, short *bands, int *means, int thresh,
		short *idx);
extern int phpr(int *mag, int n, int thresh, short *idx);
extern void intersect(void *intersect, short *idx_a, int n_a, short *idx_b,
		      short n_b);
extern int screening(int *mag, short *cur, short *hist, int nfreq, short *idx,
		     short nidx, short *out);

static int32_t hd_qadd(int32_t a, int32_t b)
{
	int64_t sum = (int64_t)a + (int64_t)b;

	if (sum > 2147483647)
		return 2147483647;
	if (sum < -2147483647 - 1)
		return (int32_t)0x80000000;
	return (int32_t)sum;
}

static int32_t hd_qsub(int32_t a, int32_t b)
{
	int64_t diff = (int64_t)a - (int64_t)b;

	if (diff > 2147483647)
		return 2147483647;
	if (diff < -2147483647 - 1)
		return (int32_t)0x80000000;
	return (int32_t)diff;
}

static int32_t atan_poly(int32_t x)
{
	int32_t t;

	t = hd_qadd(0x4000, x * 0x1348);
	t = hd_qadd((int32_t)0xffffd159, t >> 15);
	t = (int16_t)t;
	t = hd_qadd(0x4000, x * t);
	t = hd_qadd(-21, t >> 15);
	t = (int16_t)t;
	t = hd_qadd(0x4000, x * t);
	t = hd_qadd(0x7fff, t >> 15);
	t = (int16_t)t;
	t = hd_qadd(0x4000, t * x);
	return (t << 1) >> 17;
}

static int atan_bits(int32_t ratio)
{
	uint32_t value;
	int bits;

	if (ratio >= 0x10000) {
		value = (uint32_t)ratio >> 16;
		bits = (value > 255) ? 24 : 16;
	} else {
		value = (uint32_t)ratio;
		bits = 8;
	}
	value >>= 8;
	if (value > 15) {
		value >>= 4;
		bits += 4;
	}
	if (value > 3) {
		value >>= 2;
		bits += 2;
	}
	if (value != 1)
		bits += 1;
	return bits;
}

static int32_t atan_recip(int32_t ratio, int bits)
{
	int32_t scaled;
	int32_t q;
	int32_t ang;

	scaled = (int16_t)(ratio >> (bits - 14));
	q = (int32_t)(0x7fff << (29 - bits)) / scaled;
	ang = atan_poly((int16_t)q);
	return hd_qsub(0x64880000, ang << 16) >> 16;
}

static int calculateAngle(int y, int x)
{
	int32_t ratio;
	int bits;
	int32_t ang;

	if (x > 0) {
		ratio = (y << 15) / x;
		if (ratio <= 0x7fff)
			return atan_poly((int16_t)ratio);
		bits = atan_bits(ratio);
		if (bits > 28)
			return 0x6488;
		return atan_recip(ratio, bits);
	}

	if (y >= 0 && x < 0) {
		ratio = (y << 15) / x;
		return atan_poly((int16_t)ratio) + 0xc910;
	}

	if (x < 0 && y < 0) {
		ratio = (y << 15) / x;
		if (ratio <= 0x7fff)
			return atan_poly(ratio) - 0xc910;
		bits = atan_bits(ratio);
		if (bits > 28)
			return (int32_t)0xffff9b78;
		return atan_recip(ratio, bits) - 0xc910;
	}

	if (y > 0 && x == 0)
		return 0x6488;
	if (y < 0 && x == 0)
		return (int32_t)0xffff9b78;
	return 0;
}

int papr(int *mag, int nfreq, short *bands, int *means, int thresh, short *idx)
{
	short count;
	short i;
	short end;
	int delta;

	(void)nfreq;
	count = 0;
	i = bands[0];
	end = bands[1];
	if (i <= end) {
		do {
			delta = mag[i] - means[0];
			if (delta > thresh) {
				idx[count] = i;
				count = (short)(count + 1);
			}
			i = (short)(i + 1);
		} while (i <= end);
	}
	i = bands[2];
	end = bands[3];
	if (i <= end) {
		do {
			delta = mag[i] - means[1];
			if (delta > thresh) {
				idx[count] = i;
				count = (short)(count + 1);
			}
			i = (short)(i + 1);
		} while (i <= end);
	}
	/* stock scans the last band with an exclusive end */
	i = bands[4];
	end = bands[5];
	if (i < end) {
		do {
			delta = mag[i] - means[2];
			if (delta > thresh) {
				idx[count] = i;
				count = (short)(count + 1);
			}
			i = (short)(i + 1);
		} while (i < end);
	}
	return count;
}

int ptpr(int *mag, int n, int thresh, short *idx)
{
	short count = 0;
	short i;

	if (n <= 0)
		return 0;
	i = 0;
	do {
		if (mag[i] > thresh) {
			idx[count] = i;
			count = (short)(count + 1);
		}
		i = (short)(i + 1);
	} while (n != i);
	return count;
}

int pnpr(int *mag, int nfreq, short *bands, int thresh, short *idx)
{
	short count;
	short i;
	short end;
	int low_thr;
	int high_thr;

	(void)nfreq;
	count = 0;
	low_thr = thresh - 0x10000;
	i = bands[0];
	end = bands[1];
	if (i <= end) {
		do {
			if (mag[i] - mag[i + 4] > low_thr &&
			    mag[i] - mag[i + 5] > low_thr) {
				idx[count] = i;
				count = (short)(count + 1);
			}
			i = (short)(i + 1);
		} while (i <= end);
	}

	i = bands[2];
	end = bands[3];
	if (i <= end) {
		do {
			if (mag[i] - mag[i - 5] > thresh &&
			    mag[i] - mag[i - 4] > thresh &&
			    mag[i] - mag[i + 4] > thresh &&
			    mag[i] - mag[i + 5] > thresh) {
				idx[count] = i;
				count = (short)(count + 1);
			}
			i = (short)(i + 1);
		} while (i <= end);
	}

	high_thr = thresh + 0x10000;
	i = bands[4];
	end = bands[5];
	if (i > end)
		return count;
	do {
		if (i < end - 4) {
			if (mag[i] - mag[i - 5] > high_thr &&
			    mag[i] - mag[i - 4] > high_thr &&
			    mag[i] - mag[i + 4] > high_thr &&
			    mag[i] - mag[i + 5] > high_thr) {
				idx[count] = i;
				count = (short)(count + 1);
			}
		} else {
			if (mag[i] - mag[i - 5] > high_thr &&
			    mag[i] - mag[i - 4] > high_thr) {
				idx[count] = i;
				count = (short)(count + 1);
			}
		}
		i = (short)(i + 1);
	} while (i <= end);
	return count;
}

int phpr(int *mag, int n, int thresh, short *idx)
{
	short count;
	short bin;
	short nnb;
	short k;
	short nb[3];
	int twice;
	int thrice;

	if (n <= 0)
		return 0;

	count = 0;
	for (bin = 0; bin < n; bin = (short)(bin + 1)) {
		nb[0] = (short)((bin + 1) / 2);
		nnb = 1;
		twice = bin * 2;
		if (twice < n) {
			nb[nnb] = (short)twice;
			nnb = (short)(nnb + 1);
		}
		thrice = bin * 3;
		if (thrice < n) {
			nb[nnb] = (short)thrice;
			nnb = (short)(nnb + 1);
		}
		for (k = 0; k < nnb; k = (short)(k + 1)) {
			if (mag[bin] - mag[nb[k]] <= thresh)
				break;
		}
		if (k == nnb) {
			idx[count] = bin;
			count = (short)(count + 1);
		}
	}
	return count;
}

/* IPMP: count frames in hist[nframes][nfreq] whose per-bin sum meets thresh. */
int ipmp(unsigned short *hist, int nfreq, int nframes, int thresh, short *idx)
{
	short nfound;
	short bin;
	short row;
	short sum;

	if (nfreq <= 0)
		return 0;

	nfound = 0;
	bin = 0;
	do {
		sum = 0;
		if (nframes != 0) {
			row = 0;
			do {
				sum = (short)(sum + hist[row * nfreq + bin]);
				row = (short)(row + 1);
			} while (row < nframes);
		}
		if (thresh <= sum) {
			idx[nfound] = bin;
			nfound = (short)(nfound + 1);
		}
		bin = (short)(bin + 1);
	} while (bin < nfreq);
	return nfound;
}

int imsd(int *mag, short *idx, int n, int hist, int thresh, short *out)
{
	short nfound;
	short i;
	short k;
	short j;
	int freq;
	int last;
	int sum;
	int mean;
	int acc;
	int avg;

	if (n < 1)
		return 0;

	nfound = 0;
	i = 0;
	do {
		acc = 0;
		if (hist > 0) {
			freq = idx[i];
			last = mag[hist * n + freq];
			sum = 0;
			k = 0;
			do {
				sum += (mag[k * n + freq] - last) / (hist - k);
				k++;
			} while ((short)k < hist);
			mean = sum / hist;
			if (hist > 1) {
				j = 1;
				do {
					last = mag[j * n + freq];
					sum = 0;
					k = 0;
					do {
						sum += (mag[k * n + freq] - last) / (j - k);
						k++;
					} while ((short)k < j);
					acc += mean - sum / j;
					j = (short)(j + 1);
				} while (j < hist);
			}
		}
		avg = acc / (hist - 1);
		avg = avg - (int)((unsigned int)avg >> 31);
		avg ^= avg >> 31;
		if (avg < thresh) {
			out[nfound] = idx[i];
			nfound = (short)(nfound + 1);
		}
		i = (short)(i + 1);
	} while (n != i);
	return nfound;
}

void unwrap(int *phase, int n, int thresh)
{
	int i;
	int prev;
	int corr;
	int cur;
	int diff;
	int quot;
	int nwrap;
	const int two_pi = 0x19220;
	const int step = 3217;

	if (n <= 1)
		return;
	prev = phase[0];
	corr = 0;
	for (i = 1; i < n; i++) {
		cur = phase[i];
		diff = cur - prev;
		if (diff > thresh) {
			quot = (diff - thresh) / step;
			nwrap = (quot + 16) / 32;
			corr -= nwrap * two_pi;
		} else if (diff < -thresh) {
			quot = (-thresh - diff) / step;
			nwrap = (quot + 16) / 32;
			corr += nwrap * two_pi;
		}
		prev = cur + corr;
		phase[i] = prev;
	}
}

int screening(int *mag, short *cur, short *hist, int nfreq, short *idx,
	      short nidx, short *out)
{
	short nfound;
	short i;
	short bin;
	short last;
	int phase[3];
	int delta;
	short *hp;
	int k;

	if (nidx < 1)
		return 0;

	nfound = 0;
	for (i = 0; i < nidx; i = (short)(i + 1)) {
		bin = idx[i];
		phase[2] = calculateAngle(cur[bin * 2 + 1], cur[bin * 2]);
		hp = hist + bin * 2;
		for (k = 0; k < 2; k++) {
			phase[k] = calculateAngle(hp[1], hp[0]);
			hp += nfreq * 2;
		}
		unwrap(phase, 3, 0xc910);
		delta = phase[2] + phase[0] - (phase[1] << 1);
		delta = delta - (int)((unsigned int)delta >> 31);
		delta ^= delta >> 31;
		if (delta > 0xb2b)
			continue;
		if (nfound == 0) {
			out[0] = bin;
			nfound = 1;
			continue;
		}
		last = out[nfound - 1];
		if ((int)bin - 2 > (int)last) {
			nfound = (short)(nfound + 1);
			out[nfound - 1] = bin;
			continue;
		}
		if (mag[last] < mag[bin])
			out[nfound - 1] = bin;
	}
	return nfound;
}

void howlingDetectionDeInit(void *state)
{
	void (*free_cb)(void *);
	void *ptr;

	ptr = *(void **)((char *)state + 0x7c);
	if (ptr != 0) {
		free_cb = (void (*)(void *))((uintptr_t *)g_sdlib_cb_V2_2)[1];
		free_cb(ptr);
	}
	ptr = *(void **)((char *)state + 0x40);
	if (ptr != 0) {
		free_cb = (void (*)(void *))((uintptr_t *)g_sdlib_cb_V2_2)[1];
		free_cb(ptr);
	}
	ptr = *(void **)((char *)state + 0x48);
	if (ptr != 0) {
		free_cb = (void (*)(void *))((uintptr_t *)g_sdlib_cb_V2_2)[1];
		free_cb(ptr);
	}
	ptr = *(void **)((char *)state + 0x50);
	if (ptr != 0) {
		free_cb = (void (*)(void *))((uintptr_t *)g_sdlib_cb_V2_2)[1];
		free_cb(ptr);
	}
	ptr = *(void **)((char *)state + 0x58);
	if (ptr != 0) {
		free_cb = (void (*)(void *))((uintptr_t *)g_sdlib_cb_V2_2)[1];
		free_cb(ptr);
	}
	ptr = *(void **)((char *)state + 0x60);
	if (ptr != 0) {
		free_cb = (void (*)(void *))((uintptr_t *)g_sdlib_cb_V2_2)[1];
		free_cb(ptr);
	}
	ptr = *(void **)((char *)state + 0x68);
	if (ptr != 0) {
		free_cb = (void (*)(void *))((uintptr_t *)g_sdlib_cb_V2_2)[1];
		free_cb(ptr);
	}
	ptr = *(void **)((char *)state + 0x6c);
	if (ptr != 0) {
		free_cb = (void (*)(void *))((uintptr_t *)g_sdlib_cb_V2_2)[1];
		free_cb(ptr);
	}
	intersect_deinit(*(void **)((char *)state + 0x80));
	fftDeInit(*(void **)state);
	ptr = *(void **)((char *)state + 4);
	if (ptr != 0) {
		free_cb = (void (*)(void *))((uintptr_t *)g_sdlib_cb_V2_2)[1];
		free_cb(ptr);
	}
	ptr = *(void **)((char *)state + 8);
	if (ptr != 0) {
		free_cb = (void (*)(void *))((uintptr_t *)g_sdlib_cb_V2_2)[1];
		free_cb(ptr);
	}
	free_cb = (void (*)(void *))((uintptr_t *)g_sdlib_cb_V2_2)[1];
	free_cb(state);
}

void *howlingDetectionInit(int fft_size, void *params, int sample_rate)
{
	void *(*malloc_cb)(unsigned int);
	unsigned char *state;
	int16_t nfreq;
	unsigned int nbytes;
	void *buf;

	malloc_cb = (void *(*)(unsigned int))((uintptr_t *)g_sdlib_cb_V2_2)[0];
	state = malloc_cb(0x84);
	if (state == 0)
		return 0;

	nfreq = (int16_t)(fft_size / 2 + 1);
	memset(state, 0, 0x84);
	*(int16_t *)(state + 0x0c) = nfreq;
	memcpy(state + 0x20, params, 0x1c);
	*(int32_t *)(state + 0x10) = sample_rate;
	if (sample_rate == 8000) {
		*(int16_t *)(state + 0x14) = 0;
		*(int16_t *)(state + 0x16) = 16;
		*(int16_t *)(state + 0x18) = 17;
		*(int16_t *)(state + 0x1a) = 64;
		*(int16_t *)(state + 0x1c) = 65;
		*(int16_t *)(state + 0x1e) = 128;
	} else if (sample_rate == 16000) {
		*(int16_t *)(state + 0x14) = 0;
		*(int16_t *)(state + 0x16) = 8;
		*(int16_t *)(state + 0x18) = 9;
		*(int16_t *)(state + 0x1a) = 32;
		*(int16_t *)(state + 0x1c) = 33;
		*(int16_t *)(state + 0x1e) = 128;
	}

	nfreq = *(int16_t *)(state + 0x0c);
	nbytes = (unsigned int)nfreq << 2;
	malloc_cb = (void *(*)(unsigned int))((uintptr_t *)g_sdlib_cb_V2_2)[0];
	buf = malloc_cb(nbytes);
	if (buf == 0) {
		*(void **)(state + 0x7c) = 0;
		goto fail;
	}
	memset(buf, 0, nbytes);
	*(void **)(state + 0x7c) = buf;
	/* stock zeros the same power buffer a second time */
	memset(buf, 0, (unsigned int)*(int16_t *)(state + 0x0c) << 2);

	nfreq = *(int16_t *)(state + 0x0c);
	nbytes = (unsigned int)nfreq << 1;
	malloc_cb = (void *(*)(unsigned int))((uintptr_t *)g_sdlib_cb_V2_2)[0];
	buf = malloc_cb(nbytes);
	if (buf == 0) {
		*(void **)(state + 0x40) = 0;
		goto fail;
	}
	memset(buf, 0, nbytes);
	*(void **)(state + 0x40) = buf;

	nfreq = *(int16_t *)(state + 0x0c);
	nbytes = (unsigned int)nfreq << 1;
	malloc_cb = (void *(*)(unsigned int))((uintptr_t *)g_sdlib_cb_V2_2)[0];
	buf = malloc_cb(nbytes);
	if (buf == 0) {
		*(void **)(state + 0x48) = 0;
		goto fail;
	}
	memset(buf, 0, nbytes);
	*(void **)(state + 0x48) = buf;

	nfreq = *(int16_t *)(state + 0x0c);
	nbytes = (unsigned int)nfreq << 1;
	malloc_cb = (void *(*)(unsigned int))((uintptr_t *)g_sdlib_cb_V2_2)[0];
	buf = malloc_cb(nbytes);
	if (buf == 0) {
		*(void **)(state + 0x50) = 0;
		goto fail;
	}
	memset(buf, 0, nbytes);
	*(void **)(state + 0x50) = buf;

	nfreq = *(int16_t *)(state + 0x0c);
	nbytes = (unsigned int)nfreq << 1;
	malloc_cb = (void *(*)(unsigned int))((uintptr_t *)g_sdlib_cb_V2_2)[0];
	buf = malloc_cb(nbytes);
	if (buf == 0) {
		*(void **)(state + 0x58) = 0;
		goto fail;
	}
	memset(buf, 0, nbytes);
	*(void **)(state + 0x58) = buf;

	nfreq = *(int16_t *)(state + 0x0c);
	nbytes = (unsigned int)nfreq << 1;
	malloc_cb = (void *(*)(unsigned int))((uintptr_t *)g_sdlib_cb_V2_2)[0];
	buf = malloc_cb(nbytes);
	if (buf == 0) {
		*(void **)(state + 0x60) = 0;
		goto fail;
	}
	memset(buf, 0, nbytes);
	*(void **)(state + 0x60) = buf;

	nfreq = *(int16_t *)(state + 0x0c);
	nbytes = (unsigned int)nfreq << 1;
	malloc_cb = (void *(*)(unsigned int))((uintptr_t *)g_sdlib_cb_V2_2)[0];
	buf = malloc_cb(nbytes);
	if (buf == 0) {
		*(void **)(state + 0x68) = 0;
		goto fail;
	}
	memset(buf, 0, nbytes);
	*(void **)(state + 0x68) = buf;

	nbytes = (unsigned int)*(uint16_t *)(state + 0x2e) *
		 (unsigned int)*(int16_t *)(state + 0x0c) * 2;
	malloc_cb = (void *(*)(unsigned int))((uintptr_t *)g_sdlib_cb_V2_2)[0];
	buf = malloc_cb(nbytes);
	if (buf == 0) {
		*(void **)(state + 0x6c) = 0;
		goto fail;
	}
	memset(buf, 0, nbytes);
	*(void **)(state + 0x6c) = buf;
	/* stock zeros the same history buffer a second time */
	memset(buf, 0, (unsigned int)*(uint16_t *)(state + 0x2e) *
	       (unsigned int)*(int16_t *)(state + 0x0c) * 2);

	buf = intersect_init(*(int16_t *)(state + 0x0c));
	*(void **)(state + 0x80) = buf;
	if (buf == 0)
		goto fail;
	buf = fftInit(fft_size);
	*(void **)state = buf;
	if (buf == 0)
		goto fail;

	nbytes = (unsigned int)nfreq << 2;
	malloc_cb = (void *(*)(unsigned int))((uintptr_t *)g_sdlib_cb_V2_2)[0];
	buf = malloc_cb(nbytes);
	if (buf == 0) {
		*(void **)(state + 4) = 0;
		goto fail;
	}
	memset(buf, 0, nbytes);
	*(void **)(state + 4) = buf;

	nbytes = (unsigned int)nfreq << 3;
	malloc_cb = (void *(*)(unsigned int))((uintptr_t *)g_sdlib_cb_V2_2)[0];
	buf = malloc_cb(nbytes);
	if (buf == 0) {
		*(void **)(state + 8) = 0;
		goto fail;
	}
	memset(buf, 0, nbytes);
	*(void **)(state + 8) = buf;
	return state;

fail:
	howlingDetectionDeInit(state);
	return 0;
}

static int32_t howling_qadd(int32_t a, int32_t b)
{
	int64_t sum = (int64_t)a + (int64_t)b;

	if (sum > 2147483647)
		return 2147483647;
	if (sum < -2147483647 - 1)
		return (int32_t)0x80000000;
	return (int32_t)sum;
}

static int32_t howling_smulwb(int32_t rn, int16_t rm)
{
	return (int32_t)(((int64_t)rn * (int64_t)rm) >> 16);
}

void howlingDetection(void *state, void *pcm, int len)
{
	void (*printf_cb)(const char *, ...);
	void *fft;
	int16_t fft_size;
	int16_t nfreq;
	uint16_t hist_frames;
	uint16_t persist_thr;
	int16_t *hist;
	int i;
	int bin;
	int16_t re;
	int16_t im;
	int32_t mag;
	int32_t logv;
	int64_t band0;
	int64_t band1;
	int64_t band2;
	int count;
	int mean;
	int32_t *means;
	short papr_n;
	short phpr_n;
	void *isect;
	short isect_n;
	short *isect_idx;
	short persist_n;
	short *persist_idx;
	short row;
	short sum;
	short frames;

	fft = *(void **)state;
	fft_size = *(int16_t *)((char *)fft + 2);
	if (fft_size != len) {
		if ((sdfilter_global_zone_mask & 1) == 0)
			return;
		printf_cb = (void (*)(const char *, ...))((uintptr_t *)g_sdlib_cb_V2_2)[2];
		printf_cb("the length(%d) of input data must equal 2*frameShift(%d)\n",
			  len, fft_size);
		return;
	}

	fftProcess(fft, pcm, *(void **)((char *)state + 4));

	hist_frames = *(uint16_t *)((char *)state + 0x2e);
	nfreq = *(int16_t *)((char *)state + 0x0c);
	hist = *(int16_t **)((char *)state + 0x6c);
	i = (int)hist_frames - 1;
	if (i > 0) {
		do {
			memcpy(hist + i * nfreq, hist + (i - 1) * nfreq,
			       (size_t)nfreq << 1);
			i--;
			nfreq = *(int16_t *)((char *)state + 0x0c);
		} while (i != 0);
	}
	memset(hist, 0, (size_t)(*(int16_t *)((char *)state + 0x0c)) << 1);

	nfreq = *(int16_t *)((char *)state + 0x0c);
	band0 = 0;
	band1 = 0;
	band2 = 0;
	if (nfreq > 0) {
		bin = 0;
		do {
			re = ((int16_t *)*(void **)((char *)state + 4))[bin * 2];
			im = ((int16_t *)*(void **)((char *)state + 4))[bin * 2 + 1];
			mag = howling_qadd((int32_t)re * (int32_t)re,
					   (int32_t)im * (int32_t)im);
			logv = ak_log10(mag);
			(*(int32_t **)((char *)state + 0x7c))[bin] = logv;
			if (bin < *(int16_t *)((char *)state + 0x14) ||
			    *(int16_t *)((char *)state + 0x16) < bin) {
				if (bin < *(int16_t *)((char *)state + 0x18) ||
				    *(int16_t *)((char *)state + 0x1a) < bin)
					band2 += mag;
				else
					band1 += mag;
			} else {
				band0 += mag;
			}
			bin++;
			nfreq = *(int16_t *)((char *)state + 0x0c);
		} while (bin < nfreq);
	}

	means = (int32_t *)((char *)state + 0x70);
	count = *(int16_t *)((char *)state + 0x16) -
		*(int16_t *)((char *)state + 0x14) + 1;
	mean = ak_log10((int)(band0 / count));
	means[0] = howling_qadd(howling_smulwb(means[0] << 1, 0x6ccd),
				howling_smulwb(mean << 1, 0x1333));

	count = *(int16_t *)((char *)state + 0x1a) -
		*(int16_t *)((char *)state + 0x18) + 1;
	mean = ak_log10((int)(band1 / count));
	means[1] = howling_qadd(howling_smulwb(means[1] << 1, 0x6ccd),
				howling_smulwb(mean << 1, 0x1333));

	count = *(int16_t *)((char *)state + 0x1e) -
		*(int16_t *)((char *)state + 0x1c) + 1;
	mean = ak_log10((int)(band2 / count));
	means[2] = howling_qadd(howling_smulwb(means[2] << 1, 0x6ccd),
				howling_smulwb(mean << 1, 0x1333));

	nfreq = *(int16_t *)((char *)state + 0x0c);
	papr_n = (short)papr(*(int **)((char *)state + 0x7c), nfreq,
			     (short *)((char *)state + 0x14), means,
			     *(int *)((char *)state + 0x20),
			     *(short **)((char *)state + 0x40));
	*(short *)((char *)state + 0x3c) = papr_n;
	phpr_n = (short)phpr(*(int **)((char *)state + 0x7c), nfreq,
			     *(int *)((char *)state + 0x28),
			     *(short **)((char *)state + 0x50));
	*(short *)((char *)state + 0x4c) = phpr_n;

	isect = *(void **)((char *)state + 0x80);
	intersect(isect, *(short **)((char *)state + 0x40), papr_n,
		  *(short **)((char *)state + 0x50), phpr_n);

	isect_n = *(short *)((char *)isect + 8);
	isect_idx = *(short **)((char *)isect + 4);
	hist = *(int16_t **)((char *)state + 0x6c);
	if (isect_n > 0) {
		for (i = 0; i < isect_n; i++)
			hist[isect_idx[i]] = 1;
		isect_n = *(short *)((char *)isect + 8);
	}

	nfreq = *(int16_t *)((char *)state + 0x0c);
	hist_frames = *(uint16_t *)((char *)state + 0x2e);
	persist_thr = *(uint16_t *)((char *)state + 0x2c);
	persist_idx = *(short **)((char *)state + 0x68);
	persist_n = 0;
	if (nfreq > 0) {
		bin = 0;
		do {
			sum = 0;
			if (hist_frames != 0) {
				row = 0;
				do {
					sum = (short)(sum +
						      (uint16_t)hist[row * nfreq + bin]);
					row = (short)(row + 1);
				} while (row < (short)hist_frames);
			}
			if ((int)persist_thr <= (int)sum) {
				persist_idx[persist_n] = (short)bin;
				persist_n = (short)(persist_n + 1);
			}
			bin++;
		} while (bin < nfreq);
		isect_n = *(short *)((char *)isect + 8);
		isect_idx = *(short **)((char *)isect + 4);
	}
	*(short *)((char *)state + 0x64) = persist_n;
	intersect(isect, isect_idx, isect_n, persist_idx, persist_n);

	*(short *)((char *)state + 0x5c) = (short)screening(
		*(int **)((char *)state + 0x7c),
		*(short **)((char *)state + 4),
		*(short **)((char *)state + 8),
		*(int16_t *)((char *)state + 0x0c),
		*(short **)((char *)*(void **)((char *)state + 0x80) + 4),
		*(short *)((char *)*(void **)((char *)state + 0x80) + 8),
		*(short **)((char *)state + 0x60));

	frames = *(int16_t *)((char *)state + 0x0c);
	memcpy(*(void **)((char *)state + 8),
	       (char *)*(void **)((char *)state + 8) + ((int)frames << 2),
	       (size_t)frames << 2);
	frames = *(int16_t *)((char *)state + 0x0c);
	memcpy((char *)*(void **)((char *)state + 8) + ((int)frames << 2),
	       *(void **)((char *)state + 4), (size_t)frames << 2);
}

void *howlingDetectionGetDecisionFeature(void *state)
{
    return (char *)state + 0x5c;
}

int howlingDetectionSetParams(void *state, void *params)
{
	void *(*malloc_cb)(unsigned int);
	void (*free_cb)(void *);
	uint16_t hist_frames;
	int16_t nfreq;
	unsigned int nbytes;
	void *hist;

	hist_frames = *(uint16_t *)((char *)params + 0xe);
	if (*(uint16_t *)((char *)state + 0x2e) != hist_frames) {
		hist = *(void **)((char *)state + 0x6c);
		if (hist != 0) {
			free_cb = (void (*)(void *))((uintptr_t *)g_sdlib_cb_V2_2)[1];
			free_cb(hist);
			*(void **)((char *)state + 0x6c) = 0;
			hist_frames = *(uint16_t *)((char *)params + 0xe);
		}
		nfreq = *(int16_t *)((char *)state + 0xc);
		nbytes = (unsigned int)hist_frames * (unsigned int)(nfreq << 1);
		malloc_cb = (void *(*)(unsigned int))((uintptr_t *)g_sdlib_cb_V2_2)[0];
		hist = malloc_cb(nbytes);
		if (hist == 0) {
			*(void **)((char *)state + 0x6c) = 0;
			return 0;
		}
		memset(hist, 0, nbytes);
		hist_frames = *(uint16_t *)((char *)params + 0xe);
		nfreq = *(int16_t *)((char *)state + 0xc);
		*(void **)((char *)state + 0x6c) = hist;
		/* stock zeros the same buffer a second time */
		memset(hist, 0, (unsigned int)hist_frames * (unsigned int)nfreq * 2);
	}
	memcpy((char *)state + 0x20, params, 0x1c);
	return 1;
}

void *howlingDetectionGetInputBuf(void *state, short *len)
{
	void *fft = *(void **)state;

	*len = *(short *)((char *)fft + 4);
	return *(void **)((char *)fft + 12);
}

void *howlingDetectionGetWinBuf(void *state, short *len)
{
	void *fft = *(void **)state;

	*len = *(short *)((char *)fft + 2);
	return *(void **)((char *)fft + 16);
}

void *howlingDetectionGetFreqDataBuf(void *state)
{
    return *(void **)((char *)state + 4);
}

void *howlingDetectionGetPowerBuf(void *state)
{
    return *(void **)((char *)state + 0x7c);
}

/* hidden in the stock object */
__asm__(".hidden papr");
__asm__(".hidden ptpr");
__asm__(".hidden pnpr");
__asm__(".hidden phpr");
__asm__(".hidden ipmp");
__asm__(".hidden imsd");
__asm__(".hidden unwrap");
__asm__(".hidden screening");
__asm__(".hidden howlingDetectionDeInit");
__asm__(".hidden howlingDetectionInit");
__asm__(".hidden howlingDetection");
__asm__(".hidden howlingDetectionGetDecisionFeature");
__asm__(".hidden howlingDetectionSetParams");
__asm__(".hidden howlingDetectionGetInputBuf");
__asm__(".hidden howlingDetectionGetWinBuf");
__asm__(".hidden howlingDetectionGetFreqDataBuf");
__asm__(".hidden howlingDetectionGetPowerBuf");
