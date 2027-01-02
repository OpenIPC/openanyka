// SPDX-License-Identifier: MIT AND BSD-3-Clause
/* libakaudiofilter/math_approx.c: reconstructed from the machine code of Anyka's AK3918AV130
 * libakaudiofilter, which is published without its source.
 */

/* Follows SpeexDSP's math_approx.h, whose notice is:
 */
/* Copyright (C) 2002 Jean-Marc Valin */
/**
   @file math_approx.h
   @brief Various math approximation functions for Speex
*/
/*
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
#include "arch.h"
#include <stdint.h>

#define L1 32767
#define L2 -7651
#define L3 8277
#define L4 -626
#define C0 3634
#define C1 21173
#define C2 -12627
#define C3 4204
#define K1 8192
#define K2 -4096
#define K3 340
#define K4 -10
#define D0 16384
#define D1 11356
#define D2 3726
#define D3 1301
#define M1 32767
#define M2 -21
#define M3 -11943
#define M4 4936

static spx_word16_t _spx_cos_pi_2(spx_word16_t x);
spx_word16_t spx_sqrt(spx_word32_t x);
spx_word16_t spx_cos(spx_word16_t x);
spx_word16_t spx_cos_norm(spx_word32_t x);
spx_word32_t spx_exp(spx_word16_t x);
spx_word16_t spx_atan(spx_word32_t x);
void filter_dc_notch16(const spx_int16_t *in, spx_word16_t radius, spx_word16_t *out, int len, spx_mem_t *mem);
spx_word32_t mdf_inner_prod(const spx_word16_t *x, const spx_word16_t *y, int len);

static spx_word16_t _spx_cos_pi_2(spx_word16_t x);
extern spx_uint32_t udiv_32by32_arm9e(spx_uint32_t divisor, spx_uint32_t dividend);

static spx_word16_t _spx_cos_pi_2(spx_word16_t x)
{
	spx_word32_t x2;
	spx_word16_t x2s;
	spx_word32_t t;
	spx_word16_t r;

	/* stock keeps x2 in 32 bits; only the polynomial multiplies use int16 */
	x2 = MULT16_16_P15(x, x);
	x2s = (spx_word16_t)x2;
	t = MULT16_16_P15(L4, x2s);
	t = (spx_word16_t)(t + L3);
	t = MULT16_16_P15(t, x2s);
	t = (spx_word16_t)(t + L2);
	r = (spx_word16_t)((L1 - x2) + MULT16_16_P15(t, x2s));
	if (r >= 32766)
		r = 32766;
	return (spx_word16_t)(r + 1);
}

spx_word16_t spx_sqrt(spx_word32_t x)
{
	int k;
	spx_word32_t rt;
	spx_word16_t xs;
	int ilog2;

	/* stock uses clz: ilog2(0) == -1, unlike the table walk in spx_ilog4 */
	ilog2 = 31 - __builtin_clz((unsigned int)x);
	k = (ilog2 >> 1) - 6;
	xs = EXTRACT16(VSHR32(x, k << 1));
	rt = ADD16(C0, MULT16_16_Q14(xs, ADD16(C1, MULT16_16_Q14(xs, ADD16(C2, MULT16_16_Q14(xs, C3))))));
	rt = VSHR32(rt, 7 - k);
	return EXTRACT16(rt);
}

spx_word16_t spx_cos(spx_word16_t x)
{
	spx_word16_t x2;

	if (x < 12868) {
		x2 = MULT16_16_P13(x, x);
		return ADD32(K1, MULT16_16_P13(x2, ADD32(K2, MULT16_16_P13(x2, ADD32(K3, MULT16_16_P13(K4, x2))))));
	} else {
		x = SUB16(25736, x);
		x2 = MULT16_16_P13(x, x);
		return SUB32(-K1, MULT16_16_P13(x2, ADD32(K2, MULT16_16_P13(x2, ADD32(K3, MULT16_16_P13(K4, x2))))));
	}
}

spx_word16_t spx_cos_norm(spx_word32_t x)
{
	x = x & 0x0001ffff;
	if (x > SHL32(EXTEND32(1), 16))
		x = SUB32(SHL32(EXTEND32(1), 17), x);
	if (x & 0x00007fff) {
		if (x < SHL32(EXTEND32(1), 15)) {
			return _spx_cos_pi_2(EXTRACT16(x));
		} else {
			return NEG32(_spx_cos_pi_2(EXTRACT16(65536 - x)));
		}
	} else {
		if (x & 0x0000ffff)
			return 0;
		else if (x & 0x0001ffff)
			return -32767;
		else
			return 32767;
	}
}

