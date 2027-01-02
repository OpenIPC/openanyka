// SPDX-License-Identifier: MIT AND BSD-3-Clause
/* libakaudiofilter/fftwrap.c: reconstructed from the machine code of Anyka's AK3918AV130
 * libakaudiofilter, which is published without its source.
 */
#include <stdint.h>
#include "kiss_fftr.h"
#include "arch.h"
#include <string.h>

/* SDK fftwrap.o: data, in the stock object's order */
union c_sd_spx_fftc_u { const void *w[4]; char bytes[16]; };
union c_sd_spx_fft_f1_u { const void *w[4]; char bytes[16]; };
union c_sd_spx_fft_u { const void *w[4]; char bytes[16]; };
/* Anyka kiss_config is 16 bytes: forward, backward, N, and a size*2 scratch buffer. */
struct kiss_config {
	kiss_fftr_cfg forward;
	kiss_fftr_cfg backward;
	int N;
	void *tmpbuf;
};

void spx_fft_destroy(void *table);
void spx_ifft(void *table, const kiss_fft_scalar *input, kiss_fft_scalar *output);
void spx_ifft_f1(void *table, const kiss_fft_cpx *input, kiss_fft_scalar *output);
void spx_ifftc(void *table, const kiss_fft_cpx *input, kiss_fft_cpx *output);
static int maximize_range(short *in, short *out, int len);
void spx_fftc(void *table, short *in, short *out);
void spx_fft_f1(void *table, short *in, short *out);
void spx_fft(void *table, short *in, short *out);
void *spx_fft_init(int size);

extern union c_sd_spx_fftc_u c_sd_spx_fftc;
extern union c_sd_spx_fft_f1_u c_sd_spx_fft_f1;
extern union c_sd_spx_fft_u c_sd_spx_fft;
extern uintptr_t **g_sdlib_cb_V2_2;
extern void kiss_fftci(kiss_fftr_cfg cfg, const kiss_fft_cpx *fin, kiss_fft_cpx *fout);
static int maximize_range(short *in, short *out, int len);
extern void kiss_fftc(kiss_fftr_cfg st, const kiss_fft_cpx *fin, kiss_fft_cpx *fout);

void spx_fft_destroy(void *table)
{
    /* Anyka kiss_config is 16 bytes: forward, backward, N, and a size*2 scratch buffer. */
    ((void (*)(void *))((uintptr_t *)g_sdlib_cb_V2_2)[1])(*(void **)((char *)table + 0xc));
    ((void (*)(void *))((uintptr_t *)g_sdlib_cb_V2_2)[1])(*(void **)table);
    ((void (*)(void *))((uintptr_t *)g_sdlib_cb_V2_2)[1])(*(void **)((char *)table + 4));
    ((void (*)(void *))((uintptr_t *)g_sdlib_cb_V2_2)[1])(table);
}

void spx_ifft(void *table, const kiss_fft_scalar *input, kiss_fft_scalar *output)
{
    kiss_fftri2(*(kiss_fftr_cfg *)((char *)table + 4), input, output);
}

void spx_ifft_f1(void *table, const kiss_fft_cpx *input, kiss_fft_scalar *output)
{
    kiss_fftri(*(kiss_fftr_cfg *)((char *)table + 4), input, output);
}

void spx_ifftc(void *table, const kiss_fft_cpx *input, kiss_fft_cpx *output)
{
    kiss_fftci(*(kiss_fftr_cfg *)((char *)table + 4), input, output);
}

/* Copyright (C) 2005-2006 Jean-Marc Valin
   File: fftwrap.c

   Wrapper for various FFTs

   Redistribution and use in source and binary forms, with or without
   modification, are permitted provided that the following conditions
   are met:

   - Redistributions of source code must retain the above copyright
   notice, this list of conditions and the following disclaimer.

   - Redistributions in binary form must reproduce the above copyright
   notice, this list of conditions and the following disclaimer in the
   documentation and/or other materials provided with the distribution.

   - Neither the name of the Xiph.org Foundation nor the names of its
   contributors may be used to endorse or promote products derived from
   this software without specific prior written permission.

   THIS SOFTWARE IS PROVIDED BY THE COPYRIGHT HOLDERS AND CONTRIBUTORS
   ``AS IS'' AND ANY EXPRESS OR IMPLIED WARRANTIES, INCLUDING, BUT NOT
   LIMITED TO, THE IMPLIED WARRANTIES OF MERCHANTABILITY AND FITNESS FOR
   A PARTICULAR PURPOSE ARE DISCLAIMED.  IN NO EVENT SHALL THE FOUNDATION OR
   CONTRIBUTORS BE LIABLE FOR ANY DIRECT, INDIRECT, INCIDENTAL, SPECIAL,
   EXEMPLARY, OR CONSEQUENTIAL DAMAGES (INCLUDING, BUT NOT LIMITED TO,
   PROCUREMENT OF SUBSTITUTE GOODS OR SERVICES; LOSS OF USE, DATA, OR
   PROFITS; OR BUSINESS INTERRUPTION) HOWEVER CAUSED AND ON ANY THEORY OF
   LIABILITY, WHETHER IN CONTRACT, STRICT LIABILITY, OR TORT (INCLUDING
   NEGLIGENCE OR OTHERWISE) ARISING IN ANY WAY OUT OF THE USE OF THIS
   SOFTWARE, EVEN IF ADVISED OF THE POSSIBILITY OF SUCH DAMAGE.

*/
/* bound is constprop to 32000 in maximize_range.constprop.0 */
static int maximize_range(short *in, short *out, int len)
{
	int i;
	short maxv;
	short minv;
	short peak;
	int shift;

	if (len == 0)
		return 0;

	maxv = 0;
	minv = 0;
	for (i = 0; i < len; i++) {
		short sample = in[i];

		if (sample > maxv)
			maxv = sample;
		else if (sample < minv)
			minv = sample;
	}
	peak = (short)-minv;
	if (maxv > peak)
		peak = maxv;
	shift = 0;
	if (peak != 0 && peak <= 16000) {
		do {
			peak = (short)(peak << 1);
			shift++;
		} while (peak <= 16000);
	}
	for (i = 0; i < len; i++)
		out[i] = (short)(in[i] << shift);
	return shift;
}

