// SPDX-License-Identifier: MIT AND BSD-3-Clause
/* libakaudiofilter/filterbank.c: reconstructed from the machine code of Anyka's AK3918AV130
 * libakaudiofilter, which is published without its source.
 */

/* Follows SpeexDSP's filterbank.c, whose notice is:
 */
/* Copyright (C) 2006 Jean-Marc Valin */
/**
   @file filterbank.c
   @brief Converting between psd and filterbank
 */
/*
   Redistribution and use in source and binary forms, with or without
   modification, are permitted provided that the following conditions are
   met:

   1. Redistributions of source code must retain the above copyright notice,
   this list of conditions and the following disclaimer.

   2. Redistributions in binary form must reproduce the above copyright
   notice, this list of conditions and the following disclaimer in the
   documentation and/or other materials provided with the distribution.

   3. The name of the author may not be used to endorse or promote products
   derived from this software without specific prior written permission.

   THIS SOFTWARE IS PROVIDED BY THE AUTHOR ``AS IS'' AND ANY EXPRESS OR
   IMPLIED WARRANTIES, INCLUDING, BUT NOT LIMITED TO, THE IMPLIED WARRANTIES
   OF MERCHANTABILITY AND FITNESS FOR A PARTICULAR PURPOSE ARE
   DISCLAIMED. IN NO EVENT SHALL THE AUTHOR BE LIABLE FOR ANY DIRECT,
   INDIRECT, INCIDENTAL, SPECIAL, EXEMPLARY, OR CONSEQUENTIAL DAMAGES
   (INCLUDING, BUT NOT LIMITED TO, PROCUREMENT OF SUBSTITUTE GOODS OR
   SERVICES; LOSS OF USE, DATA, OR PROFITS; OR BUSINESS INTERRUPTION)
   HOWEVER CAUSED AND ON ANY THEORY OF LIABILITY, WHETHER IN CONTRACT,
   STRICT LIABILITY, OR TORT (INCLUDING NEGLIGENCE OR OTHERWISE) ARISING IN
   ANY WAY OUT OF THE USE OF THIS SOFTWARE, EVEN IF ADVISED OF THE
   POSSIBILITY OF SUCH DAMAGE.
*/
#include <stdint.h>
#include <string.h>

typedef struct {
	int *bank_left;
	int *bank_right;
	int16_t *filter_left;
	int16_t *filter_right;
	int nb_banks;
	int len;
	int arch;
} FilterBank;

static int32_t sdiv32(int32_t dividend, int32_t divisor);
static int32_t to_bark(int16_t n);
static void *sd_alloc(int size);
FilterBank *filterbank_new(int banks, int32_t sampling, int len);
void filterbank_destroy(void *bank);
void filterbank_compute_bank32(FilterBank *bank, int32_t *ps, int32_t *mel);
void filterbank_compute_psd16(FilterBank *bank, int16_t *mel, int16_t *ps);

extern uintptr_t **g_sdlib_cb_V2_2;
extern uint32_t udiv_32by32_arm9e(uint32_t divisor, uint32_t dividend);
extern int16_t spx_atan(int32_t x);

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

static int32_t to_bark(int16_t n)
{
	int16_t atan1;
	int16_t atan2;

	atan1 = spx_atan(((int32_t)n * 97) >> 2);
	atan2 = spx_atan((int32_t)(((int64_t)(((int32_t)n * (int32_t)n) << 1) * 20) >> 16));
	return (int32_t)atan1 * 26829 + (int32_t)atan2 * 4588 + (int32_t)n * 3355;
}

static void *sd_alloc(int size)
{
	void *(*malloc_cb)(uint32_t);
	void *ptr;

	malloc_cb = (void *(*)(uint32_t))((uintptr_t *)g_sdlib_cb_V2_2)[0];
	ptr = malloc_cb((uint32_t)size);
	memset(ptr, 0, (size_t)size);
	return ptr;
}

