// SPDX-License-Identifier: MIT
/* libakaudiofilter/mixradixfft.o: reconstructed from the machine code of Anyka's AK3918AV130
 * libakaudiofilter, which is published without its source.
 */
#include <stdint.h>

static int32_t add32(int32_t a, int32_t b);
static int32_t sub32(int32_t a, int32_t b);
static int32_t lsl1(int32_t x);
static uint32_t load_cpx(const short *p);
static void store_cpx(short *p, int32_t re, int32_t im);
static void cmul_conj(uint32_t sample, uint32_t tw, int32_t *re, int32_t *im);
static unsigned bitrev_next(unsigned ip, unsigned quarter, unsigned carry);
void mixradixfft_16_arm9e(short *output, short *input, unsigned int length);

/*
 * 16-bit mixed-radix forward FFT used by the ARM9E audio path.
 * Callers pass length 0x80 (128 packed complex samples). Each stage
 * scales: first radix-4 by 1/4, later radix-4 by 1/4, final radix-2
 * by 1/2. Twiddle words pack Q15 as (imag << 16) | real; the kernel
 * multiplies by the conjugate, matching the stored +sin tables.
 * Later radix-4 butterflies pair memory legs 0,2,1,3. Signed right
 * shifts are arithmetic. 32-bit add/sub/shift wrap as on ARM.
 *
 * Remaining: length other than 0x80 follows the same loops; the
 * radix-2 table holds 64 entries, which is exactly length/2 for 0x80.
 */
