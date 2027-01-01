// SPDX-License-Identifier: MIT AND BSD-3-Clause
/* libakaudiofilter/kiss_fft.c: reconstructed from the machine code of Anyka's AK3918AV130
 * libakaudiofilter, which is published without its source.
 */

/* Follows SpeexDSP's kiss_fft.c, whose notice is:
 */
/*
Copyright (c) 2003-2004, Mark Borgerding
Copyright (c) 2005-2007, Jean-Marc Valin

All rights reserved.

Redistribution and use in source and binary forms, with or without modification, are permitted provided that the following conditions are met:

    * Redistributions of source code must retain the above copyright notice, this list of conditions and the following disclaimer.
    * Redistributions in binary form must reproduce the above copyright notice, this list of conditions and the following disclaimer in the documentation and/or other materials provided with the distribution.
    * Neither the author nor the names of any contributors may be used to endorse or promote products derived from this software without specific prior written permission.

THIS SOFTWARE IS PROVIDED BY THE COPYRIGHT HOLDERS AND CONTRIBUTORS "AS IS" AND ANY EXPRESS OR IMPLIED WARRANTIES, INCLUDING, BUT NOT LIMITED TO, THE IMPLIED WARRANTIES OF MERCHANTABILITY AND FITNESS FOR A PARTICULAR PURPOSE ARE DISCLAIMED. IN NO EVENT SHALL THE COPYRIGHT OWNER OR CONTRIBUTORS BE LIABLE FOR ANY DIRECT, INDIRECT, INCIDENTAL, SPECIAL, EXEMPLARY, OR CONSEQUENTIAL DAMAGES (INCLUDING, BUT NOT LIMITED TO, PROCUREMENT OF SUBSTITUTE GOODS OR SERVICES; LOSS OF USE, DATA, OR PROFITS; OR BUSINESS INTERRUPTION) HOWEVER CAUSED AND ON ANY THEORY OF LIABILITY, WHETHER IN CONTRACT, STRICT LIABILITY, OR TORT (INCLUDING NEGLIGENCE OR OTHERWISE) ARISING IN ANY WAY OUT OF THE USE OF THIS SOFTWARE, EVEN IF ADVISED OF THE POSSIBILITY OF SUCH DAMAGE.
*/
#include "kiss_fft.h"
#include <string.h>
#include "arch.h"
#include <stdint.h>

/* Anyka layout drops the upstream arch field: factors start at +8, twiddles at +0x108. */
#define MAXFACTORS 32
#define FRACBITS 15
#define SAMPPROD spx_int32_t
#define smul(a, b) ((SAMPPROD)(a) * (b))
#define sround(x) (kiss_fft_scalar)(((x) + (1 << (FRACBITS - 1))) >> FRACBITS)
#define C_MUL(m, a, b) \
	do { \
		(m).r = sround(smul((a).r, (b).r) - smul((a).i, (b).i)); \
		(m).i = sround(smul((a).r, (b).i) + smul((a).i, (b).r)); \
	} while (0)
#define C_MUL4(m, a, b) \
	do { \
		(m).r = PSHR32(smul((a).r, (b).r) - smul((a).i, (b).i), 17); \
		(m).i = PSHR32(smul((a).r, (b).i) + smul((a).i, (b).r), 17); \
	} while (0)
#define C_ADD(res, a, b) \
	do { \
		(res).r = (a).r + (b).r; \
		(res).i = (a).i + (b).i; \
	} while (0)
#define C_SUB(res, a, b) \
	do { \
		(res).r = (a).r - (b).r; \
		(res).i = (a).i - (b).i; \
	} while (0)
#define C_ADDTO(res, a) \
	do { \
		(res).r += (a).r; \
		(res).i += (a).i; \
	} while (0)

struct kiss_fft_state {
	int nfft;
	int inverse;
	int factors[2 * MAXFACTORS];
	kiss_fft_cpx twiddles[1];
};

static void kf_shuffle(kiss_fft_cpx *Fout, const kiss_fft_cpx *f, const size_t fstride, int in_stride, int *factors, const kiss_fft_cfg st);
static void kf_bfly2(kiss_fft_cpx *Fout, const size_t fstride, const kiss_fft_cfg st, int m, int N, int mm);
static void kf_bfly4(kiss_fft_cpx *Fout, const size_t fstride, const kiss_fft_cfg st, int m, int N, int mm);
static void kf_work(kiss_fft_cpx *Fout, const kiss_fft_cpx *f, const size_t fstride, int in_stride, int *factors, const kiss_fft_cfg st, int N, int s2, int m2);
static int32_t sdiv32(int32_t dividend, int32_t divisor);
static int16_t fft_cos_pi_2(int16_t x);
static int16_t fft_cos_norm(int32_t x);
static void kf_factor(int n, int *facbuf);
kiss_fft_cfg kiss_fft_alloc(int nfft, int inverse_fft, void *mem, size_t *lenmem);
void kiss_fft_stride(kiss_fft_cfg st, const kiss_fft_cpx *fin, kiss_fft_cpx *fout, int in_stride);
void kiss_fft(kiss_fft_cfg cfg, const kiss_fft_cpx *fin, kiss_fft_cpx *fout);

