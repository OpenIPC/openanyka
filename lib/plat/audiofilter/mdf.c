// SPDX-License-Identifier: MIT AND BSD-3-Clause
/* libakaudiofilter/mdf.c: reconstructed from the machine code of Anyka's AK3918AV130
 * libakaudiofilter, which is published without its source.
 */

/* Follows SpeexDSP's mdf.c, whose notice is:
 */
/* Copyright (C) 2003-2008 Jean-Marc Valin

   File: mdf.c
   Echo canceller based on the MDF algorithm (see below)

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

/*
   The echo canceller is based on the MDF algorithm described in:

   J. S. Soo, K. K. Pang Multidelay block frequency adaptive filter,
   IEEE Trans. Acoust. Speech Signal Process., Vol. ASSP-38, No. 2,
   February 1990.

   We use the Alternatively Updated MDF (AUMDF) variant. Robustness to
   double-talk is achieved using a variable learning rate as described in:

   Valin, J.-M., On Adjusting the Learning Rate in Frequency Domain Echo
   Cancellation With Double-Talk. IEEE Transactions on Audio,
   Speech and Language Processing, Vol. 15, No. 3, pp. 1030-1034, 2007.
   http://people.xiph.org/~jm/papers/valin_taslp2006.pdf

   There is no explicit double-talk detection, but a continuous variation
   in the learning rate based on residual echo, double-talk and background
   noise.

   About the fixed-point version:
   All the signals are represented with 16-bit words. The filter weights
   are represented with 32-bit words, but only the top 16 bits are used
   in most cases. The lower 16 bits are completely unreliable (due to the
   fact that the update is done only on the top bits), but help in the
   adaptation -- probably by removing a "threshold effect" due to
   quantization (rounding going to zero) when the gradient is small.

   Another kludge that seems to work good: when performing the weight
   update, we only move half the way toward the "goal" this seems to
   reduce the effect of quantization noise in the update phase. This
   can be seen as applying a gradient descent on a "soft constraint"
   instead of having a hard constraint.

*/
#include <stdint.h>
#include <string.h>
#include "arch.h"

union AK_AEC_logInfo_u { const void *w[17]; char bytes[68]; };
struct sd_entry_fft {
	void *(*init)(int32_t size);
	void (*destroy)(void *handle);
	void (*fft)(void *handle, int16_t *in, int16_t *out);
	void (*ifft)(void *handle, int16_t *in, int16_t *out);
};
typedef struct {
	spx_int16_t m;
	spx_int16_t e;
} spx_float_t;

void speex_echo_state_destroy(void *st);
int speex_echo_get_frame_info(void *state);
int speex_echo_shrink_filter(void *st, int filter_length);
static int ilog2_clz(spx_uint32_t x);
static spx_float_t FLOAT_DIV32(spx_word32_t a, spx_word32_t b);
void speex_echo_state_reset(void *st);
static int16_t aec_div32_rate(int32_t num, int32_t den);
int speex_echo_ctl(void *st, int request, void *ptr);
void speex_echo_get_residual(void *st, int32_t *residual_echo);
static void *aec_alloc(int size);
static spx_word16_t aec_div32_16(spx_word32_t num, spx_word32_t den);
void *speex_echo_state_init(int frame_size, int filter_length);
static int aec_ilog2(uint32_t x);
static int16_t aec_sat16(int32_t x);
static int32_t aec_mult16_32_q15(int16_t a, int32_t b);
static spx_float_t aec_load_float(spx_word32_t w);
static spx_word32_t aec_store_float(spx_float_t r);
static spx_float_t aec_float_one(void);
static spx_float_t aec_pseudofloat(int32_t x);
static spx_float_t aec_float_add(spx_float_t a, spx_float_t b);
static spx_float_t aec_float_sub(spx_float_t a, spx_float_t b);
static int aec_float_lt(spx_float_t a, spx_float_t b);
static spx_float_t aec_float_mult(spx_float_t a, spx_float_t b);
static spx_float_t aec_float_amult(spx_float_t a, spx_float_t b);
static spx_float_t aec_float_mul32u(int32_t a, int32_t b);
static spx_float_t aec_float_shl(spx_float_t a, int b);
static int16_t aec_float_extract16(spx_float_t a);
static int32_t aec_float_extract32(spx_float_t a);
static int32_t aec_float_mul32(spx_float_t a, int32_t b);
static void aec_warn(const char *fmt, const char *msg, int value, int with_int);
static spx_float_t aec_float_divu(spx_float_t a, spx_float_t b);
static spx_float_t aec_float_div32(int32_t a, int32_t b);
static spx_float_t aec_float_div32_float(int32_t a, spx_float_t b);
static spx_float_t aec_float_sqrt(spx_float_t a);
static void aec_power_spectrum(const int16_t *X, int32_t *ps, int N);
static void aec_spectral_mul_accum16(int16_t *const *X, const int16_t *Y, int16_t *acc, int N, int M);
static void aec_spectral_mul_accum(int16_t *const *X, const int32_t *W, int16_t *acc, int N, int M);
static void aec_weighted_spectral_mul_conj(const spx_float_t *w, spx_float_t p, const int16_t *X, const int16_t *Y, int32_t *prod, int N);
static void aec_adjust_prop(void *st, int N, int M);
static void aec_constrain_filter(void *st, int N, int M, int frame_size);
void speex_echo_cancellation(void *st, const int16_t *in, const int16_t *far_end, int16_t *out);
void speex_echo_cancel(void *st, const int16_t *in, const int16_t *far_end, int16_t *out, int32_t *Yout);
const void *_SD_AEC_login(void *plogInput);

extern struct sd_entry_fft c_sd_ak_fft_asm;
extern uintptr_t **g_sdlib_cb_V2_2;
extern struct sd_entry_fft *g_sd_aec_fft;
extern uint32_t sdfilter_global_zone_mask;
extern spx_uint32_t udiv_32by32_arm9e(spx_uint32_t divisor, spx_uint32_t dividend);
static const spx_word32_t FLOAT_ONE;
extern spx_word32_t spx_exp(spx_word16_t x);
extern uint32_t udiv_32by32_arm9e(uint32_t divisor, uint32_t dividend);
extern int speex_echo_shrink_filter(void *st, int filter_length);
static const spx_word16_t smooth_window256[];
extern spx_word16_t spx_cos(spx_word16_t x);
extern void speex_echo_state_reset(void *st);
static spx_float_t FLOAT_DIV32(spx_word32_t a, spx_word32_t b);
extern void filter_dc_notch16(const int16_t *in, int16_t radius, int16_t *out,
			      int len, int32_t *mem);
extern int32_t mdf_inner_prod(const int16_t *x, const int16_t *y, int len);
extern int16_t spx_sqrt(int32_t x);
extern void speex_echo_cancellation(void *st, const int16_t *in,
				    const int16_t *far_end, int16_t *out);
extern int _ff9ca706c7(int filter_type, void *log_info);

/* SDK mdf.o: data, in the stock object's order */
static const spx_word16_t smooth_window256[129] = {
	0, 5, 20, 44, 79, 123, 177, 241,
	315, 398, 491, 593, 705, 827, 958, 1098,
	1247, 1406, 1573, 1749, 1935, 2128, 2331, 2542,
	2761, 2989, 3224, 3468, 3719, 3978, 4244, 4518,
	4799, 5087, 5381, 5682, 5990, 6304, 6624, 6950,
	7282, 7619, 7961, 8308, 8661, 9018, 9379, 9745,
	10114, 10487, 10864, 11245, 11628, 12014, 12403, 12794,
	13188, 13583, 13980, 14378, 14778, 15179, 15580, 15982,
	16384, 16786, 17188, 17589, 17990, 18390, 18788, 19185,
	19580, 19974, 20365, 20754, 21140, 21523, 21904, 22281,
	22654, 23023, 23389, 23750, 24107, 24460, 24807, 25149,
	25486, 25818, 26144, 26464, 26778, 27086, 27387, 27681,
	27969, 28250, 28524, 28790, 29049, 29300, 29544, 29779,
	30007, 30226, 30437, 30640, 30833, 31019, 31195, 31362,
	31521, 31670, 31810, 31941, 32063, 32175, 32277, 32370,
	32453, 32527, 32591, 32645, 32689, 32724, 32748, 32763,
	32767
};
static union AK_AEC_logInfo_u AK_AEC_logInfo;
static const spx_word32_t FLOAT_ONE = -901120;
struct sd_entry_fft *g_sd_aec_fft = &c_sd_ak_fft_asm;