/* Local .text label fft_table_arm9e. */
static const uint32_t fft_table_arm9e[252] = {
	0x00007fff, 0x00007fff, 0x00007fff, 0x764230fc,
	0x30fc7642, 0x5a825a82, 0x5a82a57e, 0x5a825a82,
	0x7fff0000, 0xcf0489be, 0x764230fc, 0x5a82a57e,
	0x00007fff, 0x00007fff, 0x00007fff, 0x25287a7d,
	0x0c8c7f62, 0x18f97d8a, 0x471d6a6e, 0x18f97d8a,
	0x30fc7642, 0x62f25134, 0x25287a7d, 0x471d6a6e,
	0x764230fc, 0x30fc7642, 0x5a825a82, 0x7f620c8c,
	0x3c5770e3, 0x6a6e471d, 0x7d8ae707, 0x471d6a6e,
	0x764230fc, 0x70e3c3a9, 0x513462f2, 0x7d8a18f9,
	0x5a82a57e, 0x5a825a82, 0x7fff0000, 0x3c578f1d,
	0x62f25134, 0x7d8ae707, 0x18f98276, 0x6a6e471d,
	0x7642cf04, 0xf374809e, 0x70e33c57, 0x6a6eb8e3,
	0xcf0489be, 0x764230fc, 0x5a82a57e, 0xaecc9d0e,
	0x7a7d2528, 0x471d9592, 0x9592b8e3, 0x7d8a18f9,
	0x30fc89be, 0x8583dad8, 0x7f620c8c, 0x18f98276,
	0x00007fff, 0x00007fff, 0x00007fff, 0x096b7fa7,
	0x03247ff6, 0x06487fd9, 0x12c87e9d, 0x06487fd9,
	0x0c8c7f62, 0x1c0c7ce4, 0x096b7fa7, 0x12c87e9d,
	0x25287a7d, 0x0c8c7f62, 0x18f97d8a, 0x2e11776c,
	0x0fab7f0a, 0x1f1a7c2a, 0x36ba73b6, 0x12c87e9d,
	0x25287a7d, 0x3f176f5f, 0x15e27e1e, 0x2b1f7885,
	0x471d6a6e, 0x18f97d8a, 0x30fc7642, 0x4ec064e9,
	0x1c0c7ce4, 0x36ba73b6, 0x55f65ed7, 0x1f1a7c2a,
	0x3c5770e3, 0x5cb45843, 0x22247b5d, 0x41ce6dca,
	0x62f25134, 0x25287a7d, 0x471d6a6e, 0x68a749b4,
	0x2827798a, 0x4c4066d0, 0x6dca41ce, 0x2b1f7885,
	0x513462f2, 0x7255398d, 0x2e11776c, 0x55f65ed7,
	0x764230fc, 0x30fc7642, 0x5a825a82, 0x798a2827,
	0x33df7505, 0x5ed755f6, 0x7c2a1f1a, 0x36ba73b6,
	0x62f25134, 0x7e1e15e2, 0x398d7255, 0x66d04c40,
	0x7f620c8c, 0x3c5770e3, 0x6a6e471d, 0x7ff60324,
	0x3f176f5f, 0x6dca41ce, 0x7fd9f9b8, 0x41ce6dca,
	0x70e33c57, 0x7f0af055, 0x447b6c24, 0x73b636ba,
	0x7d8ae707, 0x471d6a6e, 0x764230fc, 0x7b5ddddc,
	0x49b468a7, 0x78852b1f, 0x7885d4e1, 0x4c4066d0,
	0x7a7d2528, 0x7505cc21, 0x4ec064e9, 0x7c2a1f1a,
	0x70e3c3a9, 0x513462f2, 0x7d8a18f9, 0x6c24bb85,
	0x539b60ec, 0x7e9d12c8, 0x66d0b3c0, 0x55f65ed7,
	0x7f620c8c, 0x60ecac65, 0x58435cb4, 0x7fd90648,
	0x5a82a57e, 0x5a825a82, 0x7fff0000, 0x539b9f14,
	0x5cb45843, 0x7fd9f9b8, 0x4c409930, 0x5ed755f6,
	0x7f62f374, 0x447b93dc, 0x60ec539b, 0x7e9ded38,
	0x3c578f1d, 0x62f25134, 0x7d8ae707, 0x33df8afb,
	0x64e94ec0, 0x7c2ae0e6, 0x2b1f877b, 0x66d04c40,
	0x7a7ddad8, 0x222484a3, 0x68a749b4, 0x7885d4e1,
	0x18f98276, 0x6a6e471d, 0x7642cf04, 0x0fab80f6,
	0x6c24447b, 0x73b6c946, 0x06488027, 0x6dca41ce,
	0x70e3c3a9, 0xfcdc800a, 0x6f5f3f17, 0x6dcabe32,
	0xf374809e, 0x70e33c57, 0x6a6eb8e3, 0xea1e81e2,
	0x7255398d, 0x66d0b3c0, 0xe0e683d6, 0x73b636ba,
	0x62f2aecc, 0xd7d98676, 0x750533df, 0x5ed7aa0a,
	0xcf0489be, 0x764230fc, 0x5a82a57e, 0xc6738dab,
	0x776c2e11, 0x55f6a129, 0xbe329236, 0x78852b1f,
	0x51349d0e, 0xb64c9759, 0x798a2827, 0x4c409930,
	0xaecc9d0e, 0x7a7d2528, 0x471d9592, 0xa7bda34c,
	0x7b5d2224, 0x41ce9236, 0xa129aa0a, 0x7c2a1f1a,
	0x3c578f1d, 0x9b17b140, 0x7ce41c0c, 0x36ba8c4a,
	0x9592b8e3, 0x7d8a18f9, 0x30fc89be, 0x90a1c0e9,
	0x7e1e15e2, 0x2b1f877b, 0x8c4ac946, 0x7e9d12c8,
	0x25288583, 0x8894d1ef, 0x7f0a0fab, 0x1f1a83d6,
	0x8583dad8, 0x7f620c8c, 0x18f98276, 0x831ce3f4,
	0x7fa7096b, 0x12c88163, 0x8163ed38, 0x7fd90648,
	0x0c8c809e, 0x8059f695, 0x7ff60324, 0x06488027
};
/* Local .text label radix2fft_table. */
static const uint32_t radix2fft_table[64] = {
	0x00007fff, 0x06487fd9, 0x0c8c7f62, 0x12c87e9d,
	0x18f97d8a, 0x1f1a7c2a, 0x25287a7d, 0x2b1f7885,
	0x30fc7642, 0x36ba73b6, 0x3c5770e3, 0x41ce6dca,
	0x471d6a6e, 0x4c4066d0, 0x513462f2, 0x55f65ed7,
	0x5a825a82, 0x5ed755f6, 0x62f25134, 0x66d04c40,
	0x6a6e471d, 0x6dca41ce, 0x70e33c57, 0x73b636ba,
	0x764230fc, 0x78852b1f, 0x7a7d2528, 0x7c2a1f1a,
	0x7d8a18f9, 0x7e9d12c8, 0x7f620c8c, 0x7fd90648,
	0x7fff0000, 0x7fd9f9b8, 0x7f62f374, 0x7e9ded38,
	0x7d8ae707, 0x7c2ae0e6, 0x7a7ddad8, 0x7885d4e1,
	0x7642cf04, 0x73b6c946, 0x70e3c3a9, 0x6dcabe32,
	0x6a6eb8e3, 0x66d0b3c0, 0x62f2aecc, 0x5ed7aa0a,
	0x5a82a57e, 0x55f6a129, 0x51349d0e, 0x4c409930,
	0x471d9592, 0x41ce9236, 0x3c578f1d, 0x36ba8c4a,
	0x30fc89be, 0x2b1f877b, 0x25288583, 0x1f1a83d6,
	0x18f98276, 0x12c88163, 0x0c8c809e, 0x06488027
};