extern uintptr_t **g_sdlib_cb_V2_2;
extern uint32_t udiv_32by32_arm9e(uint32_t divisor, uint32_t dividend);
static void kf_shuffle(kiss_fft_cpx *Fout, const kiss_fft_cpx *f,
		       const size_t fstride, int in_stride, int *factors,
		       const kiss_fft_cfg st);
static void kf_work(kiss_fft_cpx *Fout, const kiss_fft_cpx *f,
		    const size_t fstride, int in_stride, int *factors,
		    const kiss_fft_cfg st, int N, int s2, int m2);
extern uint32_t sdfilter_global_zone_mask;

static void kf_shuffle(kiss_fft_cpx *Fout, const kiss_fft_cpx *f, const size_t fstride,
		int in_stride, int *factors, const kiss_fft_cfg st)
{
	const int p = *factors++;
	const int m = *factors++;
	int j;

	(void)st;
	if (m == 1) {
		for (j = 0; j < p; j++) {
			memcpy(Fout + j, f, sizeof(kiss_fft_cpx));
			f += fstride * in_stride;
		}
	} else {
		for (j = 0; j < p; j++) {
			kf_shuffle(Fout, f, fstride * p, in_stride, factors, st);
			f += fstride * in_stride;
			Fout += m;
		}
	}
}

static void kf_bfly2(kiss_fft_cpx *Fout, const size_t fstride,
		     const kiss_fft_cfg st, int m, int N, int mm)
{
	kiss_fft_cpx *Fout2;
	kiss_fft_cpx *tw1;
	kiss_fft_cpx t;

	if (!st->inverse) {
		int i, j;
		kiss_fft_cpx *Fout_beg = Fout;

		for (i = 0; i < N; i++) {
			Fout = Fout_beg + i * mm;
			Fout2 = Fout + m;
			tw1 = st->twiddles;
			for (j = 0; j < m; j++) {
				/* Almost the same as the inverse path, except that we divide the
				   input by two (while keeping the best accuracy possible) */
				spx_word32_t tr, ti;

				tr = SHR32(SUB32(MULT16_16(Fout2->r, tw1->r),
						 MULT16_16(Fout2->i, tw1->i)), 1);
				ti = SHR32(ADD32(MULT16_16(Fout2->i, tw1->r),
						 MULT16_16(Fout2->r, tw1->i)), 1);
				tw1 += fstride;
				Fout2->r = PSHR32(SUB32(SHL32(EXTEND32(Fout->r), 14), tr), 15);
				Fout2->i = PSHR32(SUB32(SHL32(EXTEND32(Fout->i), 14), ti), 15);
				Fout->r = PSHR32(ADD32(SHL32(EXTEND32(Fout->r), 14), tr), 15);
				Fout->i = PSHR32(ADD32(SHL32(EXTEND32(Fout->i), 14), ti), 15);
				++Fout2;
				++Fout;
			}
		}
	} else {
		int i, j;
		kiss_fft_cpx *Fout_beg = Fout;

		for (i = 0; i < N; i++) {
			Fout = Fout_beg + i * mm;
			Fout2 = Fout + m;
			tw1 = st->twiddles;
			for (j = 0; j < m; j++) {
				C_MUL(t, *Fout2, *tw1);
				tw1 += fstride;
				C_SUB(*Fout2, *Fout, t);
				C_ADDTO(*Fout, t);
				++Fout2;
				++Fout;
			}
		}
	}
}

