// SPDX-License-Identifier: MIT AND BSD-3-Clause
/* libakaudiofilter/preprocess.c: reconstructed from the machine code of Anyka's AK3918AV130
 * libakaudiofilter, which is published without its source.
 */

/* Follows SpeexDSP's preprocess.c, whose notice is:
 */
/* Copyright (C) 2003 Epic Games (written by Jean-Marc Valin)
   Copyright (C) 2004-2006 Epic Games

   File: preprocess.c
   Preprocessor with denoising based on the algorithm by Ephraim and Malah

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
   Recommended papers:

   Y. Ephraim and D. Malah, "Speech enhancement using minimum mean-square error
   short-time spectral amplitude estimator". IEEE Transactions on Acoustics,
   Speech and Signal Processing, vol. ASSP-32, no. 6, pp. 1109-1121, 1984.

   Y. Ephraim and D. Malah, "Speech enhancement using minimum mean-square error
   log-spectral amplitude estimator". IEEE Transactions on Acoustics, Speech and
   Signal Processing, vol. ASSP-33, no. 2, pp. 443-445, 1985.

   I. Cohen and B. Berdugo, "Speech enhancement for non-stationary noise environments".
   Signal Processing, vol. 81, no. 2, pp. 2403-2418, 2001.

   Stefan Gustafsson, Rainer Martin, Peter Jax, and Peter Vary. "A psychoacoustic
   approach to combined acoustic echo cancellation and noise reduction". IEEE
   Transactions on Speech and Audio Processing, 2002.

   J.-M. Valin, J. Rouat, and F. Michaud, "Microphone array post-filter for separation
   of simultaneous non-stationary sources". In Proceedings IEEE International
   Conference on Acoustics, Speech, and Signal Processing, 2004.
*/
#include <stdint.h>
#include <string.h>

struct sd_entry_fft {
	void *(*init)(int32_t size);
	void (*destroy)(void *handle);
	void (*fft)(void *handle, int16_t *in, int16_t *out);
	void (*ifft)(void *handle, int16_t *in, int16_t *out);
};

static void *speex_alloc(int size);
static int16_t analysis_abs16(int16_t x);
static int analysis_ilog2(int32_t x);
static void preprocess_analysis(void *st, int16_t *x);
static int32_t mult16_32_q15(int16_t a, int32_t b);
static int32_t min32(int32_t a, int32_t b);
static void update_noise_prob(void *st);
static void speex_compute_agc(void *st, int32_t Pframe);
static void *sd_alloc(int size);
static int16_t sdiv32_16(int32_t dividend, int16_t divisor);
void *aec_preprocess_state_init(int frame_size, int sampling_rate);
void aec_preprocess_state_destroy(void *st);
static int16_t run_sat16(int32_t x);
static int16_t run_div32_16(int32_t num, int32_t den);
static int32_t run_div32_32(int32_t num, int32_t den);
static int16_t run_pdiv32_16(int32_t num, int32_t den);
static int16_t run_div32_16_q8(int32_t a, int32_t b);
static int16_t run_div32_16_q15(int32_t a, int32_t b);
static int32_t run_mult16_32_q15(int16_t a, int32_t b);
static int32_t run_mult16_32_p15(int16_t a, int32_t b);
static int16_t run_suppress_exp236(uint32_t x);
static int16_t run_suppress_exp472(int32_t x);
static int16_t run_mult16_16_q15(int16_t a, int16_t b);
static int16_t run_mult16_16_p15(int16_t a, int16_t b);
static int32_t run_max32(int32_t a, int32_t b);
static int16_t run_max16(int16_t a, int16_t b);
static int16_t run_min16(int16_t a, int16_t b);
static int32_t run_min32(int32_t a, int32_t b);
static int16_t run_qcurve(int16_t x);
static int32_t run_hypergeom_gain(int32_t xx);
static int16_t run_exp_shift1_sat(int16_t x);
static int16_t run_gain_floor_div(int32_t num, int32_t den);
int aec_preprocess_run(void *st, int16_t *x);
int speex_preprocess(void *st, int16_t *x);
int aec_get_agc_frame_context(void *state);
static int32_t estimate_mult16_32_q15(int16_t a, int32_t b);
static int16_t estimate_mult16_16_q15(int16_t a, int16_t b);
void speex_preprocess_estimate_update(void *st, int16_t *x);
static int16_t preprocess_div32_16(int32_t num, int16_t den);
static int32_t preprocess_neg_abs(int32_t x);
int aec_preprocess_ctl(void *state, int request, void *ptr);

extern struct sd_entry_fft c_sd_ak_fft_asm;
extern uintptr_t **g_sdlib_cb_V2_2;
extern struct sd_entry_fft *g_sd_nr_fft;
extern void filterbank_compute_bank32(void *bank, int32_t *ps, int32_t *mel);
extern uint32_t sdfilter_global_zone_mask;
extern int16_t spx_sqrt(int32_t x);
extern int echo_powNeg02_32_se(uint32_t x);
static const uint32_t loudnessWeightData[];
extern void *filterbank_new(int banks, int sampling_rate, int len, int type);
extern int16_t spx_cos_norm(int32_t x);
extern uint32_t udiv_32by32_arm9e(uint32_t divisor, uint32_t dividend);
extern void filterbank_destroy(void *bank);
extern void sdbuf_destroy__1_2(int *buf, void **cb);
static const int16_t table_7942[21];
static const int16_t agc_fadein_window128[128];
extern int32_t g_agc_far_thresh_present;
extern int32_t g_agc_far_thresh_strong;
extern void filter_dc_notch16(const int16_t *in, int16_t radius, int16_t *out,
			      int len, int32_t *mem);
extern void filterbank_compute_psd16(void *bank, int16_t *mel, int16_t *ps);
static void preprocess_analysis(void *st, int16_t *x);
static void update_noise_prob(void *st);
static void speex_compute_agc(void *st, int32_t Pframe);
extern int32_t mdf_inner_prod(const int16_t *x, const int16_t *y, int len);
extern int32_t spx_exp(int16_t x);
extern void echo_core_dump_internal(uint32_t item_id, int32_t size,
				    const void *data, void *echo);
extern int sdbuf_fill__1_2(int *buf, void *src, int len, int flag);
extern int sdbuf_fill_zeros__1_2(int *buf, int len, int flag);
extern int sdbuf_read__1_2(int *buf, void *dst, int len, int flag);
extern int sdbuf_clear__1_2(int *buf);
extern int aec_preprocess_run(void *st, int16_t *x);
extern int16_t agc_lookahead_time;
extern int16_t agc_far_fadeout_time;
static void *speex_alloc(int size);
extern void *get_filter_type_logInfo(int type);
extern int __aeabi_idiv(int numerator, int denominator);
extern int sdbuf_init__1_2(int *buf, int size, void **cb);

/* SDK preprocess.o: data, in the stock object's order */
static const uint32_t loudnessWeightData[128] = {
	263426874, 262450069, 261481645, 260522367, 259573039, 258634551, 257707917, 256794276,
	255894762, 255010677, 254143532, 253294921, 252466469, 251660099, 250877900, 250122036,
	249394923, 248699185, 248037653, 247413409, 246829743, 246290199, 245798705, 245359359,
	244976605, 244655193, 244400356, 244217518, 244112551, 244091794, 244161967, 244330235,
	244604215, 244992126, 245502634, 246144962, 246928955, 247864982, 248964184, 250238248,
	251699668, 253361657, 255238108, 257343914, 259694632, 262306852, 265198007, 268386574,
	271891980, 275734772, 279936526, 284519983, 289509097, 294928947, 300805883, 307167428,
	314042475, 321461139, 329454797, 338055963, 347298572, 357217580, 367849013, 379229996,
	391398504, 404393304, 418253695, 433019456, 448730467, 465426594, 483147355, 501931554,
	521816923, 542839666, 565034405, 588432861, 613064642, 638955284, 666126996, 694596915,
	724377399, 755475195, 787890550, 821616742, 856639778, 892937457, 930478909, 969223965,
	1009123074, 1050116934, 1092135246, 1135097645, 1178912937, 1223478905, 1268682769, 1314400981,
	1360499880, 1406835662, 1453255242, 1499596623, 1545689773, 1591357846, 1636417857, 1680681891,
	1723958416, 1766053453, 1806772296, 1845920842, 1883307461, 1918743474, 1952046292, 1983040194,
	2011557822, 2037441643, 2060546156, 2080738551, 2097900313, 2111928242, 2122735395, 2130252433,
	2134427840, 2135228797, 2132641159, 2126670070, 2117339429, 2104692501, 2088790612, 2069712997
};
static const int16_t agc_fadein_window128[128] = {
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
	32453, 32527, 32591, 32645, 32689, 32724, 32748, 32763
};
static const int16_t table_7942[21] = {
	6730, 8357, 9868, 11267, 12563, 13770, 14898, 15959,
	16961, 17911, 18816, 19682, 20512, 21311, 22082, 22827,
	23549, 24250, 24931, 25594, 26241
};
struct sd_entry_fft *g_sd_nr_fft = &c_sd_ak_fft_asm;
int32_t g_agc_far_thresh_strong = 800000;
int32_t g_agc_far_thresh_present = 1000;
int16_t agc_far_fadeout_time;
int16_t agc_lookahead_time;

static void *speex_alloc(int size)
{
	void *(*Malloc)(uint32_t) = (void *(*)(uint32_t))((uintptr_t *)g_sdlib_cb_V2_2)[0];
	void *ptr;

	ptr = Malloc((uint32_t)size);
	memset(ptr, 0, size);
	return ptr;
}

/*
 * Anyka differences from upstream preprocess_analysis:
 * - overlap copies use memcpy rather than sample loops
 * - FFT is g_sd_nr_fft->fft, not spx_fft
 * - frame_shift is 13-ilog2(max), with ilog2(0) taken as -1 via CLZ
 * - ABS16(-32768) saturates to 32767
 * Remaining: none of the control flow is in doubt against the ARM.
 */
static int16_t analysis_abs16(int16_t x)
{
	int32_t a = x;

	if (a < 0)
		a = -a;
	if (a > 32767)
		a = 32767;
	return (int16_t)a;
}

static int analysis_ilog2(int32_t x)
{
	if (x == 0)
		return -1;
	return 31 - __builtin_clz((uint32_t)x);
}