void speex_echo_state_destroy(void *st)
{
	void (*free_cb)(void *);
	int M;
	int i;
	void **X;

	g_sd_aec_fft->destroy(*(void **)((char *)st + 0xb4));

	free_cb = (void (*)(void *))((uintptr_t *)g_sdlib_cb_V2_2)[1];
	free_cb(*(void **)((char *)st + 0x44));
	free_cb = (void (*)(void *))((uintptr_t *)g_sdlib_cb_V2_2)[1];
	free_cb(*(void **)((char *)st + 0x54));
	free_cb = (void (*)(void *))((uintptr_t *)g_sdlib_cb_V2_2)[1];
	free_cb(*(void **)((char *)st + 0xa0));
	free_cb = (void (*)(void *))((uintptr_t *)g_sdlib_cb_V2_2)[1];
	free_cb(*(void **)((char *)st + 0x9c));

	M = *(int *)((char *)st + 8);
	if (M >= 0) {
		i = 0;
		do {
			X = *(void ***)((char *)st + 0x48);
			free_cb = (void (*)(void *))((uintptr_t *)g_sdlib_cb_V2_2)[1];
			free_cb(X[i]);
			M = *(int *)((char *)st + 8);
			i = i + 1;
		} while (i <= M);
	}

	free_cb = (void (*)(void *))((uintptr_t *)g_sdlib_cb_V2_2)[1];
	free_cb(*(void **)((char *)st + 0x48));
	free_cb = (void (*)(void *))((uintptr_t *)g_sdlib_cb_V2_2)[1];
	free_cb(*(void **)((char *)st + 0x5c));
	free_cb = (void (*)(void *))((uintptr_t *)g_sdlib_cb_V2_2)[1];
	free_cb(*(void **)((char *)st + 0x64));
	free_cb = (void (*)(void *))((uintptr_t *)g_sdlib_cb_V2_2)[1];
	free_cb(*(void **)((char *)st + 0x6c));
	free_cb = (void (*)(void *))((uintptr_t *)g_sdlib_cb_V2_2)[1];
	free_cb(*(void **)((char *)st + 0x80));
	free_cb = (void (*)(void *))((uintptr_t *)g_sdlib_cb_V2_2)[1];
	free_cb(*(void **)((char *)st + 0x84));
	free_cb = (void (*)(void *))((uintptr_t *)g_sdlib_cb_V2_2)[1];
	free_cb(*(void **)((char *)st + 0xb0));
	if (*(int *)((char *)st + 4) != 0x100) {
		free_cb = (void (*)(void *))((uintptr_t *)g_sdlib_cb_V2_2)[1];
		free_cb(*(void **)((char *)st + 0xac));
	}
	free_cb = (void (*)(void *))((uintptr_t *)g_sdlib_cb_V2_2)[1];
	free_cb(*(void **)((char *)st + 0x3c));
	free_cb = (void (*)(void *))((uintptr_t *)g_sdlib_cb_V2_2)[1];
	free_cb(st);
}

int speex_echo_get_frame_info(void *state)
{
    return (int)((char *)state + 0xd8);
}

int speex_echo_shrink_filter(void *st, int filter_length)
{
	void (*printf_cb)(const char *, ...);
	int frame_size;
	int window_size;
	int M;
	int max_M;
	int new_M;
	int i;
	int remain;
	void **X;

	frame_size = *(int *)st;
	new_M = (frame_size + filter_length - 1) / frame_size;
	max_M = *(int *)((char *)st + 0xc);
	if (new_M > max_M) {
		if ((sdfilter_global_zone_mask & 2) != 0) {
			printf_cb = (void (*)(const char *, ...))((uintptr_t *)g_sdlib_cb_V2_2)[2];
			printf_cb("## warning: %s %d\n", "M no bigger than ",
				  max_M);
		}
		return -1;
	}
	M = *(int *)((char *)st + 8);
	if (new_M == M)
		return 0;
	if (new_M < M) {
		window_size = *(int *)((char *)st + 4);
		i = new_M + 1;
		if (i <= M) {
			do {
				X = *(void ***)((char *)st + 0x48);
				memset(X[i], 0, window_size << 1);
				M = *(int *)((char *)st + 8);
				i = i + 1;
			} while (i <= M);
		}
		remain = M - new_M;
		memset((char *)*(void **)((char *)st + 0x64) +
			       window_size * new_M * 4,
		       0, window_size * remain * 4);
		M = *(int *)((char *)st + 8);
		memset((char *)*(void **)((char *)st + 0x6c) +
			       window_size * new_M * 2,
		       0, window_size * (M - new_M) * 2);
		M = *(int *)((char *)st + 8);
		memset((char *)*(void **)((char *)st + 0xb0) + new_M * 2, 0,
		       (M - new_M) * 2);
	}
	*(int *)((char *)st + 8) = new_M;
	return 0;
}

/* stock: clz ilog2; clz(0) is 32 so ilog2(0) is -1 */
static int ilog2_clz(spx_uint32_t x)
{
	if (x == 0)
		return -1;
	return 31 - __builtin_clz(x);
}

/* stock: FLOAT_DIV32.part.2; callers inline the a==0 fast path */
static spx_float_t FLOAT_DIV32(spx_word32_t a, spx_word32_t b)
{
	int e0 = 0, e = 0;
	spx_float_t r;
	spx_word32_t abs_a;
	spx_word32_t abs_b;
	int sign;
	spx_uint32_t q;

	if (b > 32767) {
		e0 = ilog2_clz((spx_uint32_t)b) - 14;
		b = VSHR32(b, e0);
		e0 = -e0;
	}
	e = ilog2_clz((spx_uint32_t)ABS32(a)) - ilog2_clz((spx_uint32_t)(b - 1)) - 15;
	a = VSHR32(a, e);
	if (ABS32(a) >= SHL32(EXTEND32(b - 1), 15)) {
		a >>= 1;
		e++;
	}
	e += e0;
	sign = (a < 0) ^ (b < 0);
	abs_a = a;
	abs_b = b;
	if (abs_b < 0)
		abs_b = -abs_b;
	if (abs_a < 0)
		abs_a = -abs_a;
	q = udiv_32by32_arm9e((spx_uint32_t)(spx_word16_t)abs_b,
			      (spx_uint32_t)abs_a);
	if (sign)
		q = (spx_uint32_t)(-(spx_int32_t)q);
	r.m = (spx_int16_t)q;
	r.e = (spx_int16_t)e;
	return r;
}

void speex_echo_state_reset(void *st)
{
	int N;
	int M;
	int frame_size;
	int i;
	int nm;
	spx_word16_t *prop;
	spx_word16_t decay;
	spx_word32_t sum;
	spx_word16_t abs_m;
	spx_uint32_t q;
	int sign;
	spx_word32_t prod;
	spx_word32_t abs_sum;
	spx_word32_t abs_prod;

	N = *(int *)((char *)st + 4);
	*(int *)((char *)st + 0x10) = 0;
	*(int *)((char *)st + 0x24) = 0;
	*(spx_word16_t *)((char *)st + 0x38) = 0;
	memset(*(void **)((char *)st + 0x44), 0, N * 2);
	memset(*(void **)((char *)st + 0x54), 0, N * 2);
	frame_size = *(int *)st;
	memset(*(void **)((char *)st + 0xa0), 0, (frame_size + 1) * 4);
	memset(*(void **)((char *)st + 0x9c), 0, (frame_size + 1) * 4);

	M = *(int *)((char *)st + 8);
	if (M >= 0) {
		i = 0;
		do {
			memset((*(void ***)((char *)st + 0x48))[i], 0, N * 2 + 2);
			i++;
		} while (i <= M);
	}

	nm = M * N;
	memset(*(void **)((char *)st + 0x5c), 0, N * 2);
	memset(*(void **)((char *)st + 0x64), 0, nm * 4);
	memset(*(void **)((char *)st + 0x6c), 0, nm * 2);
	memset(*(void **)((char *)st + 0x80), 0, (frame_size + 1) * 4);

	if (frame_size >= 0) {
		for (i = 0; i <= frame_size; i++)
			memcpy((char *)*(void **)((char *)st + 0x84) + i * 4,
			       &FLOAT_ONE, 4);
	}

	sign = M < 0;
	abs_m = (spx_word16_t)(sign ? -M : M);
	q = udiv_32by32_arm9e((spx_uint32_t)abs_m, 0x1333);
	if (sign)
		q = (spx_uint32_t)(-(spx_int32_t)q);
	/* halve the 32-bit result before narrowing it */
	decay = (spx_word16_t)(spx_exp((spx_word16_t)(-(spx_int16_t)q)) >> 1);

	prop = *(spx_word16_t **)((char *)st + 0xb0);
	sum = 0x599a;
	prop[0] = 0x599a;
	if (M > 1) {
		for (i = 1; i < M; i++) {
			prop[i] = (spx_word16_t)(((spx_word32_t)decay * prop[i - 1] << 1) >> 16);
			sum += prop[i];
		}
	}

	if (M - 1 >= 0) {
		for (i = M - 1; i >= 0; i--) {
			prod = (spx_word32_t)prop[i] * 0x6666;
			sign = (sum < 0) ^ (prod < 0);
			abs_sum = sum < 0 ? -sum : sum;
			abs_prod = prod < 0 ? -prod : prod;
			q = udiv_32by32_arm9e((spx_uint32_t)abs_sum,
					      (spx_uint32_t)abs_prod);
			if (sign)
				q = (spx_uint32_t)(-(spx_int32_t)q);
			prop[i] = (spx_word16_t)q;
			prop = *(spx_word16_t **)((char *)st + 0xb0);
		}
	}

	*(spx_word16_t *)((char *)st + 0x7c) = 0;
	*(spx_word16_t *)((char *)st + 0x7e) = 0;
	*(int *)((char *)st + 0xc4) = 0;
	*(int *)((char *)st + 0xc8) = 0;
	*(spx_word16_t *)((char *)st + 0xba) = 0;
	*(spx_word16_t *)((char *)st + 0xbc) = 0;
	*(spx_word16_t *)((char *)st + 0xb8) = 0;
	*(int *)((char *)st + 0xcc) = 0;
	*(int *)((char *)st + 0x68) = 0;
	*(int *)((char *)st + 0x1c) = 0;
	*(int *)((char *)st + 0x20) = 0;
	*(int *)((char *)st + 0x18) = 0;
	*(int *)((char *)st + 0xd8) = 0;
	*(int *)((char *)st + 0xdc) = 0;
	*(int *)((char *)st + 0x14) = 0;
	*(int *)((char *)st + 0x34) = 0;
	*(int *)((char *)st + 0x74) = 0;
	*(int *)((char *)st + 0x70) = 0;
	*(int *)((char *)st + 0x78) = *(int *)((char *)st + 0x7c);
	*(spx_word32_t *)((char *)st + 0xa8) = FLOAT_ONE;
	*(spx_word32_t *)((char *)st + 0xa4) = FLOAT_ONE;
	*((unsigned char *)st + 0xe0) &= (unsigned char)~1;
}