/* Anyka-only complex forward FFT. Input is scaled into tmpbuf and left
 * unchanged; N packed shorts of output are rescaled. Stock skips that
 * rescale when N == 0. */
void spx_fftc(void *table, short *in, short *out)
{
	struct kiss_config *t = table;
	int shift;
	short *p;
	short *end;

	shift = maximize_range(in, t->tmpbuf, t->N);
	kiss_fftc(t->forward, t->tmpbuf, (kiss_fft_cpx *)out);
	if (t->N == 0)
		return;
	p = out;
	end = out + t->N;
	do {
		*p = PSHR16(*p, shift);
		p++;
	} while (p != end);
}

/* Anyka-only complex-output forward FFT. Input is scaled into tmpbuf and left
 * unchanged; only the N/2+1 complex bins are rescaled. Stock skips that rescale
 * when N == -2, which also avoids a one-sample walk of a zero-length buffer. */
void spx_fft_f1(void *table, short *in, short *out)
{
	struct kiss_config *t = table;
	int shift;
	int n;
	short *p;
	short *end;

	shift = maximize_range(in, t->tmpbuf, t->N);
	kiss_fftr(t->forward, t->tmpbuf, (kiss_fft_cpx *)out);
	n = t->N;
	if (n == -2)
		return;
	p = out;
	end = out + n + 2;
	do {
		*p = PSHR16(*p, shift);
		p++;
	} while (p != end);
}

/* Anyka FIXED_POINT spx_fft: scale into tmpbuf, kiss_fftr2 from that buffer,
 * then PSHR16 the packed N-sample output. Input is left unscaled, unlike the
 * upstream in-place maximize_range/renorm_range pair. */
void spx_fft(void *table, short *in, short *out)
{
	struct kiss_config *t = table;
	int shift;
	int n;
	short *p;
	short *end;

	shift = maximize_range(in, t->tmpbuf, t->N);
	kiss_fftr2(t->forward, t->tmpbuf, out);
	n = t->N;
	if (n == 0)
		return;
	p = out;
	end = out + n;
	do {
		*p = PSHR16(*p, shift);
		p++;
	} while (p != end);
}

void *spx_fft_init(int size)
{
	struct kiss_config *table;
	void *(*Malloc)(uint32_t) = (void *(*)(uint32_t))((uintptr_t *)g_sdlib_cb_V2_2)[0];

	table = Malloc(16);
	memset(table, 0, 16);
	table->forward = kiss_fftr_alloc(size, 0, 0, 0);
	table->backward = kiss_fftr_alloc(size, 1, 0, 0);
	table->N = size;
	table->tmpbuf = Malloc((uint32_t)size << 1);
	memset(table->tmpbuf, 0, (size_t)size << 1);
	return table;
}

union c_sd_spx_fftc_u c_sd_spx_fftc = { { (const void *)spx_fft_init, (const void *)spx_fft_destroy, (const void *)spx_fftc, (const void *)spx_ifftc } };
union c_sd_spx_fft_f1_u c_sd_spx_fft_f1 = { { (const void *)spx_fft_init, (const void *)spx_fft_destroy, (const void *)spx_fft_f1, (const void *)spx_ifft_f1 } };
union c_sd_spx_fft_u c_sd_spx_fft = { { (const void *)spx_fft_init, (const void *)spx_fft_destroy, (const void *)spx_fft, (const void *)spx_ifft } };

/* hidden in the stock object */
__asm__(".hidden spx_fft_destroy");
__asm__(".hidden spx_ifft");
__asm__(".hidden spx_ifft_f1");
__asm__(".hidden spx_ifftc");
__asm__(".hidden spx_fftc");
__asm__(".hidden spx_fft_f1");
__asm__(".hidden spx_fft");
__asm__(".hidden spx_fft_init");