spx_word32_t spx_exp(spx_word16_t x)
{
	spx_word16_t y;
	int integer;
	spx_word16_t frac;
	spx_word16_t acc;

	if (x > 21290)
		return 0x7fffffff;
	if (x < -21290)
		return 0;
	y = MULT16_16_P14(23637, x);
	integer = SHR16(y, 11);
	frac = SHL16(y - SHL16(integer, 11), 3);
	acc = ADD16(D2, MULT16_16_Q14(frac, D3));
	acc = ADD16(D1, MULT16_16_Q14(frac, acc));
	acc = ADD16(D0, MULT16_16_Q14(frac, acc));
	return VSHR32(EXTEND32(acc), -integer - 2);
}

spx_word16_t spx_atan(spx_word32_t x)
{
	spx_word16_t xs;
	spx_word16_t t;
	int e;
	spx_word32_t num;
	spx_word32_t den;
	spx_word32_t sign;
	spx_word16_t q;

	if (x <= 32767) {
		xs = (spx_word16_t)x;
		t = MULT16_16_P15(M4, xs);
		t = (spx_word16_t)(t + M3);
		t = MULT16_16_P15(t, xs);
		t = (spx_word16_t)(t + M2);
		t = MULT16_16_P15(t, xs);
		t = (spx_word16_t)(t + M1);
		return (spx_word16_t)((MULT16_16(t, xs) + 16384) >> 16);
	}
	/* stock uses clz: ilog2, unlike the table walk in spx_ilog2 */
	e = 31 - __builtin_clz((unsigned int)x);
	if (e >= 29)
		return 25736;
	den = x >> (e - 14);
	num = SHL32(EXTEND32(32767), 29 - e);
	sign = (den < 0) ^ (num < 0);
	if (den < 0)
		den = -den;
	if (num < 0)
		num = -num;
	q = (spx_word16_t)udiv_32by32_arm9e((spx_uint32_t)(spx_word16_t)den,
					  (spx_uint32_t)num);
	if (sign)
		q = -q;
	xs = q;
	t = MULT16_16_P15(M4, xs);
	t = (spx_word16_t)(t + M3);
	t = MULT16_16_P15(t, xs);
	t = (spx_word16_t)(t + M2);
	t = MULT16_16_P15(t, xs);
	t = (spx_word16_t)(t + M1);
	return (spx_word16_t)(25736 - ((MULT16_16(t, xs) + 16384) >> 16));
}

/* Anyka stores notch_mem at half the Speex scale and uses SMULWB. */
void filter_dc_notch16(const spx_int16_t *in, spx_word16_t radius,
		       spx_word16_t *out, int len, spx_mem_t *mem)
{
	int i;
	spx_word16_t den2;
	spx_mem_t mem0;
	spx_mem_t mem1;
	spx_word16_t radius1;

	radius1 = (spx_word16_t)(32767 - radius);
	den2 = (spx_word16_t)(MULT16_16_Q15(radius, radius) +
			      MULT16_16_Q15(22938, MULT16_16_Q15(radius1, radius1)));
	if (len <= 0)
		return;
	mem0 = mem[0];
	mem1 = mem[1];
	for (i = 0; i < len; i++) {
		spx_word16_t vin = in[i];
		spx_word32_t vin14 = SHL32(EXTEND32(vin), 14);
		spx_word32_t vout = mem0 + vin14;
		spx_word32_t vout2 = SHL32(vout, 1);
		spx_word32_t rad_vout =
			(spx_word32_t)(((int64_t)vout2 * radius) >> 16);
		spx_word32_t y = (rad_vout + 8192) >> 14;

		if (y < -32767)
			y = -32767;
		if (y >= 32767)
			y = 32767;
		out[i] = (spx_word16_t)y;
		mem0 = mem1 + SHL32(rad_vout - vin14, 1);
		mem1 = vin14 - (spx_word32_t)(((int64_t)vout2 * den2) >> 16);
	}
	mem[0] = mem0;
	mem[1] = mem1;
}

/* Anyka accumulates the products in 64 bits and shifts once at the end. */
spx_word32_t mdf_inner_prod(const spx_word16_t *x, const spx_word16_t *y, int len)
{
	int64_t sum = 0;

	len >>= 1;
	while (len--) {
		sum += MULT16_16(*x++, *y++);
		sum += MULT16_16(*x++, *y++);
	}
	return (spx_word32_t)(sum >> 6);
}

/* hidden in the stock object */
__asm__(".hidden spx_sqrt");
__asm__(".hidden spx_cos");
__asm__(".hidden spx_cos_norm");
__asm__(".hidden spx_exp");
__asm__(".hidden spx_atan");
__asm__(".hidden filter_dc_notch16");
__asm__(".hidden mdf_inner_prod");