static void preprocess_analysis(void *st, int16_t *x)
{
	int frame_size;
	int n;
	int n2;
	int n3;
	int n4;
	int i;
	int shift;
	int16_t *frame;
	int16_t *ft;
	int16_t *window;
	int16_t *inbuf;
	int32_t *ps;
	int16_t max_val;
	int16_t sample;

	frame_size = *(int32_t *)st;
	n = *(int32_t *)((char *)st + 4);
	n2 = n << 1;
	n3 = n2 - frame_size;
	n4 = frame_size - n3;
	frame = *(int16_t **)((char *)st + 0x48);
	inbuf = *(int16_t **)((char *)st + 0x98);
	ps = *(int32_t **)((char *)st + 0x50);

	memcpy(frame, inbuf, (size_t)n3 << 1);
	memcpy(frame + n3, x, (size_t)frame_size << 1);
	memcpy(inbuf, x + n4, (size_t)n3 << 1);

	if (n2 > 0) {
		window = *(int16_t **)((char *)st + 0x5c);
		for (i = 0; i < n2; i++)
			frame[i] = (int16_t)(((int32_t)window[i] * (int32_t)frame[i]) >> 15);

		max_val = 0;
		for (i = 0; i < n2; i++) {
			sample = analysis_abs16(frame[i]);
			if (sample >= max_val)
				max_val = sample;
		}
		shift = 13 - analysis_ilog2(max_val);
		*(int32_t *)((char *)st + 0x128) = shift;
		if (shift > 0) {
			for (i = 0; i < n2; i++)
				frame[i] = (int16_t)((int32_t)frame[i] << shift);
		} else if (shift < 0) {
			shift = -shift;
			for (i = 0; i < n2; i++)
				frame[i] = (int16_t)(((int32_t)frame[i] + (1 << (shift - 1))) >> shift);
			shift = -shift;
		}
	} else {
		shift = 13 - analysis_ilog2(0);
		*(int32_t *)((char *)st + 0x128) = shift;
		frame = *(int16_t **)((char *)st + 0x48);
	}

	ft = *(int16_t **)((char *)st + 0x4c);
	g_sd_nr_fft->fft(*(void **)((char *)st + 0x124), frame, ft);

	ps[0] = (int32_t)ft[0] * (int32_t)ft[0];
	for (i = 1; i < n; i++)
		ps[i] = (int32_t)ft[2 * i - 1] * (int32_t)ft[2 * i - 1] +
			(int32_t)ft[2 * i] * (int32_t)ft[2 * i];

	shift = *(int32_t *)((char *)st + 0x128);
	if (shift > 0) {
		int pshift = shift << 1;

		for (i = 0; i < n; i++)
			ps[i] = (ps[i] + (1 << (pshift - 1))) >> pshift;
	} else if (shift < 0) {
		int pshift = (-shift) << 1;

		for (i = 0; i < n; i++)
			ps[i] = (int32_t)((uint32_t)ps[i] << pshift);
	}

	filterbank_compute_bank32(*(void **)((char *)st + 0x10), ps, ps + n);
}

static int32_t mult16_32_q15(int16_t a, int32_t b)
{
	return (int32_t)((((int64_t)b << 1) * (int32_t)a) >> 16);
}

static int32_t min32(int32_t a, int32_t b)
{
	return a < b ? a : b;
}

static void update_noise_prob(void *st)
{
	int n;
	int i;
	int32_t *s;
	int32_t *ps;
	int32_t *smin;
	int32_t *stmp;
	int32_t *update_prob;
	int nb_adapt;
	int min_range;
	int min_count;
	int nbytes;

	n = *(int32_t *)((char *)st + 4);
	s = *(int32_t **)((char *)st + 0x78);
	ps = *(int32_t **)((char *)st + 0x50);
	if (n > 2) {
		for (i = 1; i < n - 1; i++) {
			s[i] = mult16_32_q15(26214, s[i]) +
			       mult16_32_q15(1638, ps[i - 1]) +
			       mult16_32_q15(3277, ps[i]) +
			       mult16_32_q15(1638, ps[i + 1]);
		}
	}
	s[0] = mult16_32_q15(26214, s[0]) + mult16_32_q15(6554, ps[0]);
	s[n - 1] = mult16_32_q15(26214, s[n - 1]) +
		   mult16_32_q15(6554, ps[n - 1]);
	nbytes = n << 2;
	nb_adapt = *(int32_t *)((char *)st + 0x118);
	if (nb_adapt == 1) {
		memset(*(void **)((char *)st + 0x7c), 0, (size_t)nbytes);
		memset(*(void **)((char *)st + 0x80), 0, (size_t)nbytes);
		nb_adapt = *(int32_t *)((char *)st + 0x118);
	}
	if (nb_adapt < 100)
		min_range = 15;
	else if (nb_adapt < 1000)
		min_range = 50;
	else if (nb_adapt < 10000)
		min_range = 150;
	else
		min_range = 300;
	smin = *(int32_t **)((char *)st + 0x7c);
	stmp = *(int32_t **)((char *)st + 0x80);
	min_count = *(int32_t *)((char *)st + 0x120);
	if (min_count > min_range) {
		*(int32_t *)((char *)st + 0x120) = 0;
		if (n > 0) {
			for (i = 0; i < n; i++)
				smin[i] = min32(stmp[i], s[i]);
		}
		memcpy(stmp, s, (size_t)nbytes);
	} else if (n > 0) {
		for (i = 0; i < n; i++) {
			smin[i] = min32(smin[i], s[i]);
			stmp[i] = min32(stmp[i], s[i]);
		}
	} else {
		return;
	}
	update_prob = *(int32_t **)((char *)st + 0x84);
	for (i = 0; i < n; i++) {
		if (smin[i] < mult16_32_q15(13107, s[i]))
			update_prob[i] = 1;
		else
			update_prob[i] = 0;
	}
}

/* stock: speex_compute_agc.isra.5, ft argument dropped */
static void speex_compute_agc(void *st, int32_t Pframe)
{
	int N;
	int i;
	uint64_t sum;
	uint32_t *ps;
	uint32_t *weight;
	uint32_t loudness;
	uint32_t rate;
	uint32_t loudness_accum;
	uint32_t scaled;
	uint32_t target;
	uint32_t agc_gain;
	uint32_t step;
	uint32_t max_gain;
	uint32_t init_max;
	uint32_t min_gain;
	uint32_t inv;
	void (*printf_cb)(const char *, ...);

	N = *(int *)((char *)st + 4);
	sum = 0;
	if (N > 2) {
		ps = *(uint32_t **)((char *)st + 0x50);
		weight = *(uint32_t **)((char *)st + 0xd0);
		for (i = 2; i < N; i++)
			sum += (uint64_t)ps[i] * (uint64_t)weight[i];
	}
	loudness = (uint32_t)spx_sqrt((int32_t)((uint32_t)(sum >> 31) *
						(uint32_t)(N << 1)));

	if (Pframe > 0x2666) {
		rate = (uint32_t)(((uint64_t)0x07ae147bu *
				   (uint32_t)(Pframe * Pframe)) >> 32);
		scaled = *(uint32_t *)((char *)st + 0xd4);
		scaled = (uint32_t)(((uint64_t)(0x3fffffffu - rate) * scaled) >> 30);
		if (loudness > 0x2327) {
			/* 64-bit: loudness can be a wrapped, negative root */
			uint32_t x = (uint32_t)(((uint64_t)loudness * 33u) >> 15);

			scaled += (uint32_t)(((uint64_t)rate *
					      (x * x * x * x * x)) >> 30);
		} else {
			uint32_t x = loudness * 33u;
			uint32_t x2 = (uint32_t)(((uint64_t)x * x) >> 15);
			uint32_t x4 = (uint32_t)(((uint64_t)x2 * x2) >> 15);
			uint32_t x5 = (uint32_t)(((uint64_t)x4 * x) >> 15);

			scaled += (uint32_t)((((uint64_t)rate * x5) >> 30) >> 15);
		}
		if (scaled != 0)
			*(uint32_t *)((char *)st + 0xd4) = scaled;
		else
			*(uint32_t *)((char *)st + 0xd4) = 1;

		loudness_accum = *(uint32_t *)((char *)st + 0xcc);
		loudness_accum = (uint32_t)(((uint64_t)(0x3fffffffu - rate) *
					     loudness_accum) >> 30) + (rate >> 15);
		*(uint32_t *)((char *)st + 0xcc) = loudness_accum;

		init_max = *(uint32_t *)((char *)st + 0xd8);
		max_gain = *(uint32_t *)((char *)st + 0xb8);
		if (init_max < max_gain && *(int *)((char *)st + 0x118) > 20) {
			uint32_t factor;

			factor = (uint32_t)(((uint64_t)0xcccu *
					     (uint32_t)(Pframe * Pframe)) >> 30) + 0x7fff;
			init_max = (uint32_t)(((uint64_t)init_max * factor) >> 15);
			*(uint32_t *)((char *)st + 0xd8) = init_max;
		}
	} else {
		loudness_accum = *(uint32_t *)((char *)st + 0xcc);
		loudness_accum = (loudness_accum * 3u) >> 2;
		*(uint32_t *)((char *)st + 0xcc) = loudness_accum;
	}

	inv = loudness_accum + 3;
	if (inv == 0) {
		inv = 1;
	} else {
		if (inv > 0x7ffe && (sdfilter_global_zone_mask & 2) != 0) {
			printf_cb = (void (*)(const char *, ...))((uintptr_t *)g_sdlib_cb_V2_2)[2];
			printf_cb("## accum >= 1: %d\n", inv);
		}
		inv = 0x7fffffffu / inv;
	}

	scaled = (uint32_t)(((uint64_t)*(uint32_t *)((char *)st + 0xd4) * inv) >> 16);
	scaled = (uint32_t)echo_powNeg02_32_se(scaled);
	target = (uint32_t)(((uint64_t)*(uint32_t *)((char *)st + 0xb0) * scaled) >> 15);
	target = (uint32_t)(((uint64_t)target * 33u) >> 7);

	agc_gain = *(uint32_t *)((char *)st + 0xb4);
	if ((Pframe >= 0x4000 && *(int *)((char *)st + 0x118) > 20) ||
	    target < agc_gain) {
		step = (uint32_t)(((uint64_t)agc_gain *
				   *(uint32_t *)((char *)st + 0xc0)) >> 8);
		if (target > step)
			target = step;
		step = (uint32_t)(((uint64_t)agc_gain *
				   *(uint32_t *)((char *)st + 0xc4)) >> 8);
		if (target < step &&
		    loudness > *(uint32_t *)((char *)st + 0xc8) * 10u)
			target = step;
		max_gain = *(uint32_t *)((char *)st + 0xb8);
		init_max = *(uint32_t *)((char *)st + 0xd8);
		if (init_max < max_gain)
			max_gain = init_max;
		if (target > max_gain)
			target = max_gain;
		min_gain = *(uint32_t *)((char *)st + 0xbc);
		if (target < min_gain)
			target = min_gain;
		*(uint32_t *)((char *)st + 0xb4) = target;
	}
	*(uint32_t *)((char *)st + 0xc8) = loudness;
}

