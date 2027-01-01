// SPDX-License-Identifier: MIT AND BSD-3-Clause
/* libakaudiofilter/kiss_fftr.c: reconstructed from the machine code of Anyka's AK3918AV130
 * libakaudiofilter, which is published without its source.
 */

/* Follows SpeexDSP's kiss_fftr.c, whose notice is:
 */
/*
Copyright (c) 2003-2004, Mark Borgerding

All rights reserved.

Redistribution and use in source and binary forms, with or without modification, are permitted provided that the following conditions are met:

    * Redistributions of source code must retain the above copyright notice, this list of conditions and the following disclaimer.
    * Redistributions in binary form must reproduce the above copyright notice, this list of conditions and the following disclaimer in the documentation and/or other materials provided with the distribution.
    * Neither the author nor the names of any contributors may be used to endorse or promote products derived from this software without specific prior written permission.

THIS SOFTWARE IS PROVIDED BY THE COPYRIGHT HOLDERS AND CONTRIBUTORS "AS IS" AND ANY EXPRESS OR IMPLIED WARRANTIES, INCLUDING, BUT NOT LIMITED TO, THE IMPLIED WARRANTIES OF MERCHANTABILITY AND FITNESS FOR A PARTICULAR PURPOSE ARE DISCLAIMED. IN NO EVENT SHALL THE COPYRIGHT OWNER OR CONTRIBUTORS BE LIABLE FOR ANY DIRECT, INDIRECT, INCIDENTAL, SPECIAL, EXEMPLARY, OR CONSEQUENTIAL DAMAGES (INCLUDING, BUT NOT LIMITED TO, PROCUREMENT OF SUBSTITUTE GOODS OR SERVICES; LOSS OF USE, DATA, OR PROFITS; OR BUSINESS INTERRUPTION) HOWEVER CAUSED AND ON ANY THEORY OF LIABILITY, WHETHER IN CONTRACT, STRICT LIABILITY, OR TORT (INCLUDING NEGLIGENCE OR OTHERWISE) ARISING IN ANY WAY OUT OF THE USE OF THIS SOFTWARE, EVEN IF ADVISED OF THE POSSIBILITY OF SUCH DAMAGE.
*/
#include "kiss_fftr.h"
#include <stdint.h>
#include <string.h>
#include "_kiss_fft_guts.h"

struct kiss_fftr_state {
	kiss_fft_cfg substate;
	kiss_fft_cpx *tmpbuf;
	kiss_fft_cpx *super_twiddles;
};

static int32_t sdiv32(int32_t dividend, int32_t divisor);
static int16_t fftr_cos_pi_2(int16_t x);
static int16_t fftr_cos_norm(int32_t x);
kiss_fftr_cfg kiss_fftr_alloc(int nfft, int inverse_fft, void *mem, size_t *lenmem);
void kiss_fftr(kiss_fftr_cfg st, const kiss_fft_scalar *timedata, kiss_fft_cpx *freqdata);
void kiss_fftri(kiss_fftr_cfg st, const kiss_fft_cpx *freqdata, kiss_fft_scalar *timedata);
void kiss_fftr2(kiss_fftr_cfg st, const kiss_fft_scalar *timedata, kiss_fft_scalar *freqdata);
void kiss_fftri2(kiss_fftr_cfg st, const kiss_fft_scalar *freqdata, kiss_fft_scalar *timedata);
void kiss_fftci(kiss_fftr_cfg st, const kiss_fft_cpx *fin, kiss_fft_cpx *fout);
void kiss_fftc(kiss_fftr_cfg st, const kiss_fft_cpx *fin, kiss_fft_cpx *fout);

extern uintptr_t **g_sdlib_cb_V2_2;
extern uint32_t sdfilter_global_zone_mask;
extern uint32_t udiv_32by32_arm9e(uint32_t divisor, uint32_t dividend);
extern void kiss_fftci(kiss_fftr_cfg st, const kiss_fft_cpx *fin, kiss_fft_cpx *fout);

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