/*
 * Anyka adds ctl requests 30, 31 and 32: shrink the filter, raise +0x20 to
 * at least 1, and raise +0x1c to at least M+1. SET_SAMPLING_RATE divides
 * with the full 32-bit rate; it does not truncate the divisor to 16 bits.
 * GET_IMPULSE_RESPONSE uses g_sd_aec_fft->ifft rather than spx_ifft.
 */
static int16_t aec_div32_rate(int32_t num, int32_t den)
{
	int sign;
	uint32_t abs_num;
	uint32_t abs_den;
	uint32_t quot;

	sign = (den < 0) ^ (num < 0);
	abs_num = num < 0 ? -(uint32_t)num : (uint32_t)num;
	abs_den = den < 0 ? -(uint32_t)den : (uint32_t)den;
	quot = udiv_32by32_arm9e(abs_den, abs_num);
	if (sign)
		quot = (uint32_t)(-(int32_t)quot);
	return (int16_t)quot;
}

int speex_echo_ctl(void *st, int request, void *ptr)
{
	int32_t sampling_rate;
	int32_t *filt;
	int16_t *wtmp;
	int16_t *wtmp2;
	int32_t *W;
	int M;
	int N;
	int frame_size;
	int i;
	int j;
	int idx;
	uintptr_t *cb;
	void (*printf_cb)(const char *, ...);

	switch (request) {
	case 3:
		*(int *)ptr = *(int *)st;
		return 0;
	case 24:
		sampling_rate = *(int32_t *)ptr;
		*(int32_t *)((char *)st + 0x28) = sampling_rate;
		*(int16_t *)((char *)st + 0x2c) =
			aec_div32_rate(*(int *)st << 15, sampling_rate);
		sampling_rate = *(int32_t *)((char *)st + 0x28);
		*(int16_t *)((char *)st + 0x2e) =
			aec_div32_rate(*(int *)st << 16, sampling_rate);
		sampling_rate = *(int32_t *)((char *)st + 0x28);
		*(int16_t *)((char *)st + 0x30) =
			aec_div32_rate(*(int *)st << 14, sampling_rate);
		sampling_rate = *(int32_t *)((char *)st + 0x28);
		if (sampling_rate <= 0x2edf)
			*(int16_t *)((char *)st + 0xc0) = 0x7333;
		else if (sampling_rate <= 0x5dbf)
			*(int16_t *)((char *)st + 0xc0) = 0x7db2;
		else
			*(int16_t *)((char *)st + 0xc0) = 0x7efa;
		return 0;
	case 25:
		*(int32_t *)ptr = *(int32_t *)((char *)st + 0x28);
		return 0;
	case 27:
		*(int32_t *)ptr = *(int *)((char *)st + 8) * *(int *)st;
		return 0;
	case 29:
		M = *(int *)((char *)st + 8);
		N = *(int *)((char *)st + 4);
		frame_size = *(int *)st;
		if (M <= 0)
			return 0;
		filt = ptr;
		j = 0;
		idx = 0;
		do {
			wtmp2 = *(int16_t **)((char *)st + 0x8c);
			if (N > 0) {
				W = *(int32_t **)((char *)st + 0x64);
				for (i = 0; i < N; i++)
					wtmp2[i] = (int16_t)((W[idx + i] + 0x100000) >> 21);
			}
			wtmp = *(int16_t **)((char *)st + 0x88);
			g_sd_aec_fft->ifft(*(void **)((char *)st + 0xb4), wtmp2, wtmp);
			if (frame_size > 0) {
				wtmp = *(int16_t **)((char *)st + 0x88);
				for (i = 0; i < frame_size; i++)
					filt[j * frame_size + i] =
						(wtmp[i] * 32767 + 32) >> 6;
			}
			j++;
			idx += N;
		} while (j != M);
		return 0;
	case 30:
		return speex_echo_shrink_filter(st, *(int *)ptr);
	case 31:
		if (*(int *)ptr == 0)
			return 0;
		if (*(int *)((char *)st + 0x20) < 1)
			*(int *)((char *)st + 0x20) = 1;
		return 0;
	case 32:
		if (*(int *)ptr != 0) {
			M = *(int *)((char *)st + 8) + 1;
			if (*(int *)((char *)st + 0x1c) < M)
				*(int *)((char *)st + 0x1c) = M;
		}
		return 0;
	default:
		if ((sdfilter_global_zone_mask & 2) != 0) {
			cb = (uintptr_t *)g_sdlib_cb_V2_2;
			printf_cb = (void (*)(const char *, ...))cb[2];
			printf_cb("## warning: %s %d\n",
				  "Unknown speex_echo_ctl request: ", request);
		}
		return -1;
	}
}

void speex_echo_get_residual(void *st, int32_t *residual_echo)
{
	int16_t *y;
	int16_t *last_y;
	int16_t *window;
	int16_t *Y;
	int N;
	int N2;
	int i;
	int j;
	int frame_size;
	int16_t leak2;
	int16_t leak;

	N = *(int *)((char *)st + 4);
	y = *(int16_t **)((char *)st + 0x50);
	N2 = N >> 1;
	if (N2 >= 0) {
		last_y = *(int16_t **)((char *)st + 0x54);
		window = *(int16_t **)((char *)st + 0xac);
		for (i = 0; i <= N2; i++)
			y[i] = (int16_t)((window[i] * last_y[i]) >> 15);
		for (i = N2 + 1; i < N; i++)
			y[i] = (int16_t)((window[N - i] * last_y[i]) >> 15);
	}

	Y = *(int16_t **)((char *)st + 0x58);
	g_sd_aec_fft->fft(*(void **)((char *)st + 0xb4), y, Y);

	residual_echo[0] = Y[0] * Y[0];
	if (N < 3) {
		residual_echo[1] = Y[2] * Y[2];
	} else {
		j = 1;
		for (i = 1; i < N - 1; i += 2, j++)
			residual_echo[j] = Y[i] * Y[i] + Y[i + 1] * Y[i + 1];
		residual_echo[j] = Y[i] * Y[i];
	}

	leak = *(int16_t *)((char *)st + 0x38);
	if (leak > 16383)
		leak2 = 32767;
	else
		leak2 = (int16_t)(leak << 1);

	frame_size = *(int *)st;
	if (frame_size < 0)
		return;
	for (i = 0; i <= frame_size; i++) {
		int32_t scaled = residual_echo[i] << 1;

		residual_echo[i] = (int32_t)(((int64_t)scaled * leak2) >> 16);
	}
}

/*
 * Anyka SpeexEchoState is 0xe4 bytes and mono-only. Scratch Y/E/wtmp/y/wtmp2
 * overlay the (N+2)*sizeof(spx_word32_t) block at +0x3c. The Hann window is
 * stored only for i = 0 .. N/2; N == 256 uses the static smooth_window256
 * table. Extra fields at +0xd0/+0xd2/+0xd4 hold 11469/M, 32767-that, and
 * (N*10000)>>6. Allocator failures are not checked, matching stock.
 */
static void *aec_alloc(int size)
{
	uintptr_t *cb;
	void *(*alloc_cb)(int);

	/* stock loads the table pointer from g_sdlib_cb_V2_2, then slot 0 */
	cb = (uintptr_t *)g_sdlib_cb_V2_2;
	alloc_cb = (void *(*)(int))cb[0];
	return alloc_cb(size);
}

static spx_word16_t aec_div32_16(spx_word32_t num, spx_word32_t den)
{
	int sign;
	spx_word32_t abs_num;
	spx_word16_t abs_den;
	spx_uint32_t quot;

	sign = (den < 0) ^ (num < 0);
	abs_num = num < 0 ? -num : num;
	abs_den = (spx_word16_t)(den < 0 ? -den : den);
	quot = udiv_32by32_arm9e((spx_uint32_t)abs_den, (spx_uint32_t)abs_num);
	if (sign)
		quot = (spx_uint32_t)(-(spx_int32_t)quot);
	return (spx_word16_t)quot;
}