/*
 * Anyka differences from upstream speex_preprocess_state_init:
 * - allocations go through g_sdlib_cb_V2_2 rather than speex_alloc
 * - echo_suppress_active defaults to -40, not -15
 * - DC-notch radius at +0x3e depends on sampling_rate; notch mem is +0x40
 * - post (+0x74) aliases frame; update_prob (+0x84) aliases the +0x90 buffer
 * - residual-echo-sized buffers at +0x90/+0x94 are (N+1) words
 * - FFT is g_sd_nr_fft->init(2*N); AGC fields are present in this fixed-point build
 * - loudness weights come from loudnessWeightData, not a computed curve
 * Remaining: names of +0x94 and +0xdc are not fixed by this function alone.
 */
static void *sd_alloc(int size)
{
	void *(*malloc_cb)(uint32_t);
	void *ptr;

	malloc_cb = (void *(*)(uint32_t))((uintptr_t *)g_sdlib_cb_V2_2)[0];
	ptr = malloc_cb((uint32_t)size);
	memset(ptr, 0, (size_t)size);
	return ptr;
}

static int16_t sdiv32_16(int32_t dividend, int16_t divisor)
{
	uint32_t sign;
	uint32_t udiv;
	uint32_t unum;
	uint32_t quot;

	sign = (uint32_t)(int32_t)divisor ^ (uint32_t)dividend;
	udiv = divisor < 0 ? (uint32_t)(-(int32_t)divisor) : (uint32_t)(int32_t)divisor;
	unum = dividend < 0 ? (uint32_t)(-dividend) : (uint32_t)dividend;
	quot = udiv_32by32_arm9e(udiv, unum);
	if (sign & 0x80000000u)
		return (int16_t)(-(int32_t)quot);
	return (int16_t)quot;
}

void *aec_preprocess_state_init(int frame_size, int sampling_rate)
{
	void *st;
	int n;
	int n2;
	int m;
	int nm;
	int n3;
	int i;
	int16_t *window;
	int16_t x;
	int16_t tmp;
	int inv;
	int16_t dc_radius;

	st = sd_alloc(300);
	n = frame_size;
	*(int *)st = frame_size;
	*(int *)((char *)st + 4) = frame_size;
	*(int *)((char *)st + 8) = sampling_rate;
	*(int *)((char *)st + 0x14) = 1;
	*(int *)((char *)st + 0x18) = 0;
	*(int *)((char *)st + 0x1c) = 0;
	*(int16_t *)((char *)st + 0x20) = 0;
	*(int16_t *)((char *)st + 0x22) = 0x2ccd;
	*(int16_t *)((char *)st + 0x24) = 0x199a;
	*(int *)((char *)st + 0x28) = -15;
	*(int *)((char *)st + 0x2c) = -40;
	*(int *)((char *)st + 0x30) = -40;
	*(void **)((char *)st + 0x34) = 0;
	if (sampling_rate <= 0x2edf)
		dc_radius = 0x7333;
	else if (sampling_rate <= 0x5dbf)
		dc_radius = 0x7db2;
	else
		dc_radius = 0x7efa;
	*(int16_t *)((char *)st + 0x3e) = dc_radius;
	*(int *)((char *)st + 0x40) = 0;
	*(int *)((char *)st + 0x44) = 0;
	*(int *)((char *)st + 0xc) = 24;
	*(void **)((char *)st + 0x10) = filterbank_new(24, sampling_rate, n, 1);

	n2 = n << 1;
	m = 24;
	nm = n + m;
	n3 = n2 - frame_size;

	*(void **)((char *)st + 0x48) = sd_alloc(n << 2);
	*(void **)((char *)st + 0x5c) = sd_alloc(n << 2);
	*(void **)((char *)st + 0x4c) = sd_alloc(n << 2);
	*(void **)((char *)st + 0x50) = sd_alloc((n << 2) + 96);
	*(void **)((char *)st + 0x60) = sd_alloc((n << 2) + 96);
	*(void **)((char *)st + 0x8c) = sd_alloc((n << 2) + 96);
	*(void **)((char *)st + 0x90) = sd_alloc((n << 2) + 4);
	*(void **)((char *)st + 0x94) = sd_alloc((n << 2) + 4);
	*(void **)((char *)st + 0x64) = sd_alloc((n << 2) + 96);
	*(void **)((char *)st + 0x68) = sd_alloc((n << 2) + 96);
	*(void **)((char *)st + 0x70) = sd_alloc(nm << 1);
	*(void **)((char *)st + 0x74) = *(void **)((char *)st + 0x48);
	*(void **)((char *)st + 0x6c) = sd_alloc(nm << 1);
	*(void **)((char *)st + 0x54) = sd_alloc(nm << 1);
	*(void **)((char *)st + 0x58) = sd_alloc(nm << 1);
	*(void **)((char *)st + 0x88) = sd_alloc(nm << 1);
	*(void **)((char *)st + 0x78) = sd_alloc(n << 2);
	*(void **)((char *)st + 0x7c) = sd_alloc(n << 2);
	*(void **)((char *)st + 0x80) = sd_alloc(n << 2);
	*(void **)((char *)st + 0x84) = *(void **)((char *)st + 0x90);
	*(void **)((char *)st + 0x98) = sd_alloc(n3 << 1);
	*(void **)((char *)st + 0x9c) = sd_alloc(n3 << 1);

	window = *(int16_t **)((char *)st + 0x5c);
	if (n2 > 0) {
		for (i = 0; i < n2; i++) {
			x = sdiv32_16((int32_t)(int16_t)i * 32767, (int16_t)n2);
			inv = 0;
			if (x < 0x2000) {
			} else if (x < 0x4000) {
				x = (int16_t)(0x4000 - x);
				inv = 1;
			} else if (x < 0x6000) {
				x = (int16_t)(x - 0x4000);
				inv = 1;
			} else {
				x = (int16_t)(-32768 - x);
			}
			x = (int16_t)(((int32_t)20839 * (int32_t)x) >> 14);
			tmp = (int16_t)(0x4000 - (int16_t)(((int32_t)0x4000 *
							    ((int32_t)spx_cos_norm((int32_t)x << 2) + 1)) >> 15));
			tmp = (int16_t)(((int32_t)tmp * (int32_t)tmp) >> 15);
			if (inv)
				tmp = (int16_t)(32767 - tmp);
			window[i] = spx_sqrt((int32_t)tmp << 15);
		}
	}
	if (n2 < (*(int *)((char *)st + 4) << 1)) {
		for (i = n2; i < (*(int *)((char *)st + 4) << 1); i++)
			window[i] = 32767;
	}

	if (nm > 0) {
		int32_t *noise = *(int32_t **)((char *)st + 0x60);
		int32_t *reverb = *(int32_t **)((char *)st + 0x64);
		int32_t *old_ps = *(int32_t **)((char *)st + 0x68);
		int16_t *gain = *(int16_t **)((char *)st + 0x6c);
		int16_t *post = *(int16_t **)((char *)st + 0x74);
		int16_t *prior = *(int16_t **)((char *)st + 0x70);

		for (i = 0; i < nm; i++) {
			noise[i] = 0x80;
			reverb[i] = 0;
			old_ps[i] = 1;
			gain[i] = 32767;
			post[i] = 0x100;
			prior[i] = 0x100;
		}
	}
	if (n > 0) {
		int32_t *update_prob = *(int32_t **)((char *)st + 0x84);

		for (i = 0; i < n; i++)
			update_prob[i] = 1;
	}

	*(int *)((char *)st + 0xe8) = (int)(int16_t)frame_size * 1000;
	*(int *)((char *)st + 0xf0) = ((int)(int16_t)frame_size * 1000) >> 6;
	*(void **)((char *)st + 0xd0) = loudnessWeightData;
	*(int *)((char *)st + 0xc0) = 0x105;
	*(int *)((char *)st + 0xac) = 0;
	*(int *)((char *)st + 0xe0) = 0;
	*(int16_t *)((char *)st + 0xe4) = 0;
	*(int16_t *)((char *)st + 0xe6) = 0;
	*(int *)((char *)st + 0xd4) = 0;
	*(int *)((char *)st + 0xec) = 0;
	*(int *)((char *)st + 0x11c) = 0;
	*(int *)((char *)st + 0xb0) = 8000;
	*(int *)((char *)st + 0xb4) = 255;
	*(int *)((char *)st + 0xbc) = 255;
	*(int *)((char *)st + 0xd8) = 255;
	*(int *)((char *)st + 0xdc) = 255;
	*(int *)((char *)st + 0xb8) = 0x3fc;
	*(int *)((char *)st + 0xc8) = 1;
	*(int *)((char *)st + 0xc4) = 0xed;
	*(void **)((char *)st + 0x124) = g_sd_nr_fft->init(n2);
	*(int *)((char *)st + 0x118) = 0;
	*(int *)((char *)st + 0x120) = 0;
	return st;
}

