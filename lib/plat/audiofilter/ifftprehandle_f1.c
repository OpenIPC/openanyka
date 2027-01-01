// SPDX-License-Identifier: MIT
/* libakaudiofilter/ifftprehandle_f1.o: reconstructed from the machine code of Anyka's AK3918AV130
 * libakaudiofilter, which is published without its source.
 */
#include <stdint.h>

void ifftprehandle_arm9e_f1(short *output, short *input, int length);

/*
 * Interleaved complex layout used by this helper:
 *   input[0] = DC real, input[2*length] = Nyquist real,
 *   bin k at input[2*k] (real) and input[2*k+1] (imag).
 * Output is interleaved complex: output[2*k], output[2*k+1].
 * Each table word is Q15 (imag << 16) | (real & 0xffff).
 * ARM SMULBB/SMULBT use only the low 16 bits of the even/odd sums.
 * The only known caller passes length 0x80; the table has 128 entries.
 * The stock loop is a do-while, so length < 2 is as unsafe as the original.
 * Stock also computes input+2*length+1 in lr and never uses that address.
 */
/* Local .text label fft_table_arm9e in ifftprehandle_f1.o. */
static const uint32_t fft_table_arm9e[128] = {
	0x7fff0000, 0x7ff6fcdc, 0x7fd9f9b7, 0x7fa7f696,
	0x7f62f374, 0x7f0af054, 0x7e9ded37, 0x7e1eea1e,
	0x7d8ae707, 0x7ce4e3f4, 0x7c2ae0e6, 0x7b5ddddc,
	0x7a7ddad8, 0x798ad7da, 0x7885d4e1, 0x776dd1ef,
	0x7642cf04, 0x7505cc21, 0x73b6c946, 0x7256c673,
	0x70e3c3a9, 0x6f5fc0e9, 0x6dcabe32, 0x6c25bb85,
	0x6a6eb8e3, 0x68a7b64c, 0x66d0b3c0, 0x64e9b140,
	0x62f2aecc, 0x60edac65, 0x5ed8aa0a, 0x5cb4a7bd,
	0x5a83a57d, 0x5843a34c, 0x55f6a128, 0x539b9f13,
	0x51349d0e, 0x4ec09b17, 0x4c409930, 0x49b49759,
	0x471d9592, 0x447b93db, 0x41ce9236, 0x3f1790a1,
	0x3c578f1d, 0x398d8daa, 0x36ba8c4a, 0x33df8afb,
	0x30fc89be, 0x2e118893, 0x2b1f877b, 0x28268676,
	0x25288583, 0x222484a3, 0x1f1a83d6, 0x1c0c831c,
	0x18f98276, 0x15e281e2, 0x12c98163, 0x0fac80f6,
	0x0c8c809e, 0x096a8059, 0x06498027, 0x0324800a,
	0x00008001, 0xfcdc800a, 0xf9b78027, 0xf6968059,
	0xf374809e, 0xf05480f6, 0xed378163, 0xea1e81e2,
	0xe7078276, 0xe3f4831c, 0xe0e683d6, 0xdddc84a3,
	0xdad88583, 0xd7da8676, 0xd4e1877b, 0xd1ef8893,
	0xcf0489be, 0xcc218afb, 0xc9468c4a, 0xc6738daa,
	0xc3a98f1d, 0xc0e990a1, 0xbe329236, 0xbb8593db,
	0xb8e39592, 0xb64c9759, 0xb3c09930, 0xb1409b17,
	0xaecc9d0e, 0xac659f13, 0xaa0aa128, 0xa7bda34c,
	0xa57da57d, 0xa34ca7bd, 0xa128aa0a, 0x9f13ac65,
	0x9d0eaecc, 0x9b17b140, 0x9930b3c0, 0x9759b64c,
	0x9592b8e3, 0x93dbbb85, 0x9236be32, 0x90a1c0e9,
	0x8f1dc3a9, 0x8daac673, 0x8c4ac946, 0x8afbcc21,
	0x89becf04, 0x8893d1ef, 0x877bd4e1, 0x8676d7da,
	0x8583dad8, 0x84a3dddc, 0x83d6e0e6, 0x831ce3f4,
	0x8276e707, 0x81e2ea1e, 0x8163ed37, 0x80f6f054,
	0x809ef374, 0x8059f696, 0x8027f9b7, 0x800afcdc
};

void ifftprehandle_arm9e_f1(short *output, short *input, int length)
{
	int k;
	int nmk;
	int32_t dc;
	int32_t nyquist;
	int32_t a_re;
	int32_t a_im;
	int32_t b_re;
	int32_t b_im;
	int32_t sum_re;
	int32_t diff_im;
	int32_t sum_im;
	int32_t diff_re;
	int32_t t_re;
	int32_t t_im;
	uint32_t twiddle;
	int16_t tw_re;
	int16_t tw_im;

	dc = input[0];
	nyquist = input[length * 2];
	output[0] = (short)(dc + nyquist);
	output[1] = (short)(dc - nyquist);

	k = length >> 1;
	do {
		nmk = length - k;
		a_re = input[k * 2];
		a_im = input[k * 2 + 1];
		b_re = input[nmk * 2];
		b_im = input[nmk * 2 + 1];
		sum_re = a_re + b_re;
		diff_im = a_im - b_im;
		sum_im = a_im + b_im;
		diff_re = a_re - b_re;
		twiddle = fft_table_arm9e[k];
		tw_re = (int16_t)twiddle;
		tw_im = (int16_t)(twiddle >> 16);
		t_re = (int32_t)(int16_t)diff_re * tw_re
			- (int32_t)(int16_t)sum_im * tw_im;
		t_im = (int32_t)(int16_t)diff_re * tw_im
			+ (int32_t)(int16_t)sum_im * tw_re;
		t_re = (t_re + 0x4000) >> 15;
		t_im = (t_im + 0x4000) >> 15;
		output[k * 2] = (short)(sum_re + t_re);
		output[k * 2 + 1] = (short)(diff_im + t_im);
		output[nmk * 2] = (short)(sum_re - t_re);
		output[nmk * 2 + 1] = (short)(t_im - diff_im);
		k--;
	} while (k != 0);
}