FilterBank *filterbank_new(int banks, int32_t sampling, int len)
{
	FilterBank *bank;
	int32_t df;
	int16_t nyquist;
	int32_t max_mel;
	int32_t mel_interval;
	int32_t half_interval;
	int i;
	int id1;
	int16_t curr_freq;
	int32_t mel;
	int16_t val;
	int32_t tmp;

	df = sdiv32(sampling << 15, ((int32_t)(int16_t)len) << 1);
	nyquist = (int16_t)(sampling / 2);
	max_mel = to_bark(nyquist);
	mel_interval = sdiv32(max_mel + ((banks - 1) >> 1), banks - 1);
	bank = sd_alloc(24);
	bank->nb_banks = banks;
	bank->len = len;
	bank->bank_left = sd_alloc(len << 2);
	bank->bank_right = sd_alloc(len << 2);
	bank->filter_left = sd_alloc(len << 1);
	bank->filter_right = sd_alloc(len << 1);
	half_interval = (int16_t)((mel_interval + 16384) >> 15);
	for (i = 0; i < len; i++) {
		tmp = ((int32_t)(int16_t)i * (int16_t)(df & 0x7fff) + 16384) >> 15;
		tmp += (int32_t)(int16_t)i * (df >> 15);
		curr_freq = (int16_t)tmp;
		mel = to_bark(curr_freq);
		if (mel > max_mel)
			break;
		id1 = sdiv32(mel, mel_interval);
		if (id1 > banks - 2) {
			id1 = banks - 2;
			val = 32767;
		} else {
			val = (int16_t)sdiv32(mel - id1 * mel_interval, half_interval);
			if (val < -32767)
				val = -32767;
			if (val > 32767)
				val = 32767;
		}
		bank->bank_left[i] = id1;
		bank->filter_left[i] = (int16_t)(32767 - val);
		bank->bank_right[i] = id1 + 1;
		bank->filter_right[i] = val;
	}
	return bank;
}

void filterbank_destroy(void *bank)
{
	void (*free_cb)(void *);

	free_cb = (void (*)(void *))((uintptr_t *)g_sdlib_cb_V2_2)[1];
	free_cb(*(void **)bank);
	free_cb = (void (*)(void *))((uintptr_t *)g_sdlib_cb_V2_2)[1];
	free_cb(*(void **)((char *)bank + 4));
	free_cb = (void (*)(void *))((uintptr_t *)g_sdlib_cb_V2_2)[1];
	free_cb(*(void **)((char *)bank + 8));
	free_cb = (void (*)(void *))((uintptr_t *)g_sdlib_cb_V2_2)[1];
	free_cb(*(void **)((char *)bank + 12));
	free_cb = (void (*)(void *))((uintptr_t *)g_sdlib_cb_V2_2)[1];
	free_cb(bank);
}

void filterbank_compute_bank32(FilterBank *bank, int32_t *ps, int32_t *mel)
{
	int i;
	int32_t x;
	int16_t f;
	int32_t tmp;

	memset(mel, 0, bank->nb_banks << 2);
	for (i = 0; i < bank->len; i++) {
		x = ps[i];
		f = bank->filter_left[i];
		tmp = ((int32_t)f * (int16_t)(x & 0x7fff) + 0x4000) >> 15;
		tmp += (int32_t)f * (int16_t)(x >> 15);
		mel[bank->bank_left[i]] += tmp;
		f = bank->filter_right[i];
		tmp = ((int32_t)f * (int16_t)(x & 0x7fff) + 0x4000) >> 15;
		tmp += (int32_t)f * (int16_t)(x >> 15);
		mel[bank->bank_right[i]] += tmp;
	}
}

void filterbank_compute_psd16(FilterBank *bank, int16_t *mel, int16_t *ps)
{
	int i;
	int32_t tmp;

	for (i = 0; i < bank->len; i++) {
		tmp = (int32_t)mel[bank->bank_left[i]] * bank->filter_left[i];
		tmp += (int32_t)mel[bank->bank_right[i]] * bank->filter_right[i];
		ps[i] = (int16_t)((tmp + 0x4000) >> 15);
	}
}

/* hidden in the stock object */
__asm__(".hidden filterbank_new");
__asm__(".hidden filterbank_destroy");
__asm__(".hidden filterbank_compute_bank32");
__asm__(".hidden filterbank_compute_psd16");