void aec_preprocess_state_destroy(void *st)
{
	void (*free_cb)(void *);
	void *ptr;

	free_cb = (void (*)(void *))((uintptr_t *)g_sdlib_cb_V2_2)[1];
	free_cb(*(void **)((char *)st + 0x48));
	free_cb = (void (*)(void *))((uintptr_t *)g_sdlib_cb_V2_2)[1];
	free_cb(*(void **)((char *)st + 0x4c));
	free_cb = (void (*)(void *))((uintptr_t *)g_sdlib_cb_V2_2)[1];
	free_cb(*(void **)((char *)st + 0x50));
	free_cb = (void (*)(void *))((uintptr_t *)g_sdlib_cb_V2_2)[1];
	free_cb(*(void **)((char *)st + 0x54));
	free_cb = (void (*)(void *))((uintptr_t *)g_sdlib_cb_V2_2)[1];
	free_cb(*(void **)((char *)st + 0x58));
	free_cb = (void (*)(void *))((uintptr_t *)g_sdlib_cb_V2_2)[1];
	free_cb(*(void **)((char *)st + 0x5c));
	free_cb = (void (*)(void *))((uintptr_t *)g_sdlib_cb_V2_2)[1];
	free_cb(*(void **)((char *)st + 0x60));
	free_cb = (void (*)(void *))((uintptr_t *)g_sdlib_cb_V2_2)[1];
	free_cb(*(void **)((char *)st + 0x64));
	free_cb = (void (*)(void *))((uintptr_t *)g_sdlib_cb_V2_2)[1];
	free_cb(*(void **)((char *)st + 0x68));
	free_cb = (void (*)(void *))((uintptr_t *)g_sdlib_cb_V2_2)[1];
	free_cb(*(void **)((char *)st + 0x6c));
	free_cb = (void (*)(void *))((uintptr_t *)g_sdlib_cb_V2_2)[1];
	free_cb(*(void **)((char *)st + 0x70));
	free_cb = (void (*)(void *))((uintptr_t *)g_sdlib_cb_V2_2)[1];
	free_cb(*(void **)((char *)st + 0x8c));
	free_cb = (void (*)(void *))((uintptr_t *)g_sdlib_cb_V2_2)[1];
	free_cb(*(void **)((char *)st + 0x90));
	free_cb = (void (*)(void *))((uintptr_t *)g_sdlib_cb_V2_2)[1];
	free_cb(*(void **)((char *)st + 0x94));
	free_cb = (void (*)(void *))((uintptr_t *)g_sdlib_cb_V2_2)[1];
	free_cb(*(void **)((char *)st + 0x78));
	free_cb = (void (*)(void *))((uintptr_t *)g_sdlib_cb_V2_2)[1];
	free_cb(*(void **)((char *)st + 0x7c));
	free_cb = (void (*)(void *))((uintptr_t *)g_sdlib_cb_V2_2)[1];
	free_cb(*(void **)((char *)st + 0x80));
	free_cb = (void (*)(void *))((uintptr_t *)g_sdlib_cb_V2_2)[1];
	free_cb(*(void **)((char *)st + 0x88));
	free_cb = (void (*)(void *))((uintptr_t *)g_sdlib_cb_V2_2)[1];
	free_cb(*(void **)((char *)st + 0x98));
	free_cb = (void (*)(void *))((uintptr_t *)g_sdlib_cb_V2_2)[1];
	free_cb(*(void **)((char *)st + 0x9c));
	ptr = *(void **)((char *)st + 0xa8);
	if (ptr != 0) {
		free_cb = (void (*)(void *))((uintptr_t *)g_sdlib_cb_V2_2)[1];
		free_cb(ptr);
	}
	ptr = *(void **)((char *)st + 0xa4);
	if (ptr != 0) {
		free_cb = (void (*)(void *))((uintptr_t *)g_sdlib_cb_V2_2)[1];
		free_cb(ptr);
	}
	g_sd_nr_fft->destroy(*(void **)((char *)st + 0x124));
	filterbank_destroy(*(void **)((char *)st + 0x10));
	sdbuf_destroy__1_2((int *)((char *)st + 0x104),
			   (void **)g_sdlib_cb_V2_2);
	free_cb = (void (*)(void *))((uintptr_t *)g_sdlib_cb_V2_2)[1];
	free_cb(st);
}

/*
 * Anyka differences from upstream speex_preprocess_run:
 * - residual echo is fetched through the AEC login table at +0x38 and
 *   spread into the +0x94 buffer before the 0.6 leak into echo_noise
 * - without an echo state the input is DC-notched in place
 * - DIV32_16 uses udiv_32by32_arm9e; Q8/Q15 pre-shifts follow the ARM
 * - run_qcurve is (x<<15)/(x+38); hypergeom returns 0xfffe for theta<0
 * - IFFT is g_sd_nr_fft->ifft; first adapted frame returns 0
 * - fixed-point AGC, optional dump overlap, and echo lookahead live here
 * Remaining: fade-in multiplies the first sample by 0, matching the ARM.
 * Gain-floor and Q15 divides use the stock 0x7ffff/0x7fffff shift ladder;
 * Q8 uses the shorter 0x7fff ladder from the same function.
 */
static int16_t run_sat16(int32_t x)
{
	if (x > 32767)
		return 32767;
	if (x < -32768)
		return -32768;
	return (int16_t)x;
}

static int16_t run_div32_16(int32_t num, int32_t den)
{
	int sign;
	uint32_t abs_num;
	uint32_t abs_den;
	uint32_t quot;

	sign = (den < 0) ^ (num < 0);
	abs_den = den < 0 ? -(uint32_t)den : (uint32_t)den;
	abs_num = num < 0 ? -(uint32_t)num : (uint32_t)num;
	quot = udiv_32by32_arm9e((uint32_t)(int16_t)abs_den, abs_num);
	if (sign)
		quot = (uint32_t)(-(int32_t)quot);
	return (int16_t)quot;
}

static int32_t run_div32_32(int32_t num, int32_t den)
{
	int sign;
	uint32_t abs_num;
	uint32_t abs_den;
	uint32_t quot;

	sign = (den < 0) ^ (num < 0);
	abs_den = den < 0 ? -(uint32_t)den : (uint32_t)den;
	abs_num = num < 0 ? -(uint32_t)num : (uint32_t)num;
	quot = udiv_32by32_arm9e(abs_den, abs_num);
	if (sign)
		quot = (uint32_t)(-(int32_t)quot);
	return (int32_t)quot;
}

static int16_t run_pdiv32_16(int32_t num, int32_t den)
{
	return run_div32_16(num + (den >> 1), den);
}

static int16_t run_div32_16_q8(int32_t a, int32_t b)
{
	if ((a >> 7) >= b)
		return 32767;
	if (b > 0x7fffff) {
		a >>= 8;
		b >>= 8;
		if (b > 0x7ffff) {
			a >>= 4;
			b >>= 4;
		}
		a >>= 4;
		b >>= 4;
	} else if (b > 0x7ffff) {
		a >>= 4;
		b >>= 4;
		a >>= 4;
		b >>= 4;
	} else if (b > 0x7fff) {
		a >>= 4;
		b >>= 4;
	}
	a <<= 8;
	return run_pdiv32_16(a, b);
}

static int16_t run_div32_16_q15(int32_t a, int32_t b)
{
	if ((a >> 15) >= b)
		return 32767;
	if (b > 0x7fffff) {
		a >>= 8;
		b >>= 8;
		if (b > 0x7ffff) {
			a >>= 4;
			b >>= 4;
		}
		a >>= 4;
		b >>= 4;
	} else if (b > 0x7ffff) {
		a >>= 4;
		b >>= 4;
		a >>= 4;
		b >>= 4;
	} else if (b > 0x7fff) {
		a >>= 4;
		b >>= 4;
	}
	a = (a << 15) - a;
	return run_div32_16(a, b);
}

static int32_t run_mult16_32_q15(int16_t a, int32_t b)
{
	int32_t shifted = (int32_t)((uint32_t)b << 1);

	return (int32_t)(((int64_t)shifted * (int32_t)a) >> 16);
}

static int32_t run_mult16_32_p15(int16_t a, int32_t b)
{
	int32_t low = (int32_t)(int16_t)(b & 0x7fff);
	int32_t high = b >> 15;

	return high * (int32_t)a + (((low * (int32_t)a) + 16384) >> 15);
}

static int16_t run_suppress_exp236(uint32_t x)
{
	uint32_t prod = x * 59u;
	int32_t shifted = (int32_t)(prod << 18);

	return (int16_t)(shifted >> 16);
}

static int16_t run_suppress_exp472(int32_t x)
{
	int32_t prod = x * 59;
	int32_t shifted = (int32_t)((uint32_t)prod << 19);

	return (int16_t)(shifted >> 16);
}

static int16_t run_mult16_16_q15(int16_t a, int16_t b)
{
	return (int16_t)(((int32_t)a * (int32_t)b) >> 15);
}

static int16_t run_mult16_16_p15(int16_t a, int16_t b)
{
	return (int16_t)(((int32_t)a * (int32_t)b + 16384) >> 15);
}

static int32_t run_max32(int32_t a, int32_t b)
{
	return a > b ? a : b;
}

static int16_t run_max16(int16_t a, int16_t b)
{
	return a > b ? a : b;
}

static int16_t run_min16(int16_t a, int16_t b)
{
	return a < b ? a : b;
}

static int32_t run_min32(int32_t a, int32_t b)
{
	return a < b ? a : b;
}

static int16_t run_qcurve(int16_t x)
{
	if (x < 1)
		x = 1;
	return run_div32_16((int32_t)x << 15, (int32_t)x + 38);
}

static int32_t run_hypergeom_gain(int32_t xx)
{
	int ind;
	int16_t frac;
	int32_t interp;
	int16_t root;

	ind = xx >> 10;
	if (ind < 0)
		return 0x7fff;
	if (ind > 19) {
		int16_t q;

		q = run_div32_16(0x1096bc, xx >> 3);
		return (int32_t)q + 0x7fff;
	}
	frac = (int16_t)((xx - (ind << 10)) << 5);
	root = spx_sqrt((xx << 15) + 6711);
	interp = ((int32_t)(int16_t)(32767 - frac) * (int32_t)table_7942[ind] +
		  (int32_t)frac * (int32_t)table_7942[ind + 1] + 64) >> 7;
	return (int32_t)run_div32_16(interp, root) << 7;
}

static int16_t run_exp_shift1_sat(int16_t x)
{
	int32_t v;

	v = spx_exp(x) >> 1;
	if (v > 32767)
		v = 32767;
	return (int16_t)v;
}

static int16_t run_gain_floor_div(int32_t num, int32_t den)
{
	if ((num >> 15) >= den)
		return 32767;
	if (den > 0x7fffff) {
		num >>= 8;
		den >>= 8;
		if (den > 0x7ffff) {
			num >>= 4;
			den >>= 4;
		}
		num >>= 4;
		den >>= 4;
	} else if (den > 0x7ffff) {
		num >>= 4;
		den >>= 4;
		num >>= 4;
		den >>= 4;
	} else if (den > 0x7fff) {
		num >>= 4;
		den >>= 4;
	}
	num = (num << 15) - num;
	return run_div32_16(num, den);
}