static int32_t add32(int32_t a, int32_t b)
{
	return (int32_t)((uint32_t)a + (uint32_t)b);
}

static int32_t sub32(int32_t a, int32_t b)
{
	return (int32_t)((uint32_t)a - (uint32_t)b);
}

static int32_t lsl1(int32_t x)
{
	return (int32_t)((uint32_t)x << 1);
}

static uint32_t load_cpx(const short *p)
{
	return (uint16_t)p[0] | ((uint32_t)(uint16_t)p[1] << 16);
}

static void store_cpx(short *p, int32_t re, int32_t im)
{
	p[0] = (short)re;
	p[1] = (short)im;
}

/* Conjugate Q15 multiply: SMULBB/SMULBT/SMULTB/SMLATT then subtract. */
static void cmul_conj(uint32_t sample, uint32_t tw, int32_t *re, int32_t *im)
{
	int16_t xr = (int16_t)sample;
	int16_t xi = (int16_t)(sample >> 16);
	int16_t wr = (int16_t)tw;
	int16_t wi = (int16_t)(tw >> 16);

	*re = add32((int32_t)xr * wr, (int32_t)xi * wi);
	*im = sub32((int32_t)xi * wr, (int32_t)xr * wi);
}

static unsigned bitrev_next(unsigned ip, unsigned quarter, unsigned carry)
{
	unsigned step = quarter - ip - 1u + carry;
	unsigned shift;

	if (step == 0)
		return 0;
	shift = (unsigned)__builtin_clz(step);
	return step ^ (0x7fffffffu >> shift);
}

