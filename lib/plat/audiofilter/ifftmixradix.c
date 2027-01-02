// SPDX-License-Identifier: MIT
/* libakaudiofilter/ifftmixradix.o: reconstructed from the machine code of Anyka's AK3918AV130
 * libakaudiofilter, which is published without its source.
 */
#include <stdint.h>

static void cmul_q15(int16_t xr, int16_t xi, uint32_t w, int round, int16_t *yr, int16_t *yi);
void ifftmixradix_16_arm9e(short *output, short *input, unsigned int length);

/*
 * 16-bit mixed-radix inverse FFT used by the ARM9E audio path.
 * Callers pass length 0x100 (128 packed complex samples). The radix-2 and
 * radix-4 stages are hardcoded for that size; length is used only by the
 * final digit-reversed copy. Twiddle words pack Q15 as (imag << 16) | real.
 * Radix-2 multiplies round with +0x4000 before >> 15; radix-4 multiplies
 * truncate. The input buffer is transformed in place, then copied out.
 *
 * Remaining: behaviour for length other than 0x100 is whatever the stock
 * copy loop does with that stride; the butterfly stages ignore length.
 */
/* Local .text label radix2ifft_table. */
static const uint32_t radix2ifft_table[64] = {
	0x00007fff, 0xf9b87fd9, 0xf3747f62, 0xed387e9d,
	0xe7077d8a, 0xe0e67c2a, 0xdad87a7d, 0xd4e17885,
	0xcf047642, 0xc94673b6, 0xc3a970e3, 0xbe326dca,
	0xb8e36a6e, 0xb3c066d0, 0xaecc62f2, 0xaa0a5ed7,
	0xa57e5a82, 0xa12955f6, 0x9d0e5134, 0x99304c40,
	0x9592471d, 0x923641ce, 0x8f1d3c57, 0x8c4a36ba,
	0x89be30fc, 0x877b2b1f, 0x85832528, 0x83d61f1a,
	0x827618f9, 0x816312c8, 0x809e0c8c, 0x80270648,
	0x80000000, 0x8027f9b8, 0x809ef374, 0x8163ed38,
	0x8276e707, 0x83d6e0e6, 0x8583dad8, 0x877bd4e1,
	0x89becf04, 0x8c4ac946, 0x8f1dc3a9, 0x9236be32,
	0x9592b8e3, 0x9930b3c0, 0x9d0eaecc, 0xa129aa0a,
	0xa57ea57e, 0xaa0aa129, 0xaecc9d0e, 0xb3c09930,
	0xb8e39592, 0xbe329236, 0xc3a98f1d, 0xc9468c4a,
	0xcf0489be, 0xd4e1877b, 0xdad88583, 0xe0e683d6,
	0xe7078276, 0xed388163, 0xf374809e, 0xf9b88027
};
/* Local .text label ifft_table_arm9e. */
static const uint32_t ifft_table_arm9e[63] = {
	0x00007fff, 0x00007fff, 0x00007fff, 0xdad87a7d,
	0xf3747f62, 0xe7077d8a, 0xb8e36a6e, 0xe7077d8a,
	0xcf047642, 0x9d0e5134, 0xdad87a7d, 0xb8e36a6e,
	0x89be30fc, 0xcf047642, 0xa57e5a82, 0x809e0c8c,
	0xc3a970e3, 0x9592471d, 0x8276e707, 0xb8e36a6e,
	0x89be30fc, 0x8f1dc3a9, 0xaecc62f2, 0x827618f9,
	0xa57ea57e, 0xa57e5a82, 0x80000000, 0xc3a98f1d,
	0x9d0e5134, 0x8276e707, 0xe7078276, 0x9592471d,
	0x89becf04, 0x0c8c809e, 0x8f1d3c57, 0x9592b8e3,
	0x30fc89be, 0x89be30fc, 0xa57ea57e, 0x51349d0e,
	0x85832528, 0xb8e39592, 0x6a6eb8e3, 0x827618f9,
	0xcf0489be, 0x7a7ddad8, 0x809e0c8c, 0xe7078276,
	0x00007fff, 0x00007fff, 0x00007fff, 0x89be30fc,
	0xcf047642, 0xa57e5a82, 0xa57ea57e, 0xa57e5a82,
	0x80000000, 0x30fc89be, 0x89be30fc, 0xa57ea57e,
	0x00007fff, 0x00007fff, 0x00007fff
};