int aec_preprocess_run(void *st, int16_t *x)
{
	int n;
	int n2;
	int n3;
	int n4;
	int m;
	int nm;
	int i;
	int nb_adapt;
	int16_t beta;
	int16_t beta_1;
	int16_t pframe;
	int16_t effective_echo_suppress;
	int32_t zframe;
	int32_t *ps;
	int32_t *noise;
	int32_t *echo_noise;
	int32_t *residual;
	int32_t *spread;
	int32_t *reverb;
	int32_t *old_ps;
	int32_t *update_prob;
	int16_t *post;
	int16_t *prior;
	int16_t *zeta;
	int16_t *gain;
	int16_t *gain2;
	int16_t *gain_floor;
	int16_t *ft;
	int16_t *frame;
	int16_t *window;
	int16_t *outbuf;
	void *echo_state;
	void **aec_entry;
	int32_t tot;
	int16_t gamma;
	int16_t prior_ratio;
	int32_t theta;
	int32_t mm;
	int16_t p1;
	int16_t q;
	int16_t tmp;
	int16_t noise_gain;
	int16_t echo_gain;
	int16_t gain_ratio;
	int32_t noise_suppress;
	int shift;
	uint8_t flags;
	int32_t energy;
	void *frame_info;
	int16_t applied;
	int hold;
	int lookahead;
	int nbytes;

	n = *(int32_t *)((char *)st + 4);
	n2 = n << 1;
	n3 = n2 - *(int32_t *)st;
	n4 = *(int32_t *)st - n3;
	ps = *(int32_t **)((char *)st + 0x50);
	nb_adapt = *(int32_t *)((char *)st + 0x118) + 1;
	if (nb_adapt <= 20000)
		*(int32_t *)((char *)st + 0x118) = nb_adapt;
	else {
		nb_adapt = 20000;
		*(int32_t *)((char *)st + 0x118) = 20000;
	}
	*(int32_t *)((char *)st + 0x120) += 1;
	beta = run_div32_16(32767, nb_adapt);
	if (beta < 0x03d7)
		beta = 0x03d7;
	beta_1 = (int16_t)(32767 - beta);
	m = *(int32_t *)((char *)st + 0xc);
	nm = n + m;
	echo_state = *(void **)((char *)st + 0x34);
	aec_entry = *(void ***)((char *)st + 0x38);

	if (echo_state == 0) {
		filter_dc_notch16(x, *(int16_t *)((char *)st + 0x3e), x,
				  *(int32_t *)st,
				  (int32_t *)((char *)st + 0x40));
		nbytes = n << 2;
	} else {
		((void (*)(void *, int32_t *, int))aec_entry[4])(
			echo_state, *(int32_t **)((char *)st + 0x90), n + 1);
		nbytes = n << 2;
		if (n >= 0) {
			residual = *(int32_t **)((char *)st + 0x90);
			spread = *(int32_t **)((char *)st + 0x94);
			for (i = 0; i < n; i++)
				spread[i] = residual[i];
		}
		if ((n >> 1) > 1) {
			residual = *(int32_t **)((char *)st + 0x90);
			spread = *(int32_t **)((char *)st + 0x94);
			for (i = 1; i < (n >> 1); i++) {
				spread[2 * i] += residual[i] >> 1;
				spread[2 * i + 1] += residual[i] >> 2;
			}
		}
		if ((n / 3) > 1) {
			residual = *(int32_t **)((char *)st + 0x90);
			spread = *(int32_t **)((char *)st + 0x94);
			for (i = 1; i < n / 3; i++) {
				spread[3 * i - 1] += residual[i] >> 2;
				spread[3 * i] += residual[i] >> 1;
				spread[3 * i + 1] += residual[i] >> 2;
			}
		}
		if ((n >> 2) > 1) {
			residual = *(int32_t **)((char *)st + 0x90);
			spread = *(int32_t **)((char *)st + 0x94);
			for (i = 1; i < (n >> 2); i++) {
				spread[4 * i - 1] += residual[i] >> 2;
				spread[4 * i] += residual[i] >> 1;
				spread[4 * i + 1] += residual[i] >> 2;
				spread[4 * i + 2] += residual[i] >> 3;
			}
		}
		echo_noise = *(int32_t **)((char *)st + 0x8c);
		if (n > 0) {
			spread = *(int32_t **)((char *)st + 0x94);
			for (i = 0; i < n; i++)
				echo_noise[i] = run_max32(
					run_mult16_32_q15(0x4ccd, echo_noise[i]),
					spread[i]);
		}
		filterbank_compute_bank32(*(void **)((char *)st + 0x10),
					  echo_noise, echo_noise + n);
	}

	preprocess_analysis(st, x);
	update_noise_prob(st);

	noise = *(int32_t **)((char *)st + 0x60);
	if (n > 0) {
		update_prob = *(int32_t **)((char *)st + 0x84);
		ps = *(int32_t **)((char *)st + 0x50);
		for (i = 0; i < n; i++) {
			if (update_prob[i] == 0 ||
			    ps[i] < ((noise[i] + 64) >> 7)) {
				int32_t acc;

				acc = run_mult16_32_q15(beta_1, noise[i]) +
				      run_mult16_32_q15(beta, ps[i] << 7);
				noise[i] = acc & ~(acc >> 31);
			}
		}
	}
	filterbank_compute_bank32(*(void **)((char *)st + 0x10), noise,
				  noise + n);

	if (*(int32_t *)((char *)st + 0x118) == 1)
		memcpy(*(void **)((char *)st + 0x68),
		       *(void **)((char *)st + 0x50), (size_t)nm << 2);

	if (nm > 0) {
		ps = *(int32_t **)((char *)st + 0x50);
		noise = *(int32_t **)((char *)st + 0x60);
		echo_noise = *(int32_t **)((char *)st + 0x8c);
		reverb = *(int32_t **)((char *)st + 0x64);
		old_ps = *(int32_t **)((char *)st + 0x68);
		post = *(int16_t **)((char *)st + 0x74);
		prior = *(int16_t **)((char *)st + 0x70);
		for (i = 0; i < nm; i++) {
			tot = ((noise[i] + 64) >> 7) + 1 + echo_noise[i] +
			      reverb[i];
			if ((ps[i] >> 7) >= tot)
				post[i] = 0x7eff;
			else
				post[i] = (int16_t)(run_div32_16_q8(ps[i], tot) -
						    256);
			if (post[i] > 25600)
				post[i] = 25600;
			if ((old_ps[i] >> 15) >= (old_ps[i] + tot))
				prior_ratio = 32767;
			else
				prior_ratio = run_div32_16_q15(old_ps[i],
							   old_ps[i] + tot);
			gamma = (int16_t)(3277 +
				run_mult16_16_q15(0x71ec,
					      run_mult16_16_q15(prior_ratio,
							    prior_ratio)));
			if ((old_ps[i] >> 7) >= tot)
				tmp = 32767;
			else
				tmp = run_div32_16_q8(old_ps[i], tot);
			prior[i] = (int16_t)(((int32_t)gamma *
					     (int32_t)run_max16(0, post[i]) +
					     (int32_t)(int16_t)(32767 - gamma) *
					     (int32_t)tmp + 16384) >> 15);
			if (prior[i] > 25600)
				prior[i] = 25600;
		}
	}

	zeta = *(int16_t **)((char *)st + 0x88);
	prior = *(int16_t **)((char *)st + 0x70);
	zeta[0] = (int16_t)(((int32_t)0x599a * (int32_t)zeta[0] +
			     (int32_t)0x2666 * (int32_t)prior[0] + 16384) >> 15);
	if (n > 2) {
		for (i = 1; i < n - 1; i++)
			zeta[i] = (int16_t)(((int32_t)0x599a * (int32_t)zeta[i] +
					     (int32_t)0x1333 * (int32_t)prior[i] +
					     (int32_t)0x099a * (int32_t)prior[i - 1] +
					     (int32_t)0x099a * (int32_t)prior[i + 1] +
					     16384) >> 15);
	}
	if (n - 1 < nm) {
		for (i = n - 1; i < nm; i++)
			zeta[i] = (int16_t)(((int32_t)0x599a * (int32_t)zeta[i] +
					     (int32_t)0x2666 * (int32_t)prior[i] +
					     16384) >> 15);
	}

	zframe = 0;
	if (n < nm) {
		for (i = n; i < nm; i++)
			zframe += zeta[i];
	}
	pframe = (int16_t)(3277 +
			   run_mult16_16_q15(0x7312,
					 run_qcurve(run_div32_16(zframe, m))));
	effective_echo_suppress = (int16_t)((
		(int32_t)(int16_t)(32767 - pframe) *
			*(int32_t *)((char *)st + 0x2c) +
		(int32_t)pframe * *(int32_t *)((char *)st + 0x30) +
		16384) >> 15);

	noise_suppress = *(int32_t *)((char *)st + 0x28);
	noise = *(int32_t **)((char *)st + 0x60);
	echo_noise = *(int32_t **)((char *)st + 0x8c);
	gain_floor = *(int16_t **)((char *)st + 0x58);
	if (noise_suppress > effective_echo_suppress) {
		uint16_t ns_u;
		int32_t diff;

		/* stock UXTH of noise_suppress before the *236 exp argument */
		ns_u = (uint16_t)noise_suppress;
		noise_gain = run_exp_shift1_sat(run_suppress_exp236(ns_u));
		diff = (int32_t)effective_echo_suppress - (int32_t)ns_u;
		gain_ratio = run_exp_shift1_sat(run_suppress_exp472(diff));
		if (m > 0) {
			for (i = 0; i < m; i++) {
				int32_t nshift;
				int32_t den;
				int32_t num;
				int16_t qv;

				nshift = (noise[n + i] + 64) >> 7;
				den = nshift + 1 + echo_noise[n + i];
				num = nshift +
				      run_mult16_32_q15(gain_ratio,
						    echo_noise[n + i]);
				qv = run_gain_floor_div(num, den);
				gain_floor[n + i] = run_mult16_16_q15(
					noise_gain,
					spx_sqrt((int32_t)qv << 15));
			}
		}
	} else {
		uint16_t es_u;
		int32_t diff;

		/* stock UXTH of effective_echo_suppress; diff uses full noise_suppress */
		es_u = (uint16_t)effective_echo_suppress;
		echo_gain = run_exp_shift1_sat(run_suppress_exp236(es_u));
		diff = noise_suppress - (int32_t)es_u;
		gain_ratio = run_exp_shift1_sat(run_suppress_exp472(diff));
		if (m > 0) {
			for (i = 0; i < m; i++) {
				int32_t nshift;
				int32_t den;
				int32_t num;
				int16_t qv;

				nshift = (noise[n + i] + 64) >> 7;
				den = nshift + 1 + echo_noise[n + i];
				num = echo_noise[n + i] +
				      run_mult16_32_q15(gain_ratio, nshift);
				qv = run_gain_floor_div(num, den);
				gain_floor[n + i] = run_mult16_16_q15(
					echo_gain,
					spx_sqrt((int32_t)qv << 15));
			}
		}
	}

	if (n < nm) {
		prior = *(int16_t **)((char *)st + 0x70);
		post = *(int16_t **)((char *)st + 0x74);
		zeta = *(int16_t **)((char *)st + 0x88);
		gain = *(int16_t **)((char *)st + 0x6c);
		gain2 = *(int16_t **)((char *)st + 0x54);
		old_ps = *(int32_t **)((char *)st + 0x68);
		ps = *(int32_t **)((char *)st + 0x50);
		for (i = n; i < nm; i++) {
			prior_ratio = run_pdiv32_16((int32_t)prior[i] << 15,
						(int32_t)prior[i] + 256);
			theta = run_mult16_32_p15(
				prior_ratio,
				2048 + ((int32_t)post[i] << 3));
			mm = run_hypergeom_gain(theta);
			gain[i] = (int16_t)run_min32(
				32767, run_mult16_32_q15(prior_ratio, mm));
			tmp = run_mult16_16_p15(0x6666,
					    run_mult16_16_q15(gain[i], gain[i]));
			old_ps[i] = run_mult16_32_p15(0x199a, old_ps[i]) +
				    run_mult16_32_p15(tmp, ps[i]);
			if (zeta[i] < 1)
				tmp = 1;
			else
				tmp = zeta[i];
			p1 = (int16_t)(0x1979 +
				       run_mult16_16_q15(0x6666, run_qcurve(tmp)));
			q = (int16_t)(32767 - run_mult16_16_q15(pframe, p1));
			if (theta > 32767)
				theta = 32767;
			tmp = run_mult16_16_q15(
				(int16_t)(256 + prior[i]),
				run_exp_shift1_sat((int16_t)(-theta)));
			if (tmp > 0x300)
				tmp = 0x300;
			tmp = (int16_t)((
				(int32_t)run_pdiv32_16((int32_t)q << 8,
						   (int32_t)(32767 - q)) *
				(int32_t)tmp + 128) >> 8);
			gain2[i] = run_div32_16(32767 << 8, (int16_t)(256 + tmp));
		}
	}

	filterbank_compute_psd16(*(void **)((char *)st + 0x10),
				 *(int16_t **)((char *)st + 0x54) + n,
				 *(int16_t **)((char *)st + 0x54));
	filterbank_compute_psd16(*(void **)((char *)st + 0x10),
				 *(int16_t **)((char *)st + 0x6c) + n,
				 *(int16_t **)((char *)st + 0x6c));
	filterbank_compute_psd16(*(void **)((char *)st + 0x10),
				 *(int16_t **)((char *)st + 0x58) + n,
				 *(int16_t **)((char *)st + 0x58));

	if (n > 0) {
		prior = *(int16_t **)((char *)st + 0x70);
		post = *(int16_t **)((char *)st + 0x74);
		gain = *(int16_t **)((char *)st + 0x6c);
		gain2 = *(int16_t **)((char *)st + 0x54);
		gain_floor = *(int16_t **)((char *)st + 0x58);
		old_ps = *(int32_t **)((char *)st + 0x68);
		ps = *(int32_t **)((char *)st + 0x50);
		for (i = 0; i < n; i++) {
			int16_t g;
			int16_t p;
			int16_t bark;

			prior_ratio = run_pdiv32_16((int32_t)prior[i] << 15,
						(int32_t)prior[i] + 256);
			theta = run_mult16_32_p15(
				prior_ratio,
				2048 + ((int32_t)post[i] << 3));
			mm = run_hypergeom_gain(theta);
			g = (int16_t)run_min32(32767,
					   run_mult16_32_q15(prior_ratio, mm));
			bark = gain[i];
			if (bark < (int16_t)((g * 0x2aa0) >> 15))
				g = (int16_t)(bark * 3);
			gain[i] = g;
			tmp = run_mult16_16_p15(0x6666, run_mult16_16_q15(g, g));
			old_ps[i] = run_mult16_32_p15(tmp, ps[i]) +
				    run_mult16_32_p15(0x199a, old_ps[i]);
			if (gain[i] < gain_floor[i])
				gain[i] = gain_floor[i];
			p = gain2[i];
			tmp = (int16_t)(run_mult16_16_p15(
					       p, spx_sqrt((int32_t)gain[i]
							   << 15)) +
				       run_mult16_16_p15(
					       (int16_t)(32767 - p),
					       spx_sqrt((int32_t)gain_floor[i]
							<< 15)));
			gain2[i] = run_mult16_16_q15(tmp, tmp);
		}
	}

	gain2 = *(int16_t **)((char *)st + 0x54);
	if (*(int32_t *)((char *)st + 0x14) == 0 && nm > 0) {
		for (i = 0; i < nm; i++)
			gain2[i] = 32767;
	}

	ft = *(int16_t **)((char *)st + 0x4c);
	if (n > 1) {
		for (i = 1; i < n; i++) {
			ft[2 * i - 1] = run_mult16_16_p15(gain2[i], ft[2 * i - 1]);
			ft[2 * i] = run_mult16_16_p15(gain2[i], ft[2 * i]);
		}
	}
	ft[0] = run_mult16_16_p15(gain2[0], ft[0]);
	ft[n2 - 1] = run_mult16_16_p15(gain2[n - 1], ft[n2 - 1]);

	frame = *(int16_t **)((char *)st + 0x48);
	g_sd_nr_fft->ifft(*(void **)((char *)st + 0x124), ft, frame);

	shift = *(int32_t *)((char *)st + 0x128);
	if (shift > 0 && n2 > 0) {
		int32_t rnd = 1 << (shift - 1);

		for (i = 0; i < n2; i++)
			frame[i] = (int16_t)(((int32_t)frame[i] + rnd) >> shift);
	} else if (shift < 0 && n2 > 0) {
		shift = -shift;
		for (i = 0; i < n2; i++)
			frame[i] = run_sat16((int32_t)frame[i] << shift);
	}

	if (*(void **)((char *)st + 0xa0) != 0 &&
	    *(int32_t *)((char *)st + 0x118) > 1) {
		int16_t *dump_frame;
		int16_t *dump_out;

		dump_frame = *(int16_t **)((char *)st + 0xa4);
		window = *(int16_t **)((char *)st + 0x5c);
		frame = *(int16_t **)((char *)st + 0x48);
		if (n2 > 0) {
			for (i = 0; i < n2; i++)
				dump_frame[i] = (int16_t)(((int32_t)window[i] *
							   (int32_t)frame[i]) >>
							  15);
		}
		dump_out = *(int16_t **)((char *)st + 0xa8);
		if (n3 > 0) {
			for (i = 0; i < n3; i++)
				x[i] = run_sat16((int32_t)dump_out[i] +
					     (int32_t)dump_frame[i]);
		}
		if (n4 > 0) {
			for (i = 0; i < n4; i++)
				x[n3 + i] = dump_frame[n3 + i];
		}
		memcpy(dump_out, dump_frame + *(int32_t *)st,
		       (size_t)n3 << 1);
		echo_core_dump_internal(0x01000050, *(int32_t *)st << 1, x,
					*(void **)((char *)st + 0xa0));
	}

	*(int32_t *)((char *)st + 0xf4) = 0;
	if (*(int32_t *)((char *)st + 0xac) != 0) {
		frame = *(int16_t **)((char *)st + 0x48);
		*((uint8_t *)st + 0xf4) |= 1;
		energy = mdf_inner_prod(frame, frame, *(int32_t *)st);
		echo_state = *(void **)((char *)st + 0x34);
		frame_info = 0;
		if (echo_state != 0) {
			aec_entry = *(void ***)((char *)st + 0x38);
			frame_info = ((void *(*)(void *))aec_entry[5])(
				echo_state);
		}
		if (frame_info != 0) {
			uint8_t far_flags = *((uint8_t *)frame_info + 8);

			if ((far_flags & 4) != 0) {
				flags = *((uint8_t *)st + 0xf4);
				flags = (uint8_t)((flags & 0xc3) | 0x2c);
				*((uint8_t *)st + 0xf4) = flags;
				*(int16_t *)((char *)st + 0xe6) = 6;
			} else {
				int32_t far_e = *(int32_t *)((char *)frame_info +
							     4);
				int16_t hang =
					*(int16_t *)((char *)st + 0xe6);

				if (far_e > g_agc_far_thresh_present ||
				    hang != 0) {
					int32_t thresh;
					int32_t near_th;

					flags = *((uint8_t *)st + 0xf4);
					flags = (uint8_t)((flags & ~0x40) |
							  ((far_flags & 1)
							   << 6));
					*((uint8_t *)st + 0xf4) = flags;
					thresh = g_agc_far_thresh_strong;
					if ((far_flags & 1) == 0)
						thresh >>= 3;
					if (thresh < far_e) {
						*((uint8_t *)st + 0xf4) |= 4;
						*(int16_t *)((char *)st +
							     0xe6) = 6;
						near_th = *(int32_t *)((char *)st +
								       0xe8);
					} else if (hang == 0) {
						near_th = *(int32_t *)((char *)st +
								       0xe8) >>
							  4;
					} else {
						*(int16_t *)((char *)st +
							     0xe6) =
							(int16_t)(hang - 1);
						near_th = *(int32_t *)((char *)st +
								       0xe8);
					}
					if (near_th < energy) {
						*((uint8_t *)st + 0xf4) |= 8;
						if ((far_flags & 1) != 0) {
							flags = *((uint8_t *)st +
								  0xf4);
							flags = (uint8_t)((flags &
									   ~0x20) |
									  0x10);
							*((uint8_t *)st +
							  0xf4) = flags;
							speex_compute_agc(
								st, pframe);
						} else {
							flags = *((uint8_t *)st +
								  0xf4);
							if ((flags & 4) != 0) {
								int32_t v;

								v = *(int32_t *)
									frame_info;
								v = v - ((uint32_t)v >>
									 31);
								v ^= v >> 31;
								if (*(int32_t *)((char *)st +
										 0xf0) <
								    v)
									*(int16_t *)((char *)st +
										     0xe6) =
										6;
							}
							if (*(int16_t *)((char *)st +
									 0xe6) ==
							    0) {
								flags = *((uint8_t *)st +
									  0xf4);
								flags = (uint8_t)((flags &
										   ~0x20) |
										  0x10);
								*((uint8_t *)st +
								  0xf4) = flags;
								speex_compute_agc(
									st,
									pframe);
							} else {
								flags = *((uint8_t *)st +
									  0xf4);
								flags = (uint8_t)((flags &
										   ~0x10) |
										  0x20);
								*((uint8_t *)st +
								  0xf4) = flags;
							}
						}
					} else {
						flags = *((uint8_t *)st + 0xf4);
						flags = (uint8_t)((flags & 0xd7) |
								  0x10);
						*((uint8_t *)st + 0xf4) = flags;
					}
				}
			}
		}
		flags = *((uint8_t *)st + 0xf4);
		if ((flags & 0x30) == 0) {
			if (energy < *(int32_t *)((char *)st + 0xec))
				*((uint8_t *)st + 0xf4) = (uint8_t)(flags & ~8);
			else {
				*((uint8_t *)st + 0xf4) = (uint8_t)(flags | 8);
				speex_compute_agc(st, pframe);
			}
		}
		*(int32_t *)((char *)st + 0xf8) = energy;
		*(int32_t *)((char *)st + 0xfc) =
			*(int32_t *)((char *)st + 0xb4);
		if (*(int32_t *)((char *)st + 0x18) != 0) {
			*((uint8_t *)st + 0xf4) |= 2;
		} else {
			flags = *((uint8_t *)st + 0xf4);
			applied = (int16_t)*(int32_t *)((char *)st + 0xdc);
			hold = *(uint16_t *)((char *)st + 0xe4);
			if ((flags & 0x30) == 0) {
				if ((flags & 8) != 0) {
					*(uint16_t *)((char *)st + 0xe4) = 0;
					*(int32_t *)((char *)st + 0xdc) =
						*(int32_t *)((char *)st + 0xfc);
				} else if (hold > 20) {
					int32_t floor_g;
					int32_t cur;

					cur = *(int32_t *)((char *)st + 0xdc);
					floor_g = *(int32_t *)((char *)st +
							       0xe0);
					cur = run_mult16_32_q15(0x7eb8, cur);
					if (floor_g > cur)
						cur = floor_g;
					*(int32_t *)((char *)st + 0xdc) = cur;
				} else {
					*(uint16_t *)((char *)st + 0xe4) =
						(uint16_t)(hold + 1);
				}
			} else if ((flags & 8) != 0) {
				*(uint16_t *)((char *)st + 0xe4) = 0;
				if ((flags & 0x30) == 0x20) {
					if (energy >
					    *(int32_t *)((char *)st + 0xe8)) {
						int32_t ratio;
						int32_t cap;
						int32_t cur;

						ratio = run_div32_32(
							*(int32_t *)((char *)st +
								     0xe8)
								<< 5,
							energy);
						cur = *(int32_t *)((char *)st +
								   0xdc);
						cap = (int32_t)(((int64_t)cur *
								 0x40a4) >>
								14);
						if (cap < ratio)
							ratio = cap;
						if (*(int32_t *)((char *)st +
								 0xe0) < ratio)
							ratio = *(int32_t *)((char *)st +
									     0xe0);
						*(int32_t *)((char *)st +
							     0xdc) = ratio;
					}
				} else if ((flags & 0x30) == 0x10) {
					int32_t cur;

					cur = *(int32_t *)((char *)st + 0xdc);
					if ((flags & 0x40) != 0 &&
					    (uint32_t)cur <= 0xfe) {
						cur = (cur << 5) >> 4;
						if (cur < 0x19)
							cur = 0x19;
						if (cur > 0xfe)
							cur = 0xff;
					} else {
						/* the AGC gain, saved at +0xfc */
						cur = *(int32_t *)((char *)st +
								   0xfc);
					}
					*(int32_t *)((char *)st + 0xdc) = cur;
				}
			} else if ((flags & 4) != 0) {
				int32_t cur;
				int32_t floor_g;

				cur = *(int32_t *)((char *)st + 0xdc);
				floor_g = *(int32_t *)((char *)st + 0xe0);
				cur = run_mult16_32_q15(0x6666, cur);
				if (floor_g > cur)
					cur = floor_g;
				*(int32_t *)((char *)st + 0xdc) = cur;
			} else if (hold > 125) {
				int32_t cur;
				int32_t floor_g;

				cur = *(int32_t *)((char *)st + 0xdc);
				floor_g = *(int32_t *)((char *)st + 0xe0);
				cur = run_mult16_32_q15(0x7eb8, cur);
				if (floor_g > cur)
					cur = floor_g;
				*(int32_t *)((char *)st + 0xdc) = cur;
			} else {
				*(uint16_t *)((char *)st + 0xe4) =
					(uint16_t)(hold + 1);
			}
			applied = (int16_t)*(int32_t *)((char *)st + 0xdc);
			frame = *(int16_t **)((char *)st + 0x48);
			if (n2 > 0) {
				for (i = 0; i < n2; i++)
					frame[i] = run_sat16(
						(int32_t)(((int64_t)frame[i] *
							   applied) >>
							  8));
			}
		}
	}

	frame = *(int16_t **)((char *)st + 0x48);
	window = *(int16_t **)((char *)st + 0x5c);
	if (n2 > 0) {
		for (i = 0; i < n2; i++)
			frame[i] = (int16_t)(((int32_t)window[i] *
					      (int32_t)frame[i]) >>
					     15);
	}

	outbuf = *(int16_t **)((char *)st + 0x9c);
	if (n3 > 0) {
		for (i = 0; i < n3; i++)
			x[i] = run_sat16((int32_t)outbuf[i] + (int32_t)frame[i]);
	}
	if (n4 > 0) {
		for (i = 0; i < n4; i++)
			x[n3 + i] = frame[n3 + i];
	}

	lookahead = *(int8_t *)((char *)st + 0x114);
	if (lookahead > 0) {
		int nbytes_f = *(int32_t *)st << 1;
		int *sdbuf = (int *)((char *)st + 0x104);
		int8_t state_l = *(int8_t *)((char *)st + 0x117);

		echo_state = *(void **)((char *)st + 0x34);
		if (echo_state != 0) {
			aec_entry = *(void ***)((char *)st + 0x38);
			frame_info = ((void *(*)(void *))aec_entry[5])(
				echo_state);
			if (state_l == 1) {
				if ((((uint8_t *)frame_info)[8] & 4) == 0) {
					*(int8_t *)((char *)st + 0x116) =
						*(int8_t *)((char *)st + 0x115);
					*(int8_t *)((char *)st + 0x117) = 2;
				}
				sdbuf_fill_zeros__1_2(sdbuf, nbytes_f, 1);
				sdbuf_read__1_2(sdbuf, x, nbytes_f, 1);
			} else if ((((uint8_t *)frame_info)[8] & 4) == 0) {
				if (state_l != 0) {
					if (state_l != 2)
						goto lookahead_play;
					if (*(int8_t *)((char *)st + 0x116) !=
					    0) {
						*(int8_t *)((char *)st +
							    0x116) -= 1;
						sdbuf_fill_zeros__1_2(
							sdbuf, nbytes_f, 1);
						sdbuf_read__1_2(sdbuf, x,
								nbytes_f, 1);
					} else {
						int16_t coeff = 0;

						*(int8_t *)((char *)st +
							    0x117) = 0;
						if (*(int32_t *)st > 0) {
							for (i = 0;
							     i < *(int32_t *)st;
							     i++) {
								x[i] = (int16_t)(((int32_t)coeff *
										  (int32_t)x[i]) >>
										 16);
								if (i + 1 <
								    *(int32_t *)st)
									coeff = agc_fadein_window128
										[i + 1];
							}
						}
						sdbuf_fill__1_2(sdbuf, x,
								nbytes_f, 1);
						sdbuf_read__1_2(sdbuf, x,
								nbytes_f, 1);
					}
				} else {
					sdbuf_fill__1_2(sdbuf, x, nbytes_f, 1);
					sdbuf_read__1_2(sdbuf, x, nbytes_f, 1);
				}
			} else {
				int nread;
				int16_t coeff = 0x7ffb;

				*(int8_t *)((char *)st + 0x117) = 1;
lookahead_play:
				nread = sdbuf_read__1_2(sdbuf, x, nbytes_f, 1);
				if (*(int32_t *)st > 0) {
					for (i = 0; i < *(int32_t *)st; i++) {
						x[i] = (int16_t)(((int32_t)x[i] *
								  (int32_t)coeff) >>
								 16);
						if (i + 1 < *(int32_t *)st)
							coeff = agc_fadein_window128
								[126 - i];
					}
				}
				sdbuf_clear__1_2(sdbuf);
				sdbuf_fill_zeros__1_2(
					sdbuf,
					*(int32_t *)st * lookahead * 2, 1);
				if (nread == 0)
					sdbuf_read__1_2(sdbuf, x, nbytes_f, 1);
			}
		}
	}

	memcpy(outbuf, frame + *(int32_t *)st, (size_t)n3 << 1);
	return *(int32_t *)((char *)st + 0x118) != 1;
}