static void kf_bfly4(kiss_fft_cpx *Fout, const size_t fstride,
		     const kiss_fft_cfg st, int m, int N, int mm)
{
	kiss_fft_cpx *tw1, *tw2, *tw3;
	kiss_fft_cpx scratch[6];
	const size_t m2 = 2 * m;
	const size_t m3 = 3 * m;
	int i, j;

	if (st->inverse) {
		kiss_fft_cpx *Fout_beg = Fout;

		for (i = 0; i < N; i++) {
			Fout = Fout_beg + i * mm;
			tw3 = tw2 = tw1 = st->twiddles;
			for (j = 0; j < m; j++) {
				C_MUL(scratch[0], Fout[m], *tw1);
				C_MUL(scratch[1], Fout[m2], *tw2);
				C_MUL(scratch[2], Fout[m3], *tw3);

				C_SUB(scratch[5], *Fout, scratch[1]);
				C_ADDTO(*Fout, scratch[1]);
				C_ADD(scratch[3], scratch[0], scratch[2]);
				C_SUB(scratch[4], scratch[0], scratch[2]);
				C_SUB(Fout[m2], *Fout, scratch[3]);
				tw1 += fstride;
				tw2 += fstride * 2;
				tw3 += fstride * 3;
				C_ADDTO(*Fout, scratch[3]);

				Fout[m].r = scratch[5].r - scratch[4].i;
				Fout[m].i = scratch[5].i + scratch[4].r;
				Fout[m3].r = scratch[5].r + scratch[4].i;
				Fout[m3].i = scratch[5].i - scratch[4].r;
				++Fout;
			}
		}
	} else {
		kiss_fft_cpx *Fout_beg = Fout;

		for (i = 0; i < N; i++) {
			Fout = Fout_beg + i * mm;
			tw3 = tw2 = tw1 = st->twiddles;
			for (j = 0; j < m; j++) {
				C_MUL4(scratch[0], Fout[m], *tw1);
				C_MUL4(scratch[1], Fout[m2], *tw2);
				C_MUL4(scratch[2], Fout[m3], *tw3);

				Fout->r = PSHR16(Fout->r, 2);
				Fout->i = PSHR16(Fout->i, 2);
				C_SUB(scratch[5], *Fout, scratch[1]);
				C_ADDTO(*Fout, scratch[1]);
				C_ADD(scratch[3], scratch[0], scratch[2]);
				C_SUB(scratch[4], scratch[0], scratch[2]);
				Fout[m2].r = PSHR16(Fout[m2].r, 2);
				Fout[m2].i = PSHR16(Fout[m2].i, 2);
				C_SUB(Fout[m2], *Fout, scratch[3]);
				tw1 += fstride;
				tw2 += fstride * 2;
				tw3 += fstride * 3;
				C_ADDTO(*Fout, scratch[3]);

				Fout[m].r = scratch[5].r + scratch[4].i;
				Fout[m].i = scratch[5].i - scratch[4].r;
				Fout[m3].r = scratch[5].r - scratch[4].i;
				Fout[m3].i = scratch[5].i + scratch[4].r;
				++Fout;
			}
		}
	}
}

/* Stock inlines the butterflies into kf_work and only implements radix 2 and 4.
   Other radices recurse, then return without a combine stage. */
static void kf_work(kiss_fft_cpx *Fout, const kiss_fft_cpx *f, const size_t fstride,
	     int in_stride, int *factors, const kiss_fft_cfg st, int N, int s2,
	     int m2)
{
	const int p = *factors++;	/* the radix  */
	const int m = *factors++;	/* stage's fft length/p */

	(void)f;
	(void)in_stride;
	(void)s2;

	if (m != 1)
		kf_work(Fout, f, fstride * p, in_stride, factors, st, N * p,
			fstride * in_stride, m);

	switch (p) {
	case 2:
		kf_bfly2(Fout, fstride, st, m, N, m2);
		break;
	case 4:
		kf_bfly4(Fout, fstride, st, m, N, m2);
		break;
	default:
		break;
	}
}

static int32_t sdiv32(int32_t dividend, int32_t divisor)
{
	uint32_t sign;
	uint32_t udiv;
	uint32_t unum;
	uint32_t quot;

	sign = (uint32_t)divisor ^ (uint32_t)dividend;
	udiv = divisor < 0 ? (uint32_t)(-divisor) : (uint32_t)divisor;
	unum = dividend < 0 ? (uint32_t)(-dividend) : (uint32_t)dividend;
	quot = udiv_32by32_arm9e(udiv, unum);
	if (sign & 0x80000000)
		return -(int32_t)quot;
	return (int32_t)quot;
}

static int16_t fft_cos_pi_2(int16_t x)
{
	int32_t x2;
	int16_t x2s;
	int32_t t;
	int16_t acc;

	/* stock keeps x2 in 32 bits; only the polynomial multiplies use int16 */
	x2 = ((int32_t)x * (int32_t)x + 16384) >> 15;
	x2s = (int16_t)x2;
	t = ((int32_t)x2s * -626 + 16384) >> 15;
	t = (uint16_t)(t + 8277);
	t = ((int32_t)x2s * t + 16384) >> 15;
	t = (int16_t)(t - 7651);
	acc = (int16_t)((32767 - x2) + (((int32_t)x2s * t + 16384) >> 15));
	if (acc >= 32766)
		acc = 32766;
	return (int16_t)(acc + 1);
}