static void cmul_q15(int16_t xr, int16_t xi, uint32_t w, int round,
		     int16_t *yr, int16_t *yi)
{
	int16_t wr = (int16_t)w;
	int16_t wi = (int16_t)(w >> 16);
	int32_t re = (int32_t)xr * wr + (int32_t)xi * wi;
	int32_t im = (int32_t)xi * wr - (int32_t)xr * wi;

	if (round) {
		re += 0x4000;
		im += 0x4000;
	}
	*yr = (int16_t)(re >> 15);
	*yi = (int16_t)(im >> 15);
}

void ifftmixradix_16_arm9e(short *output, short *input, unsigned int length)
{
	int stride;
	int groups;
	int group;
	int but;
	int butterflies;
	int t;
	const uint32_t *tw;
	uint32_t ip;
	uint32_t half;
	uint32_t step;
	int carry;
	uintptr_t base;
	uintptr_t cursor;

	/* Radix-2 stage: pair samples 64 complex bins apart. */
	for (but = 0; but < 64; but++) {
		int16_t ar = input[2 * but];
		int16_t ai = input[2 * but + 1];
		int16_t br = input[2 * (but + 64)];
		int16_t bi = input[2 * (but + 64) + 1];
		int16_t sr = (int16_t)((int32_t)ar + br);
		int16_t si = (int16_t)((int32_t)ai + bi);
		int16_t dr = (int16_t)((int32_t)ar - br);
		int16_t di = (int16_t)((int32_t)ai - bi);

		input[2 * but] = sr;
		input[2 * but + 1] = si;
		cmul_q15(dr, di, radix2ifft_table[but], 1,
			 &input[2 * (but + 64)], &input[2 * (but + 64) + 1]);
	}

	tw = ifft_table_arm9e;
	stride = 16;
	groups = 2;
	while (stride > 0) {
		butterflies = stride;
		for (group = 0; group < groups; group++) {
			t = 0;
			for (but = 0; but < butterflies; but++) {
				int i0 = 2 * (group * 4 * stride + but);
				int i1 = i0 + 2 * stride;
				int i2 = i0 + 4 * stride;
				int i3 = i0 + 6 * stride;
				int16_t p0r = input[i0];
				int16_t p0i = input[i0 + 1];
				int16_t p1r = input[i1];
				int16_t p1i = input[i1 + 1];
				int16_t p2r = input[i2];
				int16_t p2i = input[i2 + 1];
				int16_t p3r = input[i3];
				int16_t p3i = input[i3 + 1];
				int32_t t0r = (int32_t)p0r + p2r;
				int32_t t0i = (int32_t)p0i + p2i;
				int32_t t1r = (int32_t)p0r - p2r;
				int32_t t1i = (int32_t)p0i - p2i;
				int32_t t2r = (int32_t)p1r + p3r;
				int32_t t2i = (int32_t)p1i + p3i;
				int32_t t3r = (int32_t)p1r - p3r;
				int32_t t3i = (int32_t)p1i - p3i;
				int16_t u0r = (int16_t)(t0r + t2r);
				int16_t u0i = (int16_t)(t0i + t2i);
				int16_t u2r = (int16_t)(t0r - t2r);
				int16_t u2i = (int16_t)(t0i - t2i);
				int16_t uar = (int16_t)(t1r + t3i);
				int16_t uai = (int16_t)(t1i - t3r);
				int16_t ubr = (int16_t)(t1r - t3i);
				int16_t ubi = (int16_t)(t1i + t3r);

				input[i0] = u0r;
				input[i0 + 1] = u0i;
				cmul_q15(u2r, u2i, tw[t + 2], 0,
					 &input[i1], &input[i1 + 1]);
				cmul_q15(ubr, ubi, tw[t + 1], 0,
					 &input[i2], &input[i2 + 1]);
				cmul_q15(uar, uai, tw[t + 0], 0,
					 &input[i3], &input[i3 + 1]);
				t += 3;
			}
		}
		tw += 3 * butterflies;
		stride >>= 2;
		groups <<= 2;
	}

	base = (uintptr_t)input;
	half = length >> 2;
	ip = 0;
	do {
		short *src0;
		short *src1;

		cursor = base + ((uintptr_t)ip << 2);
		carry = cursor < base;
		src0 = (short *)cursor;
		src1 = (short *)(cursor + length);
		output[0] = src0[0];
		output[1] = src0[1];
		output[2] = src1[0];
		output[3] = src1[1];
		output += 4;

		step = half - ip - 1u + (uint32_t)carry;
		if (step == 0)
			ip = 0;
		else
			ip = step ^ (0x7fffffffu >> __builtin_clz(step));
	} while (ip != 0);
}