/*
 * Stock is a 4-byte tail branch to aec_preprocess_run. Upstream
 * speex_preprocess also took an unused echo pointer; the ARM trampoline
 * forwards st and x only.
 */
int speex_preprocess(void *st, int16_t *x)
{
	return aec_preprocess_run(st, x);
}

int aec_get_agc_frame_context(void *state)
{
    return (int)((char *)state + 0xf4);
}

static int32_t estimate_mult16_32_q15(int16_t a, int32_t b)
{
	return (int32_t)((((int64_t)b << 1) * (int32_t)a) >> 16);
}

static int16_t estimate_mult16_16_q15(int16_t a, int16_t b)
{
	return (int16_t)(((int32_t)a * (int32_t)b) >> 15);
}

void speex_preprocess_estimate_update(void *st, int16_t *x)
{
	int n;
	int n3;
	int m;
	int i;
	int frame_size;
	int32_t *ps;
	int32_t *noise;
	int32_t *old_ps;
	int32_t *reverb_estimate;
	int32_t *update_prob;
	int16_t *window;
	int16_t *outbuf;
	int16_t reverb_decay;

	n = *(int32_t *)((char *)st + 4);
	*(int32_t *)((char *)st + 0x120) += 1;
	ps = *(int32_t **)((char *)st + 0x50);
	m = *(int32_t *)((char *)st + 0xc);
	frame_size = *(int32_t *)st;
	preprocess_analysis(st, x);
	update_noise_prob(st);

	n3 = 2 * n - frame_size;
	if (n > 2) {
		update_prob = *(int32_t **)((char *)st + 0x84);
		noise = *(int32_t **)((char *)st + 0x60);
		for (i = 1; i < n - 1; i++) {
			if (update_prob[i] == 0 ||
			    ps[i] < ((noise[i] + 64) >> 7)) {
				noise[i] = estimate_mult16_32_q15(0x799a, noise[i]) +
					   estimate_mult16_32_q15(0x666, ps[i] << 7);
			}
		}
	}

	if (n3 > 0) {
		window = *(int16_t **)((char *)st + 0x5c);
		outbuf = *(int16_t **)((char *)st + 0x9c);
		for (i = 0; i < n3; i++)
			outbuf[i] = estimate_mult16_16_q15(x[frame_size - n3 + i],
						  window[frame_size + i]);
	}

	if (n + m > 0) {
		old_ps = *(int32_t **)((char *)st + 0x68);
		for (i = 0; i < n + m; i++)
			old_ps[i] = ps[i];
	}

	if (n > 0) {
		reverb_estimate = *(int32_t **)((char *)st + 0x64);
		reverb_decay = *(int16_t *)((char *)st + 0x20);
		for (i = 0; i < n; i++)
			reverb_estimate[i] = estimate_mult16_32_q15(reverb_decay,
							   reverb_estimate[i]);
	}
}