static int16_t fftr_cos_pi_2(int16_t x)
{
	int16_t x2;
	int32_t t;
	int16_t acc;

	x2 = (int16_t)(((int32_t)x * (int32_t)x + 16384) >> 15);
	t = ((int32_t)x2 * -626 + 16384) >> 15;
	t = (uint16_t)(t + 8277);
	t = ((int32_t)x2 * t + 16384) >> 15;
	t = (int16_t)(t - 7651);
	t = ((int32_t)x2 * t + 16384) >> 15;
	acc = (int16_t)((32767 - x2) + t);
	if (acc >= 32766)
		acc = 32766;
	return (int16_t)(acc + 1);
}

static int16_t fftr_cos_norm(int32_t x)
{
	x &= 0x0001ffff;
	if (x > 65536)
		x = 131072 - x;
	if (x & 0x00007fff) {
		if (x < 32768)
			return fftr_cos_pi_2((int16_t)x);
		return (int16_t)-fftr_cos_pi_2((int16_t)(65536 - x));
	}
	if (x & 0x0000ffff)
		return 0;
	if (x & 0x0001ffff)
		return -32767;
	return 32767;
}

kiss_fftr_cfg kiss_fftr_alloc(int nfft, int inverse_fft, void *mem, size_t *lenmem)
{
	struct kiss_fftr_state *st;
	size_t subsize;
	size_t memneeded;
	int i;
	int32_t phase;
	int32_t twiddle_phase;
	void (*printf_cb)(const char *, ...);
	void *(*malloc_cb)(uint32_t);

	st = 0;
	if (nfft & 1) {
		if ((sdfilter_global_zone_mask & 2) != 0) {
			printf_cb = (void (*)(const char *, ...))((uintptr_t *)g_sdlib_cb_V2_2)[2];
			printf_cb("## warning: %s\n",
				  "Real FFT optimization must be even.\n");
		}
		return 0;
	}
	nfft >>= 1;
	kiss_fft_alloc(nfft, inverse_fft, 0, &subsize);
	memneeded = subsize + 12 + ((size_t)nfft << 3);
	if (lenmem == 0) {
		malloc_cb = (void *(*)(uint32_t))((uintptr_t *)g_sdlib_cb_V2_2)[0];
		st = malloc_cb((uint32_t)memneeded);
		memset(st, 0, memneeded);
	} else {
		if (*lenmem >= memneeded)
			st = mem;
		*lenmem = memneeded;
	}
	if (st == 0)
		return 0;
	st->substate = (kiss_fft_cfg)(st + 1);
	st->tmpbuf = (kiss_fft_cpx *)((char *)st->substate + subsize);
	st->super_twiddles = st->tmpbuf + nfft;
	kiss_fft_alloc(nfft, inverse_fft, st->substate, &subsize);
	for (i = 0; i < nfft; i++) {
		phase = i + (nfft >> 1);
		if (!inverse_fft)
			phase = -phase;
		twiddle_phase = sdiv32((int32_t)((uint32_t)phase << 16), nfft);
		st->super_twiddles[i].r = fftr_cos_norm(twiddle_phase);
		st->super_twiddles[i].i = fftr_cos_norm(twiddle_phase - 32768);
	}
	return st;
}

void kiss_fftr(kiss_fftr_cfg st, const kiss_fft_scalar *timedata,
	       kiss_fft_cpx *freqdata)
{
	/* input buffer timedata is stored row-wise */
	int k, ncfft;
	kiss_fft_cpx fpnk, fpk, f1k, f2k, tw, tdc;
	struct kiss_fftr_state *st2 = (struct kiss_fftr_state *)st;

	/* stock omits the inverse-alloc check */

	ncfft = st2->substate->nfft;

	/*perform the parallel fft of two real signals packed in real,imag*/
	kiss_fft(st2->substate, (const kiss_fft_cpx *)timedata, st2->tmpbuf);
	/* The real part of the DC element of the frequency spectrum in st->tmpbuf
	 * contains the sum of the even-numbered elements of the input time sequence
	 * The imag part is the sum of the odd-numbered elements
	 *
	 * The sum of tdc.r and tdc.i is the sum of the input time sequence.
	 *      yielding DC of input time sequence
	 * The difference of tdc.r - tdc.i is the sum of the input (dot product) [1,-1,1,-1...
	 *      yielding Nyquist bin of input time sequence
	 */

	tdc.r = st2->tmpbuf[0].r;
	tdc.i = st2->tmpbuf[0].i;
	C_FIXDIV(tdc, 2);
	CHECK_OVERFLOW_OP(tdc.r, +, tdc.i);
	CHECK_OVERFLOW_OP(tdc.r, -, tdc.i);
	freqdata[0].r = tdc.r + tdc.i;
	freqdata[ncfft].r = tdc.r - tdc.i;
#ifdef USE_SIMD
	freqdata[ncfft].i = freqdata[0].i = _mm_set1_ps(0);
#else
	freqdata[ncfft].i = freqdata[0].i = 0;
#endif

	for (k = 1; k <= ncfft / 2; ++k) {
		fpk = st2->tmpbuf[k];
		fpnk.r = st2->tmpbuf[ncfft - k].r;
		fpnk.i = -st2->tmpbuf[ncfft - k].i;
		C_FIXDIV(fpk, 2);
		C_FIXDIV(fpnk, 2);

		C_ADD(f1k, fpk, fpnk);
		C_SUB(f2k, fpk, fpnk);
		C_MUL(tw, f2k, st2->super_twiddles[k]);

		freqdata[k].r = HALF_OF(f1k.r + tw.r);
		freqdata[k].i = HALF_OF(f1k.i + tw.i);
		freqdata[ncfft - k].r = HALF_OF(f1k.r - tw.r);
		freqdata[ncfft - k].i = HALF_OF(tw.i - f1k.i);
	}
}