void *speex_echo_state_init(int frame_size, int filter_length)
{
	void *st;
	int N;
	int M;
	int i;
	int half;
	int nbytes;
	int n16;
	void **X;
	spx_word16_t *e;
	spx_word16_t *window;
	spx_word32_t sampling_rate;
	spx_word16_t ss;

	st = aec_alloc(0xe4);
	memset(st, 0, 0xe4);

	N = frame_size << 1;
	*(int *)st = frame_size;
	*(int *)((char *)st + 4) = N;
	M = (frame_size + filter_length - 1) / frame_size;
	*(int *)((char *)st + 0x28) = 8000;
	*(int *)((char *)st + 8) = M;
	*(int *)((char *)st + 0xc) = M;

	*(spx_word16_t *)((char *)st + 0x2c) =
		aec_div32_16(frame_size << 15, 8000);
	sampling_rate = *(int *)((char *)st + 0x28);
	*(spx_word16_t *)((char *)st + 0x2e) =
		aec_div32_16(*(int *)st << 16, sampling_rate);
	sampling_rate = *(int *)((char *)st + 0x28);
	*(spx_word16_t *)((char *)st + 0x30) =
		aec_div32_16(*(int *)st << 14, sampling_rate);

	*(void **)((char *)st + 0xb4) = g_sd_aec_fft->init(N);

	e = aec_alloc((N + 2) * 4);
	memset(e, 0, (N + 2) * 4);
	*(spx_word16_t **)((char *)st + 0x3c) = e;

	nbytes = frame_size << 2;
	*(void **)((char *)st + 0x44) = aec_alloc(nbytes);
	memset(*(void **)((char *)st + 0x44), 0, nbytes);
	*(int *)((char *)st + 0x4c) = 0;

	*(void **)((char *)st + 0x54) = aec_alloc(nbytes);
	memset(*(void **)((char *)st + 0x54), 0, nbytes);

	nbytes = (*(int *)st + 1) * 4;
	*(void **)((char *)st + 0xa0) = aec_alloc(nbytes);
	memset(*(void **)((char *)st + 0xa0), 0, nbytes);

	nbytes = (*(int *)st + 1) * 4;
	*(void **)((char *)st + 0x9c) = aec_alloc(nbytes);
	memset(*(void **)((char *)st + 0x9c), 0, nbytes);

	nbytes = (M + 1) * 4;
	X = aec_alloc(nbytes);
	memset(X, 0, nbytes);
	*(void ***)((char *)st + 0x48) = X;

	nbytes = (frame_size << 2) + 4;
	if (M >= 0) {
		i = 0;
		do {
			X = *(void ***)((char *)st + 0x48);
			X[i] = aec_alloc(nbytes);
			memset(X[i], 0, nbytes);
			i++;
		} while (i <= M);
	}

	nbytes = frame_size << 2;
	*(void **)((char *)st + 0x5c) = aec_alloc(nbytes);
	memset(*(void **)((char *)st + 0x5c), 0, nbytes);

	nbytes = M * N;
	*(void **)((char *)st + 0x64) = aec_alloc(nbytes * 4);
	memset(*(void **)((char *)st + 0x64), 0, nbytes * 4);
	*(void **)((char *)st + 0x6c) = aec_alloc(nbytes * 2);
	memset(*(void **)((char *)st + 0x6c), 0, nbytes * 2);

	nbytes = (frame_size << 2) + 4;
	*(void **)((char *)st + 0x80) = aec_alloc(nbytes);
	memset(*(void **)((char *)st + 0x80), 0, nbytes);
	*(void **)((char *)st + 0x84) = aec_alloc(nbytes);
	memset(*(void **)((char *)st + 0x84), 0, nbytes);

	*(void **)((char *)st + 0xb0) = aec_alloc(M << 1);
	memset(*(void **)((char *)st + 0xb0), 0, M << 1);

	e = *(spx_word16_t **)((char *)st + 0x3c);
	*(spx_word16_t **)((char *)st + 0x94) =
		(spx_word16_t *)((char *)e + (*(int *)st + 1) * 4);
	*(spx_word16_t **)((char *)st + 0x50) =
		(spx_word16_t *)((char *)e + (frame_size << 2));
	*(spx_word16_t **)((char *)st + 0x8c) =
		(spx_word16_t *)((char *)e + (frame_size << 2));
	*(spx_word16_t **)((char *)st + 0x58) = e;
	*(spx_word16_t **)((char *)st + 0x98) = e;
	*(spx_word16_t **)((char *)st + 0x60) = e;
	*(spx_word16_t **)((char *)st + 0x88) = e;
	*(int *)((char *)st + 0x40) = 0;
	*(int *)((char *)st + 0x90) = 0;

	if (N == 256) {
		*(spx_word16_t **)((char *)st + 0xac) = smooth_window256;
		n16 = N;
	} else {
		window = aec_alloc(N + 2);
		memset(window, 0, N + 2);
		*(spx_word16_t **)((char *)st + 0xac) = window;
		half = N >> 1;
		n16 = (spx_word16_t)N;
		if (half >= 0) {
			for (i = 0; i <= half; i++) {
				window = *(spx_word16_t **)((char *)st + 0xac);
				window[i] = (spx_word16_t)(16383 -
					(spx_cos(aec_div32_16(
						25736 * (spx_word16_t)(i << 1),
						n16)) << 1));
			}
		}
	}

	*(spx_word16_t *)((char *)st + 0xbe) = 0x7333;
	sampling_rate = *(int *)((char *)st + 0x28);
	if (sampling_rate <= 0x2edf)
		*(spx_word16_t *)((char *)st + 0xc0) = 0x7333;
	else if (sampling_rate <= 0x5dbf)
		*(spx_word16_t *)((char *)st + 0xc0) = 0x7db2;
	else
		*(spx_word16_t *)((char *)st + 0xc0) = 0x7efa;

	ss = aec_div32_16(0x2ccd, M);
	*(spx_word16_t *)((char *)st + 0xd0) = ss;
	*(spx_word16_t *)((char *)st + 0xd2) = (spx_word16_t)(0x7fff - ss);
	*(int *)((char *)st + 0xd4) = (n16 * 10000) >> 6;

	speex_echo_state_reset(st);
	return st;
}

/*
 * Anyka differences from upstream speex_echo_cancellation:
 * - far-end and near-end are copied without preemphasis
 * - FFT/IFFT go through g_sd_aec_fft
 * - notch output is stored in the caller out buffer at +0x4c
 * - output is near minus the two-path error, saturated, with no deemphasis
 * - AUMDF constrains block j when j is the strongest block or
 *   cancel_count % M == j
 * - adapted is set from sum_adapt > 0x30000; leak hangover uses 0x40a/0xccc
 * - last_y uses the notch buffer, not the original microphone pointer
 * - warnings go through g_sdlib_cb_V2_2 when zone mask bit 1 is set
 * Remaining: two-path FLOAT compares follow the inlined ARM sequences.
 */
static int aec_ilog2(uint32_t x)
{
	if (x == 0)
		return -1;
	return 31 - __builtin_clz(x);
}

static int16_t aec_sat16(int32_t x)
{
	if (x > 32767)
		return 32767;
	if (x < -32768)
		return -32768;
	return (int16_t)x;
}

static int32_t aec_mult16_32_q15(int16_t a, int32_t b)
{
	int32_t shifted = (int32_t)((uint32_t)b << 1);

	return (int32_t)(((int64_t)shifted * (int32_t)a) >> 16);
}

static spx_float_t aec_load_float(spx_word32_t w)
{
	spx_float_t r;

	r.m = (spx_int16_t)(w & 0xffff);
	r.e = (spx_int16_t)((uint32_t)w >> 16);
	return r;
}

static spx_word32_t aec_store_float(spx_float_t r)
{
	return (spx_word32_t)((uint16_t)r.m | ((uint32_t)(uint16_t)r.e << 16));
}

static spx_float_t aec_float_one(void)
{
	return aec_load_float(FLOAT_ONE);
}

static spx_float_t aec_pseudofloat(int32_t x)
{
	spx_float_t r;
	int e;
	int sign = 0;

	if (x < 0) {
		sign = 1;
		x = -x;
	}
	if (x == 0) {
		r.m = 0;
		r.e = 0;
		return r;
	}
	e = aec_ilog2((uint32_t)x) - 14;
	if (e > 0)
		x >>= e;
	else
		x <<= -e;
	r.m = (int16_t)(sign ? -x : x);
	r.e = (int16_t)e;
	return r;
}

static spx_float_t aec_float_add(spx_float_t a, spx_float_t b)
{
	spx_float_t r;
	int shift;

	if (a.m == 0)
		return b;
	if (b.m == 0)
		return a;
	if (a.e > b.e) {
		shift = a.e - b.e + 1;
		if (shift > 15)
			shift = 15;
		r.m = (int16_t)((a.m >> 1) + (b.m >> shift));
		r.e = (int16_t)(a.e + 1);
	} else {
		shift = b.e - a.e + 1;
		if (shift > 15)
			shift = 15;
		r.m = (int16_t)((b.m >> 1) + (a.m >> shift));
		r.e = (int16_t)(b.e + 1);
	}
	if (r.m > 0) {
		if (r.m < 16384) {
			r.m = (int16_t)(r.m << 1);
			r.e = (int16_t)(r.e - 1);
		}
	} else if (r.m > -16384) {
		r.m = (int16_t)(r.m << 1);
		r.e = (int16_t)(r.e - 1);
	}
	return r;
}

/* as upstream FLOAT_SUB, including its return of b when a is zero */
static spx_float_t aec_float_sub(spx_float_t a, spx_float_t b)
{
	spx_float_t r;
	int shift;

	if (a.m == 0)
		return b;
	if (b.m == 0)
		return a;
	if (a.e > b.e) {
		shift = a.e - b.e + 1;
		if (shift > 15)
			shift = 15;
		r.m = (int16_t)((a.m >> 1) - (b.m >> shift));
		r.e = (int16_t)(a.e + 1);
	} else {
		shift = b.e - a.e + 1;
		if (shift > 15)
			shift = 15;
		r.m = (int16_t)((a.m >> shift) - (b.m >> 1));
		r.e = (int16_t)(b.e + 1);
	}
	if (r.m > 0) {
		if (r.m < 16384) {
			r.m = (int16_t)(r.m << 1);
			r.e = (int16_t)(r.e - 1);
		}
	} else if (r.m > -16384) {
		r.m = (int16_t)(r.m << 1);
		r.e = (int16_t)(r.e - 1);
	}
	return r;
}