/*
 * Anyka differences from upstream speex_preprocess_ctl:
 * - AGC requests 2/3/6/7/30 are implemented in this fixed-point build
 * - request 6 clamps 0 to 1 and unsigned values above 32768 to 32768
 * - request 30 stores max_gain as *ptr * 255
 * - SET_ECHO_STATE also stores get_filter_type_logInfo(0x14)+0x24 at +0x38
 *   and zeros residual echo at +0x8c when the echo state is NULL
 * - requests 50-53 are Anyka AGC extras (min-gain, sensitivity, lookahead)
 * - request 53 stores the lookahead buffer size as a byte at +0x100
 * Remaining: names of +0xa0/+0xa4/+0xa8/+0xe0/+0xec follow ctl/run use.
 */
static int16_t preprocess_div32_16(int32_t num, int16_t den)
{
	uint32_t sign;
	uint32_t abs_num;
	uint32_t abs_den;
	uint32_t quot;

	sign = (uint32_t)(int32_t)den ^ (uint32_t)num;
	abs_den = den < 0 ? (uint32_t)(-(int32_t)den) : (uint32_t)(int32_t)den;
	abs_num = num < 0 ? (uint32_t)(-num) : (uint32_t)num;
	quot = udiv_32by32_arm9e(abs_den, abs_num);
	if (sign & 0x80000000u)
		return (int16_t)(-(int32_t)quot);
	return (int16_t)quot;
}

