// SPDX-License-Identifier: MIT
/* libakaudiofilter/fftposthandle_f1.o: reconstructed from the machine code of Anyka's AK3918AV130
 * libakaudiofilter, which is published without its source.
 */
#include <stdint.h>

void fftposthandle_arm9e_f1(short *output, short *input, int length);

/*
 * Packed twiddles used by the ARM9E real-FFT post-step. Each word holds two
 * Q15 halves: low = cosine-like, high = sine-like, matching smulbb/smulbt.
 * The stock table lives in .text immediately after the function.
 */
static const uint32_t fft_table_arm9e[128] = {
	0x80010000, 0x800afcdc, 0x8027f9b7, 0x8059f696,
	0x809ef374, 0x80f6f054, 0x8163ed37, 0x81e2ea1e,
	0x8276e707, 0x831ce3f4, 0x83d6e0e6, 0x84a3dddc,
	0x8583dad8, 0x8676d7da, 0x877bd4e1, 0x8893d1ef,
	0x89becf04, 0x8afbcc21, 0x8c4ac946, 0x8daac673,
	0x8f1dc3a9, 0x90a1c0e9, 0x9236be32, 0x93dbbb85,
	0x9592b8e3, 0x9759b64c, 0x9930b3c0, 0x9b17b140,
	0x9d0eaecc, 0x9f13ac65, 0xa128aa0a, 0xa34ca7bd,
	0xa57da57d, 0xa7bda34c, 0xaa0aa128, 0xac659f13,
	0xaecc9d0e, 0xb1409b17, 0xb3c09930, 0xb64c9759,
	0xb8e39592, 0xbb8593db, 0xbe329236, 0xc0e990a1,
	0xc3a98f1d, 0xc6738daa, 0xc9468c4a, 0xcc218afb,
	0xcf0489be, 0xd1ef8893, 0xd4e1877b, 0xd7da8676,
	0xdad88583, 0xdddc84a3, 0xe0e683d6, 0xe3f4831c,
	0xe7078276, 0xea1e81e2, 0xed378163, 0xf05480f6,
	0xf374809e, 0xf6968059, 0xf9b78027, 0xfcdc800a,
	0x00008001, 0x0324800a, 0x06498027, 0x096a8059,
	0x0c8c809e, 0x0fac80f6, 0x12c98163, 0x15e281e2,
	0x18f98276, 0x1c0c831c, 0x1f1a83d6, 0x222484a3,
	0x25288583, 0x28268676, 0x2b1f877b, 0x2e118893,
	0x30fc89be, 0x33df8afb, 0x36ba8c4a, 0x398d8daa,
	0x3c578f1d, 0x3f1790a1, 0x41ce9236, 0x447b93db,
	0x471d9592, 0x49b49759, 0x4c409930, 0x4ec09b17,
	0x51349d0e, 0x539b9f13, 0x55f6a128, 0x5843a34c,
	0x5a83a57d, 0x5cb4a7bd, 0x5ed8aa0a, 0x60edac65,
	0x62f2aecc, 0x64e9b140, 0x66d0b3c0, 0x68a7b64c,
	0x6a6eb8e3, 0x6c25bb85, 0x6dcabe32, 0x6f5fc0e9,
	0x70e3c3a9, 0x7256c673, 0x73b6c946, 0x7505cc21,
	0x7642cf04, 0x776dd1ef, 0x7885d4e1, 0x798ad7da,
	0x7a7ddad8, 0x7b5ddddc, 0x7c2ae0e6, 0x7ce4e3f4,
	0x7d8ae707, 0x7e1eea1e, 0x7e9ded37, 0x7f0af054,
	0x7f62f374, 0x7fa7f696, 0x7fd9f9b7, 0x7ff6fcdc
};

/*
 * Real-FFT post-processing after a length-point complex FFT of packed real
 * samples. Output is the full complex spectrum of length+1 bins: DC at
 * [0] with imag 0, Nyquist at [2*length] with imag 0, and bin k at
 * [2*k] / [2*k+1].
 *
 * Remaining notes: the only known caller passes length 0x80. The loop is a
 * do-while from length/2 down to 1, matching the ARM; length must be >= 2
 * and length/2 must be inside the 128-entry table. Signed right shifts are
 * arithmetic, as on ARM.
 */
void fftposthandle_arm9e_f1(short *output, short *input, int length)
{
	int32_t dc_re;
	int32_t dc_im;
	int k;

	dc_re = ((int32_t)input[0] * 0x3fff + 0x4000) >> 15;
	dc_im = ((int32_t)input[1] * 0x3fff + 0x4000) >> 15;
	output[0] = (short)(dc_re + dc_im);
	output[1] = 0;
	output[2 * length] = (short)(dc_re - dc_im);
	output[2 * length + 1] = 0;

	k = length >> 1;
	do {
		int nk = length - k;
		int32_t re_k = input[2 * k];
		int32_t im_k = input[2 * k + 1];
		int32_t re_nk = input[2 * nk];
		int32_t im_nk = input[2 * nk + 1];
		int32_t diff_re = (re_k - re_nk) >> 1;
		int32_t sum_im = (im_k + im_nk + 1) >> 1;
		int32_t sum_re = (re_k + re_nk) << 13;
		int32_t diff_im = (im_k - im_nk) << 13;
		uint32_t twiddle = fft_table_arm9e[k];
		int16_t wr = (int16_t)twiddle;
		int16_t wi = (int16_t)(twiddle >> 16);
		int32_t tw_re;
		int32_t tw_im;
		int32_t out_k0;
		int32_t out_k1;
		int32_t out_nk0;
		int32_t out_nk1;

		/* smulbb/smulbt/smlabt: 16x16 products of the halved bins and twiddle. */
		tw_re = ((int32_t)(int16_t)diff_re * wr - (int32_t)(int16_t)sum_im * wi) >> 1;
		tw_im = ((int32_t)(int16_t)sum_im * wr + (int32_t)(int16_t)diff_re * wi) >> 1;

		out_k0 = (sum_re + tw_re + 0x4000) >> 15;
		out_k1 = (diff_im + tw_im + 0x4000) >> 15;
		out_nk0 = (sum_re - tw_re + 0x4000) >> 15;
		out_nk1 = (tw_im - diff_im + 0x4000) >> 15;

		output[2 * k] = (short)out_k0;
		output[2 * k + 1] = (short)out_k1;
		output[2 * nk] = (short)out_nk0;
		output[2 * nk + 1] = (short)out_nk1;

		k--;
	} while (k != 0);
}