static int aec_float_lt(spx_float_t a, spx_float_t b)
{
	int shift;

	if (a.m == 0)
		return b.m > 0;
	if (b.m == 0)
		return a.m < 0;
	if (a.e > b.e) {
		shift = a.e - b.e + 1;
		if (shift > 15)
			shift = 15;
		return (a.m >> 1) < (b.m >> shift);
	}
	shift = b.e - a.e + 1;
	if (shift > 15)
		shift = 15;
	return (b.m >> 1) > (a.m >> shift);
}

static spx_float_t aec_float_mult(spx_float_t a, spx_float_t b)
{
	spx_float_t r;

	r.m = (int16_t)(((int32_t)a.m * (int32_t)b.m) >> 15);
	r.e = (int16_t)(a.e + b.e + 15);
	if (r.m > 0) {
		if (r.m < 16384) {
			r.m = (int16_t)(r.m << 1);
			r.e = (int16_t)(r.e - 1);
		}
	} else if (r.m > -16384) {
		r.m = (int16_t)(r.m << 1);
		r.e = (int16_t)(r.e - 1);
	}
	return r;
}

static spx_float_t aec_float_amult(spx_float_t a, spx_float_t b)
{
	spx_float_t r;

	r.m = (int16_t)(((int32_t)a.m * (int32_t)b.m) >> 15);
	r.e = (int16_t)(a.e + b.e + 15);
	return r;
}

static spx_float_t aec_float_mul32u(int32_t a, int32_t b)
{
	spx_float_t r;
	int e1;
	int e2;

	if (a == 0 || b == 0) {
		r.m = 0;
		r.e = 0;
		return r;
	}
	e1 = aec_ilog2((uint32_t)(a < 0 ? -a : a));
	if (e1 - 14 > 0)
		a >>= e1 - 14;
	else
		a <<= 14 - e1;
	e2 = aec_ilog2((uint32_t)(b < 0 ? -b : b));
	if (e2 - 14 > 0)
		b >>= e2 - 14;
	else
		b <<= 14 - e2;
	r.m = (int16_t)(((int32_t)(int16_t)a * (int32_t)(int16_t)b) >> 15);
	r.e = (int16_t)(e1 + e2 - 13);
	return r;
}

static spx_float_t aec_float_shl(spx_float_t a, int b)
{
	a.e = (int16_t)(a.e + b);
	return a;
}

static int16_t aec_float_extract16(spx_float_t a)
{
	if (a.e < 0)
		return (int16_t)(((int32_t)a.m + (1 << (-a.e - 1))) >> -a.e);
	return (int16_t)(a.m << a.e);
}

static int32_t aec_float_extract32(spx_float_t a)
{
	if (a.e < 0)
		return ((int32_t)a.m + (1 << (-a.e - 1))) >> -a.e;
	return (int32_t)a.m << a.e;
}

static int32_t aec_float_mul32(spx_float_t a, int32_t b)
{
	int32_t prod = aec_mult16_32_q15(a.m, b);
	int shift = -a.e - 15;

	if (shift > 0)
		return prod >> shift;
	return prod << -shift;
}

static void aec_warn(const char *fmt, const char *msg, int value, int with_int)
{
	void (*printf_cb)(const char *, ...);

	if ((sdfilter_global_zone_mask & 2) == 0)
		return;
	printf_cb = (void (*)(const char *, ...))((uintptr_t *)g_sdlib_cb_V2_2)[2];
	if (with_int)
		printf_cb(fmt, msg, value);
	else
		printf_cb(fmt, msg);
}

static spx_float_t aec_float_divu(spx_float_t a, spx_float_t b)
{
	spx_float_t r;
	int e = 0;
	int32_t num;
	int16_t den;
	uint32_t abs_num;
	uint32_t abs_den;
	uint32_t quot;
	int sign;

	if (b.m <= 0) {
		aec_warn("## warning: %s %d\n", "Attempted to divide by", b.m, 1);
		return aec_float_one();
	}
	num = a.m;
	if (a.m < 0)
		a.m = (int16_t)(-a.m);
	while (a.m >= b.m) {
		e++;
		a.m = (int16_t)(a.m >> 1);
	}
	num <<= 15 - e;
	den = b.m;
	sign = (den < 0) ^ (num < 0);
	abs_den = den < 0 ? (uint32_t)(-(int32_t)den) : (uint32_t)den;
	abs_num = num < 0 ? (uint32_t)(-num) : (uint32_t)num;
	quot = udiv_32by32_arm9e((uint32_t)(int16_t)abs_den, abs_num);
	if (sign)
		quot = (uint32_t)(-(int32_t)quot);
	r.m = (int16_t)quot;
	r.e = (int16_t)(a.e - b.e - 15 + e);
	return r;
}

static spx_float_t aec_float_div32(int32_t a, int32_t b)
{
	if (a == 0) {
		spx_float_t z;

		z.m = 0;
		z.e = 0;
		return z;
	}
	return FLOAT_DIV32(a, b);
}

static spx_float_t aec_float_div32_float(int32_t a, spx_float_t b)
{
	spx_float_t r;
	int e;
	int32_t aa = a;
	int16_t den;
	uint32_t abs_num;
	uint32_t abs_den;
	uint32_t quot;
	int sign;

	if (a == 0) {
		r.m = 0;
		r.e = 0;
		return r;
	}
	e = aec_ilog2((uint32_t)(aa < 0 ? -aa : aa)) -
	    aec_ilog2((uint32_t)(b.m - 1)) - 15;
	if (e > 0)
		aa >>= e;
	else
		aa <<= -e;
	if ((aa < 0 ? -aa : aa) >= ((int32_t)(b.m - 1) << 15)) {
		aa >>= 1;
		e++;
	}
	den = b.m;
	sign = (den < 0) ^ (aa < 0);
	abs_den = den < 0 ? (uint32_t)(-(int32_t)den) : (uint32_t)den;
	abs_num = aa < 0 ? (uint32_t)(-aa) : (uint32_t)aa;
	quot = udiv_32by32_arm9e((uint32_t)(int16_t)abs_den, abs_num);
	if (sign)
		quot = (uint32_t)(-(int32_t)quot);
	r.m = (int16_t)quot;
	r.e = (int16_t)(e - b.e);
	return r;
}

static spx_float_t aec_float_sqrt(spx_float_t a)
{
	spx_float_t r;
	int32_t m;

	m = (int32_t)a.m << 14;
	r.e = (int16_t)(a.e - 14);
	if (r.e & 1) {
		r.e = (int16_t)(r.e - 1);
		m <<= 1;
	}
	r.e = (int16_t)(r.e >> 1);
	r.m = spx_sqrt(m);
	return r;
}

static void aec_power_spectrum(const int16_t *X, int32_t *ps, int N)
{
	int i;
	int j;

	ps[0] = (int32_t)X[0] * (int32_t)X[0];
	for (i = 1, j = 1; i < N - 1; i += 2, j++)
		ps[j] = (int32_t)X[i] * (int32_t)X[i] +
			(int32_t)X[i + 1] * (int32_t)X[i + 1];
	ps[j] = (int32_t)X[i] * (int32_t)X[i];
}

static void aec_spectral_mul_accum16(int16_t *const *X, const int16_t *Y,
				     int16_t *acc, int N, int M)
{
	int i;
	int j;
	int32_t tmp1;
	int32_t tmp2;

	tmp1 = 0;
	for (j = 0; j < M; j++)
		tmp1 += (int32_t)X[j][0] * (int32_t)Y[j * N];
	acc[0] = (int16_t)((tmp1 + 1024) >> 11);
	for (i = 1; i < N - 1; i += 2) {
		tmp1 = 0;
		tmp2 = 0;
		for (j = 0; j < M; j++) {
			tmp1 += (int32_t)X[j][i] * (int32_t)Y[j * N + i] -
				(int32_t)X[j][i + 1] * (int32_t)Y[j * N + i + 1];
			tmp2 += (int32_t)X[j][i + 1] * (int32_t)Y[j * N + i] +
				(int32_t)X[j][i] * (int32_t)Y[j * N + i + 1];
		}
		acc[i] = (int16_t)((tmp1 + 1024) >> 11);
		acc[i + 1] = (int16_t)((tmp2 + 1024) >> 11);
	}
	tmp1 = 0;
	for (j = 0; j < M; j++)
		tmp1 += (int32_t)X[j][N - 1] * (int32_t)Y[(j + 1) * N - 1];
	acc[N - 1] = (int16_t)((tmp1 + 1024) >> 11);
}

static void aec_spectral_mul_accum(int16_t *const *X, const int32_t *W,
				   int16_t *acc, int N, int M)
{
	int i;
	int j;
	int32_t tmp1;
	int32_t tmp2;

	tmp1 = 0;
	for (j = 0; j < M; j++)
		tmp1 += (int32_t)X[j][0] * (int32_t)(int16_t)(W[j * N] >> 16);
	acc[0] = (int16_t)((tmp1 + 1024) >> 11);
	for (i = 1; i < N - 1; i += 2) {
		tmp1 = 0;
		tmp2 = 0;
		for (j = 0; j < M; j++) {
			int16_t wr = (int16_t)(W[j * N + i] >> 16);
			int16_t wi = (int16_t)(W[j * N + i + 1] >> 16);

			/* stock negates the whole word before taking its top half */
			tmp1 += (int32_t)X[j][i] * (int32_t)wr +
				(int32_t)X[j][i + 1] *
				(int32_t)(int16_t)(-W[j * N + i + 1] >> 16);
			tmp2 += (int32_t)X[j][i + 1] * (int32_t)wr +
				(int32_t)X[j][i] * (int32_t)wi;
		}
		acc[i] = (int16_t)((tmp1 + 1024) >> 11);
		acc[i + 1] = (int16_t)((tmp2 + 1024) >> 11);
	}
	tmp1 = 0;
	for (j = 0; j < M; j++)
		tmp1 += (int32_t)X[j][N - 1] *
			(int32_t)(int16_t)(W[(j + 1) * N - 1] >> 16);
	acc[N - 1] = (int16_t)((tmp1 + 1024) >> 11);
}