static int32_t preprocess_neg_abs(int32_t x)
{
	int32_t a;

	a = x - (int32_t)((uint32_t)x >> 31);
	a ^= a >> 31;
	return -a;
}

int aec_preprocess_ctl(void *state, int request, void *ptr)
{
	char *st = state;
	int32_t *iptr = ptr;
	int32_t val;
	int32_t i;
	int32_t n;
	int32_t frame_ms;
	int32_t lookahead_frames;
	int32_t fadeout_frames;
	int16_t q15;
	void (*printf_cb)(const char *, ...);
	void (*free_cb)(void *);
	int *sdbuf;
	int size;

	switch (request) {
	case 0:
		*(int32_t *)(st + 0x14) = *iptr;
		return 0;
	case 1:
		*iptr = *(int32_t *)(st + 0x14);
		return 0;
	case 2:
		*(int32_t *)(st + 0xac) = *iptr;
		return 0;
	case 3:
		*iptr = *(int32_t *)(st + 0xac);
		return 0;
	case 4:
		*(int32_t *)(st + 0x18) = *iptr;
		return 0;
	case 5:
		*iptr = *(int32_t *)(st + 0x18);
		return 0;
	case 6:
		val = *iptr;
		if (val == 0) {
			*(int32_t *)(st + 0xb0) = 1;
			return 0;
		}
		if ((uint32_t)val > 32768)
			val = 32768;
		*(int32_t *)(st + 0xb0) = val;
		return 0;
	case 7:
		*iptr = *(int32_t *)(st + 0xb0);
		return 0;
	case 8:
		*(int32_t *)(st + 0x1c) = *iptr;
		n = *(int32_t *)(st + 4);
		if (n > 0) {
			int32_t *reverb = *(int32_t **)(st + 0x64);

			for (i = 0; i < n; i++)
				reverb[i] = 0;
		}
		return 0;
	case 9:
		*iptr = *(int32_t *)(st + 0x1c);
		return 0;
	case 10:
	case 11:
	case 12:
	case 13:
		return 0;
	case 14:
		val = *iptr;
		if (val < 0)
			val = 0;
		if (val > 100)
			val = 100;
		*iptr = val;
		*(int16_t *)(st + 0x22) = preprocess_div32_16(val * 32767, 100);
		return 0;
	case 15:
		q15 = *(int16_t *)(st + 0x22);
		*iptr = ((int32_t)q15 * 25) >> 13;
		return 0;
	case 16:
		val = *iptr;
		if (val < 0)
			val = 0;
		if (val > 100)
			val = 100;
		*iptr = val;
		*(int16_t *)(st + 0x24) = preprocess_div32_16(val * 32767, 100);
		return 0;
	case 17:
		q15 = *(int16_t *)(st + 0x24);
		*iptr = ((int32_t)q15 * 25) >> 13;
		return 0;
	case 18:
		*(int32_t *)(st + 0x28) = preprocess_neg_abs(*iptr);
		return 0;
	case 19:
		*iptr = *(int32_t *)(st + 0x28);
		return 0;
	case 20:
		*(int32_t *)(st + 0x2c) = preprocess_neg_abs(*iptr);
		return 0;
	case 21:
		*iptr = *(int32_t *)(st + 0x2c);
		return 0;
	case 22:
		*(int32_t *)(st + 0x30) = preprocess_neg_abs(*iptr);
		return 0;
	case 23:
		*iptr = *(int32_t *)(st + 0x30);
		return 0;
	case 24:
		*(void **)(st + 0x34) = ptr;
		if (ptr == 0) {
			n = *(int32_t *)(st + 0xc) + *(int32_t *)(st + 4);
			if (n > 0) {
				int32_t *echo = *(int32_t **)(st + 0x8c);

				for (i = 0; i < n; i++)
					echo[i] = 0;
			}
		}
		*(void **)(st + 0x38) =
			(char *)get_filter_type_logInfo(0x14) + 0x24;
		return 0;
	case 25:
		*iptr = *(int32_t *)(st + 0x34);
		return 0;
	case 30:
		*(int32_t *)(st + 0xb8) = *iptr * 255;
		return 0;
	case 37:
	case 41:
		*iptr = *(int32_t *)(st + 4);
		return 0;
	case 39:
		n = *(int32_t *)(st + 4);
		if (n > 0) {
			int32_t *ps = *(int32_t **)(st + 0x50);

			for (i = 0; i < n; i++)
				iptr[i] = ps[i];
		}
		return 0;
	case 43:
		n = *(int32_t *)(st + 4);
		if (n > 0) {
			int32_t *noise = *(int32_t **)(st + 0x60);

			for (i = 0; i < n; i++)
				iptr[i] = (noise[i] + 64) >> 7;
		}
		return 0;
	case 45:
		q15 = *(int16_t *)(st + 0x3c);
		*iptr = ((int32_t)q15 * 25) >> 13;
		return 0;
	case 50:
		*(int32_t *)(st + 0xe0) = (int32_t)((uint32_t)*iptr >> 2);
		return 0;
	case 51:
		val = *iptr;
		if (val >= 100)
			val = 100;
		*(int32_t *)(st + 0xec) =
			(*(int32_t *)(st + 0xe8) * (100 - val)) / 100;
		return 0;
	case 52:
		val = *iptr;
		*(int32_t *)(st + 0xa0) = val;
		if (val == 0) {
			if (*(void **)(st + 0xa4) != 0) {
				free_cb = (void (*)(void *))((uintptr_t *)g_sdlib_cb_V2_2)[1];
				free_cb(*(void **)(st + 0xa4));
				*(void **)(st + 0xa4) = 0;
			}
			if (*(void **)(st + 0xa8) != 0) {
				free_cb = (void (*)(void *))((uintptr_t *)g_sdlib_cb_V2_2)[1];
				free_cb(*(void **)(st + 0xa8));
				*(void **)(st + 0xa8) = 0;
			}
			return 0;
		}
		n = *(int32_t *)(st + 4);
		if (*(void **)(st + 0xa4) == 0)
			*(void **)(st + 0xa4) = speex_alloc(n << 2);
		if (*(void **)(st + 0xa8) == 0)
			*(void **)(st + 0xa8) =
				speex_alloc((n * 2 - *(int32_t *)st) * 2);
		return 0;
	case 53:
		frame_ms = __aeabi_idiv(*(int32_t *)st * 1000,
					*(int32_t *)(st + 8));
		lookahead_frames = __aeabi_idiv(frame_ms + agc_lookahead_time - 1,
						frame_ms);
		fadeout_frames = __aeabi_idiv(agc_far_fadeout_time + frame_ms - 1,
					      frame_ms);
		if ((sdfilter_global_zone_mask & 0x10) != 0) {
			printf_cb = (void (*)(const char *, ...))
				((uintptr_t *)g_sdlib_cb_V2_2)[2];
			printf_cb("##\t lookahead_time   = %d\n",
				  (int)agc_lookahead_time);
			printf_cb = (void (*)(const char *, ...))
				((uintptr_t *)g_sdlib_cb_V2_2)[2];
			printf_cb("##\t far_fadeout_time = %d\n",
				  (int)agc_far_fadeout_time);
		}
		sdbuf = (int *)(st + 0x104);
		if (*(unsigned char *)(st + 0x100) != 0) {
			sdbuf_clear__1_2(sdbuf);
			sdbuf_fill_zeros__1_2(
				sdbuf,
				*(int32_t *)st *
					(int)*(signed char *)(st + 0x114) * 2,
				1);
		}
		if (lookahead_frames != (int)*(signed char *)(st + 0x114)) {
			sdbuf_destroy__1_2(sdbuf, (void **)g_sdlib_cb_V2_2);
			if (lookahead_frames > 0) {
				size = *(int32_t *)st * (lookahead_frames + 2) * 2;
				/* stock stores only the low byte of the size */
				*(unsigned char *)(st + 0x100) =
					(unsigned char)size;
				*(signed char *)(st + 0x114) =
					(signed char)lookahead_frames;
				sdbuf_init__1_2(sdbuf, size,
						(void **)g_sdlib_cb_V2_2);
				sdbuf_fill_zeros__1_2(
					sdbuf,
					lookahead_frames * *(int32_t *)st * 2,
					1);
			} else {
				*(signed char *)(st + 0x114) = 0;
				*(unsigned char *)(st + 0x100) = 0;
			}
		}
		*(signed char *)(st + 0x115) = (signed char)fadeout_frames;
		*(unsigned char *)(st + 0x116) = 0;
		return 0;
	default:
		if ((sdfilter_global_zone_mask & 2) != 0) {
			printf_cb = (void (*)(const char *, ...))
				((uintptr_t *)g_sdlib_cb_V2_2)[2];
			printf_cb("## warning: %s %d\n",
				  "Unknown aec_preprocess_ctl request: ",
				  request);
		}
		return -1;
	}
}

/* hidden in the stock object */
__asm__(".hidden aec_preprocess_state_init");
__asm__(".hidden aec_preprocess_state_destroy");
__asm__(".hidden aec_preprocess_run");
__asm__(".hidden speex_preprocess");
__asm__(".hidden aec_get_agc_frame_context");
__asm__(".hidden speex_preprocess_estimate_update");
__asm__(".hidden aec_preprocess_ctl");
__asm__(".hidden g_sd_nr_fft");
__asm__(".hidden g_agc_far_thresh_strong");
__asm__(".hidden g_agc_far_thresh_present");
__asm__(".hidden agc_far_fadeout_time");
__asm__(".hidden agc_lookahead_time");