static int16_t fft_cos_norm(int32_t x)
{
	x &= 0x0001ffff;
	if (x > 65536)
		x = 131072 - x;
	if (x & 0x00007fff) {
		if (x < 32768)
			return fft_cos_pi_2((int16_t)x);
		return (int16_t)-fft_cos_pi_2((int16_t)(65536 - x));
	}
	if (x & 0x0000ffff)
		return 0;
	if (x & 0x0001ffff)
		return -32767;
	return 32767;
}

/*  facbuf is populated by p1,m1,p2,m2, ...
    where
    p[i] * m[i] = m[i-1]
    m0 = n                  */
static void kf_factor(int n, int *facbuf)
{
	int p = 4;

	/* factor out powers of 4, powers of 2, then any remaining primes */
	do {
		while (n % p) {
			switch (p) {
			case 4:
				p = 2;
				break;
			case 2:
				p = 3;
				break;
			default:
				p += 2;
				break;
			}
			if (p > 32000 || (int32_t)p * (int32_t)p > n)
				p = n;	/* no more factors, skip to end */
		}
		n /= p;
		*facbuf++ = p;
		*facbuf++ = n;
	} while (n > 1);
}

/*
 *
 * User-callable function to allocate all necessary storage space for the fft.
 *
 * The return value is a contiguous block of memory.  As such,
 * It can be freed with free(), rather than a kiss_fft-specific function.
 *
 * Stock uses g_sdlib_cb_V2_2[0] and memset rather than speex_alloc, omits
 * the post-malloc NULL check, and does not call spx_select_arch().
 * */
kiss_fft_cfg kiss_fft_alloc(int nfft, int inverse_fft, void *mem, size_t *lenmem)
{
	kiss_fft_cfg st = 0;
	size_t memneeded = sizeof(struct kiss_fft_state)
	    + sizeof(kiss_fft_cpx) * (nfft - 1);	/* twiddle factors */
	void *(*malloc_cb)(uint32_t);

	if (lenmem == 0) {
		malloc_cb = (void *(*)(uint32_t))((uintptr_t *)g_sdlib_cb_V2_2)[0];
		st = (kiss_fft_cfg)malloc_cb((uint32_t)memneeded);
		memset(st, 0, memneeded);
	} else {
		if (mem == 0 || *lenmem < memneeded) {
			*lenmem = memneeded;
			return 0;
		}
		st = (kiss_fft_cfg)mem;
		*lenmem = memneeded;
	}
	{
		int i;

		st->nfft = nfft;
		st->inverse = inverse_fft;
		for (i = 0; i < nfft; ++i) {
			int32_t phase = i;
			int32_t twiddle_phase;

			if (!st->inverse)
				phase = -phase;
			twiddle_phase = sdiv32(phase << 17, nfft);
			st->twiddles[i].r = fft_cos_norm(twiddle_phase);
			st->twiddles[i].i = fft_cos_norm(twiddle_phase - 32768);
		}
		kf_factor(nfft, st->factors);
	}
	return st;
}

/*
 * Stock replaces speex_fatal() with a zone-mask gated print through
 * g_sdlib_cb_V2_2[2]. The in-place path still returns without running the FFT.
 * kf_work is the reconstructed 9-argument form; the stock clone dropped unused
 * parameters.
 */
void kiss_fft_stride(kiss_fft_cfg st, const kiss_fft_cpx *fin, kiss_fft_cpx *fout,
		     int in_stride)
{
	void (*printf_cb)(const char *, ...);

	if (fin == fout) {
		if ((sdfilter_global_zone_mask & 1) != 0) {
			printf_cb = (void (*)(const char *, ...))((uintptr_t *)g_sdlib_cb_V2_2)[2];
			printf_cb("## Fatal (internal) error in %s, line %d: %s\n",
				  "ModulesOPT/FFT/Fixed_C/spx_fft/kiss_fft.c", 537,
				  "In-place FFT not supported");
		}
	} else {
		kf_shuffle(fout, fin, 1, in_stride, st->factors, st);
		kf_work(fout, fin, 1, in_stride, st->factors, st, 1, in_stride, 1);
	}
}

void kiss_fft(kiss_fft_cfg cfg, const kiss_fft_cpx *fin, kiss_fft_cpx *fout)
{
	kiss_fft_stride(cfg, fin, fout, 1);
}

/* hidden in the stock object */
__asm__(".hidden kiss_fft_alloc");
__asm__(".hidden kiss_fft_stride");
__asm__(".hidden kiss_fft");