static void aec_weighted_spectral_mul_conj(const spx_float_t *w, spx_float_t p,
					   const int16_t *X, const int16_t *Y,
					   int32_t *prod, int N)
{
	int i;
	int j;
	spx_float_t W;

	W = aec_float_amult(p, w[0]);
	prod[0] = aec_float_mul32(W, (int32_t)X[0] * (int32_t)Y[0]);
	for (i = 1, j = 1; i < N - 1; i += 2, j++) {
		W = aec_float_amult(p, w[j]);
		prod[i] = aec_float_mul32(
			W, (int32_t)X[i] * (int32_t)Y[i] +
				   (int32_t)X[i + 1] * (int32_t)Y[i + 1]);
		prod[i + 1] = aec_float_mul32(
			W, (int32_t)(-X[i + 1]) * (int32_t)Y[i] +
				   (int32_t)X[i] * (int32_t)Y[i + 1]);
	}
	W = aec_float_amult(p, w[j]);
	prod[i] = aec_float_mul32(W, (int32_t)X[i] * (int32_t)Y[i]);
}

static void aec_adjust_prop(void *st, int N, int M)
{
	int j;
	int i;
	int16_t *prop;
	int32_t *W;
	int32_t max_sum = 1;
	int32_t prop_sum = 1;
	int best_i = 0;

	prop = *(int16_t **)((char *)st + 0xb0);
	W = *(int32_t **)((char *)st + 0x64);
	if (M > 0) {
		for (j = 0; j < M; j++) {
			int32_t tmp = 1;
			int16_t pval;

			if (N > 0) {
				for (i = 0; i < N; i++) {
					int16_t v = (int16_t)(W[j * N + i] >> 18);

					tmp += (int32_t)v * (int32_t)v;
				}
			}
			if (tmp < 0)
				tmp = -tmp;
			if (tmp > 536870912)
				tmp = 536870912;
			pval = spx_sqrt(tmp);
			prop[j] = pval;
			if (pval > max_sum) {
				max_sum = pval;
				best_i = j;
			}
		}
		for (j = 0; j < M; j++) {
			prop[j] = (int16_t)(prop[j] +
					    ((max_sum * 0xccd) >> 15));
			prop_sum += prop[j];
		}
		for (j = 0; j < M; j++) {
			int32_t num = (int32_t)prop[j] * 0x7eb8;
			int sign = (prop_sum < 0) ^ (num < 0);
			uint32_t abs_den = prop_sum < 0 ?
				(uint32_t)(-prop_sum) : (uint32_t)prop_sum;
			uint32_t abs_num = num < 0 ?
				(uint32_t)(-num) : (uint32_t)num;
			uint32_t quot = udiv_32by32_arm9e(abs_den, abs_num);

			if (sign)
				quot = (uint32_t)(-(int32_t)quot);
			prop[j] = (int16_t)quot;
		}
	}
	*(int32_t *)((char *)st + 0x68) = best_i;
}

static void aec_constrain_filter(void *st, int N, int M, int frame_size)
{
	int j;
	int i;
	int32_t *W;
	int16_t *wtmp;
	int16_t *wtmp2;
	int cancel_count;
	int best;

	if (M <= 0)
		return;
	cancel_count = *(int32_t *)((char *)st + 0x10);
	best = *(int32_t *)((char *)st + 0x68);
	W = *(int32_t **)((char *)st + 0x64);
	wtmp = *(int16_t **)((char *)st + 0x88);
	wtmp2 = *(int16_t **)((char *)st + 0x8c);
	for (j = 0; j < M; j++) {
		if (j != best && (cancel_count % M) != j)
			continue;
		if (N > 0) {
			for (i = 0; i < N; i++)
				wtmp2[i] = (int16_t)((W[j * N + i] + 1048576) >> 21);
		}
		g_sd_aec_fft->ifft(*(void **)((char *)st + 0xb4), wtmp2, wtmp);
		if (frame_size > 0)
			memset(wtmp, 0, (size_t)frame_size << 1);
		if (N > frame_size) {
			for (i = frame_size; i < N; i++)
				wtmp[i] = (int16_t)(wtmp[i] << 3);
		}
		g_sd_aec_fft->fft(*(void **)((char *)st + 0xb4), wtmp, wtmp2);
		if (N > 0) {
			for (i = 0; i < N; i++)
				W[j * N + i] -= (int32_t)wtmp2[i] << 17;
		}
	}
}