void kiss_fftri(kiss_fftr_cfg st, const kiss_fft_cpx *freqdata,
		kiss_fft_scalar *timedata)
{
	int k, ncfft;
	struct kiss_fftr_state *st2 = (struct kiss_fftr_state *)st;

	ncfft = st2->substate->nfft;

	st2->tmpbuf[0].r = freqdata[0].r + freqdata[ncfft].r;
	st2->tmpbuf[0].i = freqdata[0].r - freqdata[ncfft].r;

	for (k = 1; k <= ncfft / 2; ++k) {
		kiss_fft_cpx fk, fnkc, fek, fok, tmp;

		fk = freqdata[k];
		fnkc.r = freqdata[ncfft - k].r;
		fnkc.i = -freqdata[ncfft - k].i;

		C_ADD(fek, fk, fnkc);
		C_SUB(tmp, fk, fnkc);
		C_MUL(fok, tmp, st2->super_twiddles[k]);
		C_ADD(st2->tmpbuf[k], fek, fok);
		C_SUB(st2->tmpbuf[ncfft - k], fek, fok);
		st2->tmpbuf[ncfft - k].i *= -1;
	}
	kiss_fft(st2->substate, st2->tmpbuf, (kiss_fft_cpx *)timedata);
}

void kiss_fftr2(kiss_fftr_cfg st, const kiss_fft_scalar *timedata,
		kiss_fft_scalar *freqdata)
{
	/* input buffer timedata is stored row-wise */
	int k, ncfft;
	kiss_fft_cpx f2k, tdc;
	spx_word32_t f1kr, f1ki, twr, twi;
	struct kiss_fftr_state *st2 = (struct kiss_fftr_state *)st;

	/* stock omits the inverse-alloc check */

	ncfft = st2->substate->nfft;

	/*perform the parallel fft of two real signals packed in real,imag*/
	kiss_fft(st2->substate, (const kiss_fft_cpx *)timedata, st2->tmpbuf);
	/* The real part of the DC element of the frequency spectrum in st->tmpbuf
	 * contains the sum of the even-numbered elements of the input time sequence
	 * The imag part is the sum of the odd-numbered elements
	 *
	 * The sum of tdc.r and tdc.i is the sum of the input time sequence.
	 *      yielding DC of input time sequence
	 * The difference of tdc.r - tdc.i is the sum of the input (dot product) [1,-1,1,-1...
	 *      yielding Nyquist bin of input time sequence
	 */

	tdc.r = st2->tmpbuf[0].r;
	tdc.i = st2->tmpbuf[0].i;
	C_FIXDIV(tdc, 2);
	CHECK_OVERFLOW_OP(tdc.r, +, tdc.i);
	CHECK_OVERFLOW_OP(tdc.r, -, tdc.i);
	freqdata[0] = tdc.r + tdc.i;
	freqdata[2 * ncfft - 1] = tdc.r - tdc.i;

	for (k = 1; k <= ncfft / 2; ++k) {
		f2k.r = SHR32(SUB32(EXTEND32(st2->tmpbuf[k].r),
				    EXTEND32(st2->tmpbuf[ncfft - k].r)), 1);
		f2k.i = PSHR32(ADD32(EXTEND32(st2->tmpbuf[k].i),
				     EXTEND32(st2->tmpbuf[ncfft - k].i)), 1);

		f1kr = SHL32(ADD32(EXTEND32(st2->tmpbuf[k].r),
				   EXTEND32(st2->tmpbuf[ncfft - k].r)), 13);
		f1ki = SHL32(SUB32(EXTEND32(st2->tmpbuf[k].i),
				   EXTEND32(st2->tmpbuf[ncfft - k].i)), 13);

		twr = SHR32(SUB32(MULT16_16(f2k.r, st2->super_twiddles[k].r),
				  MULT16_16(f2k.i, st2->super_twiddles[k].i)), 1);
		twi = SHR32(ADD32(MULT16_16(f2k.i, st2->super_twiddles[k].r),
				  MULT16_16(f2k.r, st2->super_twiddles[k].i)), 1);

#ifdef FIXED_POINT
		freqdata[2 * k - 1] = PSHR32(f1kr + twr, 15);
		freqdata[2 * k] = PSHR32(f1ki + twi, 15);
		freqdata[2 * (ncfft - k) - 1] = PSHR32(f1kr - twr, 15);
		freqdata[2 * (ncfft - k)] = PSHR32(twi - f1ki, 15);
#else
		freqdata[2 * k - 1] = .5f * (f1kr + twr);
		freqdata[2 * k] = .5f * (f1ki + twi);
		freqdata[2 * (ncfft - k) - 1] = .5f * (f1kr - twr);
		freqdata[2 * (ncfft - k)] = .5f * (twi - f1ki);
#endif
	}
}