void mixradixfft_16_arm9e(short *output, short *input, unsigned int length)
{
	unsigned ip;
	unsigned stride;
	unsigned groups_left;
	unsigned packed;
	const uint32_t *tw;
	short *buf;
	short *p;
	short *out;
	uintptr_t cursor;
	unsigned carry;

	ip = 0;
	out = output;
	do {
		int32_t x0r, x0i, x1r, x1i, x2r, x2i, x3r, x3i;
		int32_t t2r, t2i, t3r, t3i;
		int32_t y0r, y0i, y1r, y1i, y2r, y2i, y3r, y3i;

		cursor = (uintptr_t)input + ((uintptr_t)ip << 2);
		carry = cursor < (uintptr_t)input;
		p = (short *)cursor;
		x0i = p[1];
		x0r = p[0];
		p = (short *)((char *)p + length);
		x1i = p[1];
		x1r = p[0];
		p = (short *)((char *)p + length);
		x2i = p[1];
		x2r = p[0];
		p = (short *)((char *)p + length);
		x3i = p[1];
		x3r = p[0];

		t2r = add32(x1r, x3r);
		t2i = add32(x1i, x3i);
		t3r = sub32(t2r, lsl1(x3r));
		t3i = sub32(t2i, lsl1(x3i));

		y0r = x0r >> 2;
		y0i = x0i >> 2;
		y0r = add32(y0r, x2r >> 2);
		y0i = add32(y0i, x2i >> 2);
		y1r = sub32(y0r, x2r >> 1);
		y1i = sub32(y0i, x2i >> 1);
		y0r = add32(y0r, t2r >> 2);
		y0i = add32(y0i, t2i >> 2);
		y2r = sub32(y0r, t2r >> 1);
		y2i = sub32(y0i, t2i >> 1);
		y1r = add32(y1r, t3i >> 2);
		y1i = sub32(y1i, t3r >> 2);
		y3r = sub32(y1r, t3i >> 1);
		y3i = add32(y1i, t3r >> 1);

		store_cpx(out, y0r, y0i);
		store_cpx(out + 2, y1r, y1i);
		store_cpx(out + 4, y2r, y2i);
		store_cpx(out + 6, y3r, y3i);
		out += 8;

		ip = bitrev_next(ip, length >> 2, carry);
	} while (ip != 0);

	groups_left = length >> 4;
	if (groups_left == 0)
		return;

	buf = output;
	stride = 16;
	tw = fft_table_arm9e;
	while (groups_left != 0) {
		unsigned saved_groups = groups_left;
		short *saved_buf = buf;

		p = (short *)((char *)buf + 3 * stride);
		packed = groups_left - 0x10000u;
		for (;;) {
			packed += stride << 14;
			for (;;) {
				uint32_t s3, s2, s1;
				uint32_t w3, w2, w1;
				int32_t x0r, x0i, x1r, x1i, x2r, x2i, x3r, x3i;
				int32_t t2r, t2i, t3r, t3i;
				int32_t y0r, y0i, y1r, y1i, y2r, y2i, y3r, y3i;

				s3 = load_cpx(p);
				p = (short *)((char *)p - stride);
				w3 = *tw++;
				s2 = load_cpx(p);
				p = (short *)((char *)p - stride);
				w2 = *tw++;
				s1 = load_cpx(p);
				p = (short *)((char *)p - stride);
				w1 = *tw++;
				x0i = p[1];
				x0r = p[0];

				cmul_conj(s3, w3, &x3r, &x3i);
				cmul_conj(s2, w2, &x1r, &x1i);
				cmul_conj(s1, w1, &x2r, &x2i);

				t2r = add32(x1r, x3r);
				t2i = add32(x1i, x3i);
				t3r = sub32(t2r, lsl1(x3r));
				t3i = sub32(t2i, lsl1(x3i));

				y0r = x0r >> 2;
				y0i = x0i >> 2;
				y0r = add32(y0r, x2r >> 17);
				y0i = add32(y0i, x2i >> 17);
				y1r = sub32(y0r, x2r >> 16);
				y1i = sub32(y0i, x2i >> 16);
				y0r = add32(y0r, t2r >> 17);
				y0i = add32(y0i, t2i >> 17);
				y2r = sub32(y0r, t2r >> 16);
				y2i = sub32(y0i, t2i >> 16);
				y1r = add32(y1r, t3i >> 17);
				y1i = sub32(y1i, t3r >> 17);
				y3r = sub32(y1r, t3i >> 16);
				y3i = add32(y1i, t3r >> 16);

				store_cpx(p, y0r, y0i);
				p = (short *)((char *)p + stride);
				store_cpx(p, y1r, y1i);
				p = (short *)((char *)p + stride);
				store_cpx(p, y2r, y2i);
				p = (short *)((char *)p + stride);
				store_cpx(p, y3r, y3i);
				p = (short *)((char *)p + 4);

				packed -= 0x10000u;
				if ((int32_t)packed < 0)
					break;
			}
			p = (short *)((char *)p + 3 * stride);
			packed -= 1u;
			if ((packed << 16) != 0) {
				tw -= (3 * stride) / 4;
				continue;
			}
			break;
		}
		buf = saved_buf;
		groups_left = saved_groups;
		stride <<= 2;
		groups_left >>= 2;
	}

	stride >>= 1;
	{
		unsigned half = stride << 1;
		unsigned nbut = stride >> 1;
		unsigned i;

		tw = radix2fft_table;
		p = (short *)((char *)buf + half);
		for (i = 0; i < nbut; i++) {
			uint32_t sb, w;
			int32_t ar, ai, br, bi;
			int32_t y0r, y0i, y1r, y1i;

			sb = load_cpx(p);
			p = (short *)((char *)p - half);
			w = *tw++;
			ai = p[1];
			ar = p[0];
			cmul_conj(sb, w, &br, &bi);
			y0r = ar >> 1;
			y0i = ai >> 1;
			y0r = add32(y0r, br >> 16);
			y0i = add32(y0i, bi >> 16);
			y1r = sub32(y0r, br >> 15);
			y1i = sub32(y0i, bi >> 15);
			store_cpx(p, y0r, y0i);
			p = (short *)((char *)p + half);
			store_cpx(p, y1r, y1i);
			p = (short *)((char *)p + 4);
		}
	}
}