void speex_echo_cancellation(void *st, const int16_t *in, const int16_t *far_end,
			     int16_t *out)
{
	int frame_size;
	int N;
	int M;
	int i;
	int j;
	int16_t *x;
	int16_t **X;
	int16_t *near;
	int16_t *e;
	int16_t *y;
	int16_t *Y;
	int16_t *E;
	int16_t *foreground;
	int32_t *W;
	int32_t *Rf;
	int32_t *Yf;
	int32_t *Xf;
	int32_t *Eh;
	int32_t *Yh;
	int32_t *power;
	int32_t *PHI;
	spx_float_t *power_1;
	int16_t *window;
	int16_t *last_y;
	void *saved;
	int32_t Sxx;
	int32_t Sff;
	int32_t See;
	int32_t Syy;
	int32_t Sdd;
	int32_t Sey;
	int32_t Dbf;
	int32_t SffSee;
	spx_float_t Pey;
	spx_float_t Pyy;
	spx_float_t alpha;
	spx_float_t alpha_1;
	int16_t leak;
	int16_t RER;
	int16_t ss;
	int16_t ss_1;
	int16_t spec_average;
	int adapted;
	int saturated;
	int sat2;
	int update_foreground;
	int reset_background;
	int old_adapted;
	uint8_t flags;
	int32_t tmp32;

	frame_size = *(int32_t *)st;
	N = *(int32_t *)((char *)st + 4);
	M = *(int32_t *)((char *)st + 8);
	*(int32_t *)((char *)st + 0x10) += 1;
	x = *(int16_t **)((char *)st + 0x44);
	memcpy(x, x + frame_size, (size_t)frame_size << 1);
	if (frame_size > 0) {
		for (i = 0; i < frame_size; i++)
			x[frame_size + i] = far_end[i];
	}
	saturated = *(int32_t *)((char *)st + 0x1c);
	if (saturated < 0)
		saturated = 0;
	*(int32_t *)((char *)st + 0x1c) = saturated;
	X = *(int16_t ***)((char *)st + 0x48);
	saved = X[M];
	if (M - 1 >= 0) {
		for (j = M - 1; j >= 0; j--)
			X[j + 1] = X[j];
	}
	X[0] = saved;
	g_sd_aec_fft->fft(*(void **)((char *)st + 0xb4), x, X[0]);
	Sxx = mdf_inner_prod(x + frame_size, x + frame_size, frame_size);
	*(int16_t **)((char *)st + 0x4c) = out;
	filter_dc_notch16(in, *(int16_t *)((char *)st + 0xc0), x, frame_size,
			  (int32_t *)((char *)st + 0xc4));
	near = *(int16_t **)((char *)st + 0x4c);
	if (frame_size > 0) {
		for (i = 0; i < frame_size; i++)
			near[i] = x[i];
	}
	sat2 = *(int32_t *)((char *)st + 0x20);
	if (sat2 < 0)
		sat2 = 0;
	*(int32_t *)((char *)st + 0x20) = sat2;

	if (*(int32_t *)((char *)st + 0x18) != 0)
		aec_adjust_prop(st, N, M);

	sat2 = *(int32_t *)((char *)st + 0x20);
	if (sat2 == 0 && M > 0) {
		int16_t *prop = *(int16_t **)((char *)st + 0xb0);

		W = *(int32_t **)((char *)st + 0x64);
		power_1 = *(spx_float_t **)((char *)st + 0x84);
		E = *(int16_t **)((char *)st + 0x5c);
		PHI = *(int32_t **)((char *)st + 0x60);
		X = *(int16_t ***)((char *)st + 0x48);
		for (j = M - 1; j >= 0; j--) {
			spx_float_t p = aec_float_shl(aec_pseudofloat(prop[j]),
						      -15);

			aec_weighted_spectral_mul_conj(power_1, p, X[j + 1], E,
						       PHI, N);
			for (i = 0; i < N; i++)
				W[j * N + i] += PHI[i];
		}
	}

	saturated = *(int32_t *)((char *)st + 0x1c);
	sat2 = *(int32_t *)((char *)st + 0x20);
	flags = *((uint8_t *)st + 0xe0);
	flags = (uint8_t)(flags & 0xf9);
	if (saturated != 0)
		flags |= 4;
	if (sat2 != 0)
		flags |= 2;
	*((uint8_t *)st + 0xe0) = flags;
	if (saturated > 0)
		*(int32_t *)((char *)st + 0x1c) = saturated - 1;
	if (sat2 > 0)
		*(int32_t *)((char *)st + 0x20) = sat2 - 1;

	X = *(int16_t ***)((char *)st + 0x48);
	*(int16_t **)((char *)st + 0x40) = X[M];
	*(int16_t **)((char *)st + 0x90) = X[M];
	aec_constrain_filter(st, N, M, frame_size);

	e = *(int16_t **)((char *)st + 0x40);
	foreground = *(int16_t **)((char *)st + 0x6c);
	Y = *(int16_t **)((char *)st + 0x58);
	if (M > 0)
		aec_spectral_mul_accum16(X, foreground, Y, N, M);
	else {
		Y[0] = 0;
		if (N > 2) {
			for (i = 1; i < N - 1; i++)
				Y[i] = 0;
		}
		Y[N - 1] = 0;
	}
	g_sd_aec_fft->ifft(*(void **)((char *)st + 0xb4), Y, e);
	near = *(int16_t **)((char *)st + 0x4c);
	if (frame_size > 0) {
		for (i = 0; i < frame_size; i++)
			e[i] = (int16_t)(near[i] - e[frame_size + i]);
	}
	Sff = mdf_inner_prod(e, e, frame_size);

	Y = *(int16_t **)((char *)st + 0x58);
	X = *(int16_t ***)((char *)st + 0x48);
	if (M > 0)
		aec_spectral_mul_accum(X, *(int32_t **)((char *)st + 0x64),
				       Y, N, M);
	g_sd_aec_fft->ifft(*(void **)((char *)st + 0xb4), Y,
			   *(int16_t **)((char *)st + 0x50));
	y = *(int16_t **)((char *)st + 0x50);
	e = *(int16_t **)((char *)st + 0x40);
	if (frame_size > 0) {
		for (i = 0; i < frame_size; i++)
			e[i] = (int16_t)(e[frame_size + i] - y[frame_size + i]);
	}
	Dbf = 10 + mdf_inner_prod(e, e, frame_size);
	near = *(int16_t **)((char *)st + 0x4c);
	if (frame_size > 0) {
		for (i = 0; i < frame_size; i++)
			e[i] = (int16_t)(near[i] - y[frame_size + i]);
	}
	See = mdf_inner_prod(e, e, frame_size);

	SffSee = Sff - See;
	*(int32_t *)((char *)st + 0x70) =
		aec_mult16_32_q15(0x4ccd, *(int32_t *)((char *)st + 0x70)) +
		aec_mult16_32_q15(0x3333, SffSee);
	*(int32_t *)((char *)st + 0x74) =
		aec_mult16_32_q15(0x6ccd, *(int32_t *)((char *)st + 0x74)) +
		aec_mult16_32_q15(0x1333, SffSee);
	{
		spx_float_t dvar1 = aec_load_float(
			*(uint32_t *)((char *)st + 0x78));
		spx_float_t dvar2 = aec_load_float(
			*(uint32_t *)((char *)st + 0x7c));
		spx_float_t v1 = {23593, -16};
		spx_float_t v2 = {23675, -15};

		dvar1 = aec_float_add(
			aec_float_mult(v1, dvar1),
			aec_float_mul32u(aec_mult16_32_q15(0x3333, Sff),
					 aec_mult16_32_q15(0x3333, Dbf)));
		dvar2 = aec_float_add(
			aec_float_mult(v2, dvar2),
			aec_float_mul32u(aec_mult16_32_q15(0x1333, Sff),
					 aec_mult16_32_q15(0x1333, Dbf)));
		*(uint32_t *)((char *)st + 0x78) = aec_store_float(dvar1);
		*(uint32_t *)((char *)st + 0x7c) = aec_store_float(dvar2);

		update_foreground = 0;
		if (aec_float_lt(aec_float_mul32u(Sff, Dbf),
				 aec_float_mul32u(SffSee,
						  SffSee < 0 ? -SffSee : SffSee)))
			update_foreground = 1;
		else {
			spx_float_t u1 = {16384, -15};
			int32_t davg1 = *(int32_t *)((char *)st + 0x70);

			if (aec_float_lt(aec_float_mult(u1, dvar1),
					 aec_float_mul32u(davg1,
							  davg1 < 0 ? -davg1 :
								      davg1)))
				update_foreground = 1;
			else {
				spx_float_t u2 = {16384, -16};
				int32_t davg2 = *(int32_t *)((char *)st + 0x74);

				if (aec_float_lt(
					    aec_float_mult(u2, dvar2),
					    aec_float_mul32u(
						    davg2,
						    davg2 < 0 ? -davg2 : davg2)))
					update_foreground = 1;
			}
		}
	}

	if (update_foreground) {
		*(int32_t *)((char *)st + 0x70) = 0;
		*(int32_t *)((char *)st + 0x74) = 0;
		*(uint32_t *)((char *)st + 0x78) = 0;
		*(uint32_t *)((char *)st + 0x7c) = 0;
		W = *(int32_t **)((char *)st + 0x64);
		foreground = *(int16_t **)((char *)st + 0x6c);
		if (M * N > 0) {
			for (i = 0; i < M * N; i++)
				foreground[i] = (int16_t)((W[i] + 32768) >> 16);
		}
		window = *(int16_t **)((char *)st + 0xac);
		e = *(int16_t **)((char *)st + 0x40);
		y = *(int16_t **)((char *)st + 0x50);
		if (frame_size > 0) {
			for (i = 0; i < frame_size; i++)
				e[frame_size + i] = (int16_t)(
					/* the table holds half of the window: mirror it */
					(((int32_t)window[frame_size - i] *
					  (int32_t)e[frame_size + i]) >> 15) +
					(((int32_t)window[i] *
					  (int32_t)y[frame_size + i]) >> 15));
		}
	} else {
		spx_float_t back = {16384, -12};
		spx_float_t dvar1 = aec_load_float(
			*(uint32_t *)((char *)st + 0x78));
		spx_float_t dvar2 = aec_load_float(
			*(uint32_t *)((char *)st + 0x7c));
		int32_t davg1 = *(int32_t *)((char *)st + 0x70);
		int32_t davg2 = *(int32_t *)((char *)st + 0x74);

		reset_background = 0;
		if (aec_float_lt(aec_float_mult(back,
						aec_float_mul32u(Sff, Dbf)),
				 aec_float_mul32u(-(SffSee),
						  SffSee < 0 ? -SffSee :
							       SffSee)))
			reset_background = 1;
		if (aec_float_lt(aec_float_mult(back, dvar1),
				 aec_float_mul32u(-davg1,
						  davg1 < 0 ? -davg1 : davg1)))
			reset_background = 1;
		if (aec_float_lt(aec_float_mult(back, dvar2),
				 aec_float_mul32u(-davg2,
						  davg2 < 0 ? -davg2 : davg2)))
			reset_background = 1;
		if (reset_background) {
			W = *(int32_t **)((char *)st + 0x64);
			foreground = *(int16_t **)((char *)st + 0x6c);
			if (M * N > 0) {
				for (i = 0; i < M * N; i++)
					W[i] = (int32_t)foreground[i] << 16;
			}
			y = *(int16_t **)((char *)st + 0x50);
			e = *(int16_t **)((char *)st + 0x40);
			near = *(int16_t **)((char *)st + 0x4c);
			if (frame_size > 0) {
				memcpy(y + frame_size, e + frame_size,
				       (size_t)frame_size << 1);
				for (i = 0; i < frame_size; i++)
					e[i] = (int16_t)(near[i] -
							 y[frame_size + i]);
			}
			See = Sff;
			*(int32_t *)((char *)st + 0x70) = 0;
			*(int32_t *)((char *)st + 0x74) = 0;
			*(uint32_t *)((char *)st + 0x78) = 0;
			*(uint32_t *)((char *)st + 0x7c) = 0;
		}
	}

	near = *(int16_t **)((char *)st + 0x4c);
	Sdd = mdf_inner_prod(near, near, frame_size);
	e = *(int16_t **)((char *)st + 0x40);
	if (frame_size > 0) {
		for (i = 0; i < frame_size; i++) {
			int32_t diff = (int32_t)near[i] -
				       (int32_t)e[frame_size + i];

			out[i] = aec_sat16(diff);
			*(int16_t *)((char *)st + 0xbc) = (int16_t)diff;
		}
	}
	e = *(int16_t **)((char *)st + 0x40);
	memcpy(e + frame_size, e, (size_t)frame_size << 1);
	memset(e, 0, (size_t)frame_size << 1);
	y = *(int16_t **)((char *)st + 0x50);
	Sey = mdf_inner_prod(e + frame_size, y + frame_size, frame_size);
	Syy = mdf_inner_prod(y + frame_size, y + frame_size, frame_size);
	*(int32_t *)((char *)st + 0xd8) = Sey;
	E = *(int16_t **)((char *)st + 0x5c);
	g_sd_aec_fft->fft(*(void **)((char *)st + 0xb4), e, E);
	memset(y, 0, (size_t)frame_size << 1);
	Y = *(int16_t **)((char *)st + 0x58);
	g_sd_aec_fft->fft(*(void **)((char *)st + 0xb4), y, Y);
	Rf = *(int32_t **)((char *)st + 0x90);
	Yf = *(int32_t **)((char *)st + 0x94);
	aec_power_spectrum(E, Rf, N);
	aec_power_spectrum(Y, Yf, N);

	if (Syy < 0 || Sxx < 0 || See < 0) {
		*(int32_t *)((char *)st + 0x24) += 50;
		if (frame_size > 0)
			memset(out, 0, (size_t)frame_size << 1);
	} else if ((Sff >> 2) > Sdd + *(int32_t *)((char *)st + 0xd4)) {
		*(int32_t *)((char *)st + 0x24) += 1;
	} else {
		*(int32_t *)((char *)st + 0x24) = 0;
	}
	if (*(int32_t *)((char *)st + 0x24) >= 50) {
		aec_warn("## warning: %s\n",
			 "The echo canceller started acting funny and got slapped (reset). It swears it will behave now.",
			 0, 0);
		speex_echo_state_reset(st);
		return;
	}

	{
		int32_t floor_see = (N * 100) >> 6;

		if (See < floor_see)
			See = floor_see;
	}
	/* from here on the far-end energy covers this frame and the last one */
	{
		int32_t last = *(int32_t *)((char *)st + 0xcc);

		*(int32_t *)((char *)st + 0xcc) = Sxx;
		Sxx += last;
		*(int32_t *)((char *)st + 0xdc) = Sxx;
	}

	Xf = *(int32_t **)((char *)st + 0x98);
	X = *(int16_t ***)((char *)st + 0x48);
	aec_power_spectrum(X[0], Xf, N);
	power = *(int32_t **)((char *)st + 0x80);
	ss = *(int16_t *)((char *)st + 0xd0);
	ss_1 = *(int16_t *)((char *)st + 0xd2);
	if (frame_size >= 0) {
		for (j = 0; j <= frame_size; j++)
			power[j] = aec_mult16_32_q15(ss_1, power[j]) + 1 +
				   aec_mult16_32_q15(ss, Xf[j]);
	}

	Pey = aec_float_one();
	Pyy = aec_float_one();
	Rf = *(int32_t **)((char *)st + 0x90);
	Yf = *(int32_t **)((char *)st + 0x94);
	Eh = *(int32_t **)((char *)st + 0x9c);
	Yh = *(int32_t **)((char *)st + 0xa0);
	spec_average = *(int16_t *)((char *)st + 0x2c);
	if (frame_size >= 0) {
		for (j = frame_size; j >= 0; j--) {
			spx_float_t Eh_f = aec_pseudofloat(Rf[j] - Eh[j]);
			spx_float_t Yh_f = aec_pseudofloat(Yf[j] - Yh[j]);

			Pey = aec_float_add(Pey, aec_float_mult(Eh_f, Yh_f));
			Pyy = aec_float_add(Pyy, aec_float_mult(Yh_f, Yh_f));
			Eh[j] = aec_mult16_32_q15((int16_t)(32767 - spec_average),
						  Eh[j]) +
				aec_mult16_32_q15(spec_average, Rf[j]);
			Yh[j] = aec_mult16_32_q15((int16_t)(32767 - spec_average),
						  Yh[j]) +
				aec_mult16_32_q15(spec_average, Yf[j]);
		}
	}
	Pyy = aec_float_sqrt(Pyy);
	Pey = aec_float_divu(Pey, Pyy);

	/* beta0 and beta_max, set from the sampling rate */
	tmp32 = aec_mult16_32_q15(*(int16_t *)((char *)st + 0x2e), Syy);
	{
		int32_t lim = aec_mult16_32_q15(*(int16_t *)((char *)st + 0x30),
						See);

		if (tmp32 > lim)
			tmp32 = lim;
	}
	alpha = aec_float_div32(tmp32, See);
	alpha_1 = aec_float_sub(aec_float_one(), alpha);
	{
		spx_float_t pey_s = aec_load_float(
			*(uint32_t *)((char *)st + 0xa4));
		spx_float_t pyy_s = aec_load_float(
			*(uint32_t *)((char *)st + 0xa8));

		pey_s = aec_float_add(aec_float_mult(alpha_1, pey_s),
				      aec_float_mult(alpha, Pey));
		pyy_s = aec_float_add(aec_float_mult(alpha_1, pyy_s),
				      aec_float_mult(alpha, Pyy));
		if (aec_float_lt(pyy_s, aec_float_one()))
			pyy_s = aec_float_one();
		{
			spx_float_t min_leak = {20972, -22};

			if (aec_float_lt(pey_s, aec_float_mult(min_leak, pyy_s)))
				pey_s = aec_float_mult(min_leak, pyy_s);
		}
		if (aec_float_lt(pyy_s, pey_s))
			pey_s = pyy_s;
		*(uint32_t *)((char *)st + 0xa4) = aec_store_float(pey_s);
		*(uint32_t *)((char *)st + 0xa8) = aec_store_float(pyy_s);
		leak = aec_float_extract16(
			aec_float_shl(aec_float_divu(pey_s, pyy_s), 14));
		if (leak > 16383)
			leak = 32767;
		else
			leak = (int16_t)(leak << 1);
		*(int16_t *)((char *)st + 0x38) = leak;
	}

	tmp32 = aec_mult16_32_q15(leak, Syy);
	tmp32 = (Sxx >> 13) + tmp32 + (tmp32 << 1);
	{
		spx_float_t bound = aec_pseudofloat(Sey);

		bound = aec_float_divu(aec_float_mult(bound, bound),
				       aec_pseudofloat(1 + Syy));
		if (aec_float_lt(aec_pseudofloat(See), bound))
			tmp32 = See;
		else if (tmp32 < aec_float_extract32(bound))
			tmp32 = aec_float_extract32(bound);
	}
	if (tmp32 > (See >> 1))
		tmp32 = See >> 1;
	RER = aec_float_extract16(aec_float_shl(aec_float_div32(tmp32, See), 15));

	if (*(int32_t *)((char *)st + 0x18) == 0 &&
	    *(int32_t *)((char *)st + 0x34) > 0x30000)
		*(int32_t *)((char *)st + 0x18) = 1;
	/* stock re-reads the flag, so a filter that just adapted counts */
	old_adapted = *(int32_t *)((char *)st + 0x18);
	flags = *((uint8_t *)st + 0xe0);
	if ((flags & 1) == 0 && Sxx > 100000) {
		if (leak <= 0x40a)
			*(int32_t *)((char *)st + 0x14) += 50;
		else if (leak <= 0xccc)
			*(int32_t *)((char *)st + 0x14) += 1;
		if (*(int32_t *)((char *)st + 0x14) > 250)
			*((uint8_t *)st + 0xe0) |= 1;
		if (old_adapted != 0)
			*((uint8_t *)st + 0xe0) |= 1;
	}

	power_1 = *(spx_float_t **)((char *)st + 0x84);
	Rf = *(int32_t **)((char *)st + 0x90);
	Yf = *(int32_t **)((char *)st + 0x94);
	power = *(int32_t **)((char *)st + 0x80);
	if (old_adapted) {
		if (frame_size >= 0) {
			for (i = 0; i <= frame_size; i++) {
				int32_t r;
				int32_t ee;

				r = aec_mult16_32_q15(leak, Yf[i] << 3);
				ee = (Rf[i] << 3) + 1;
				if (r > (ee >> 1))
					r = ee >> 1;
				r = aec_mult16_32_q15(0x599a, r) +
				    aec_mult16_32_q15(0x2666,
						      aec_mult16_32_q15(RER, ee));
				power_1[i] = aec_float_shl(
					aec_float_div32_float(
						r, aec_float_mul32u(
							   ee, power[i] + 10)),
					27);
			}
		}
	} else {
		int16_t adapt_rate = 0;

		if (Sxx > ((N * 1000) >> 6)) {
			tmp32 = aec_mult16_32_q15(0x2000, Sxx);
			if (tmp32 > (See >> 2))
				tmp32 = See >> 2;
			adapt_rate = aec_float_extract16(
				aec_float_shl(aec_float_div32(tmp32, See), 15));
		}
		if (frame_size >= 0) {
			for (i = 0; i <= frame_size; i++)
				power_1[i] = aec_float_shl(
					aec_float_div32(adapt_rate,
							power[i] + 10),
					12);
		}
		*(int32_t *)((char *)st + 0x34) += adapt_rate;
	}

	last_y = *(int16_t **)((char *)st + 0x54);
	memcpy(last_y, last_y + frame_size, (size_t)frame_size << 1);
	adapted = *(int32_t *)((char *)st + 0x18);
	if (adapted && frame_size > 0) {
		x = *(int16_t **)((char *)st + 0x44);
		for (i = 0; i < frame_size; i++)
			last_y[frame_size + i] = (int16_t)(x[i] - out[i]);
	}
}