void kiss_fftri2(kiss_fftr_cfg st, const kiss_fft_scalar *freqdata, kiss_fft_scalar *timedata)
{
	/* input buffer timedata is stored row-wise */
	int k, ncfft;
	struct kiss_fftr_state *st2 = (struct kiss_fftr_state *)st;

	/* stock omits the inverse-alloc check */

	ncfft = st2->substate->nfft;

	st2->tmpbuf[0].r = freqdata[0] + freqdata[2 * ncfft - 1];
	st2->tmpbuf[0].i = freqdata[0] - freqdata[2 * ncfft - 1];
	/*C_FIXDIV(st->tmpbuf[0],2);*/

	for (k = 1; k <= ncfft / 2; ++k) {
		kiss_fft_cpx fk, fnkc, fek, fok, tmp;

		fk.r = freqdata[2 * k - 1];
		fk.i = freqdata[2 * k];
		fnkc.r = freqdata[2 * (ncfft - k) - 1];
		fnkc.i = -freqdata[2 * (ncfft - k)];
		/*C_FIXDIV( fk , 2 );
		C_FIXDIV( fnkc , 2 );*/

		C_ADD(fek, fk, fnkc);
		C_SUB(tmp, fk, fnkc);
		C_MUL(fok, tmp, st2->super_twiddles[k]);
		C_ADD(st2->tmpbuf[k], fek, fok);
		C_SUB(st2->tmpbuf[ncfft - k], fek, fok);
#ifdef USE_SIMD
		st2->tmpbuf[ncfft - k].i *= _mm_set1_ps(-1.0);
#else
		st2->tmpbuf[ncfft - k].i *= -1;
#endif
	}
	kiss_fft(st2->substate, st2->tmpbuf, (kiss_fft_cpx *)timedata);
}

void kiss_fftci(kiss_fftr_cfg st, const kiss_fft_cpx *fin, kiss_fft_cpx *fout)
{
    kiss_fft(*(kiss_fft_cfg *)st, fin, fout);
}

void kiss_fftc(kiss_fftr_cfg st, const kiss_fft_cpx *fin, kiss_fft_cpx *fout)
{
	kiss_fftci(st, fin, fout);
}

/* hidden in the stock object */
__asm__(".hidden kiss_fftr_alloc");
__asm__(".hidden kiss_fftr");
__asm__(".hidden kiss_fftri");
__asm__(".hidden kiss_fftr2");
__asm__(".hidden kiss_fftri2");
__asm__(".hidden kiss_fftci");
__asm__(".hidden kiss_fftc");