/* Performs echo cancellation on a frame (deprecated, last arg now ignored) */
void speex_echo_cancel(void *st, const int16_t *in, const int16_t *far_end,
		       int16_t *out, int32_t *Yout)
{
	(void)Yout;
	speex_echo_cancellation(st, in, far_end, out);
}

const void *_SD_AEC_login(void *plogInput)
{
	(void)plogInput;
	_ff9ca706c7(20, AK_AEC_logInfo.bytes);
	return AK_AEC_logInfo.bytes;
}

static union AK_AEC_logInfo_u AK_AEC_logInfo = { { 0, 0, 0, 0, 0, 0, "AEC", 0, 0, (const void *)speex_echo_state_init, (const void *)speex_echo_state_reset, (const void *)speex_echo_state_destroy, (const void *)speex_echo_cancellation, (const void *)speex_echo_get_residual, (const void *)speex_echo_get_frame_info, (const void *)speex_echo_shrink_filter, (const void *)speex_echo_ctl } };

/* hidden in the stock object */
__asm__(".hidden speex_echo_state_destroy");
__asm__(".hidden speex_echo_get_frame_info");
__asm__(".hidden speex_echo_shrink_filter");
__asm__(".hidden speex_echo_state_reset");
__asm__(".hidden speex_echo_ctl");
__asm__(".hidden speex_echo_get_residual");
__asm__(".hidden speex_echo_state_init");
__asm__(".hidden speex_echo_cancellation");
__asm__(".hidden speex_echo_cancel");
__asm__(".hidden g_sd_aec_fft");
