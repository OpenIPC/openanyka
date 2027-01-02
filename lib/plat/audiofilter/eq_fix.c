// SPDX-License-Identifier: MIT
/* libakaudiofilter/eq_fix.c: reconstructed from the machine code of Anyka's AK3918AV130
 * libakaudiofilter, which is published without its source.
 */
#include <stdint.h>
#include <math.h>
#include <string.h>

int _AK_EQ_GetTimeDesc(void *band, void *desc, int sample_rate);
int _AK_EQ_checkSetting(void *band, int sample_rate);
void _AK_EQ_ParamUpdate(void *filter, void *eq);
int _AK_EQ_ParamSave(void *param, void *eq);
int _AK_EQ_Freqz(void *filter, int chan);

extern uintptr_t **g_sdlib_cb_V2_2;
extern uint32_t sdfilter_global_zone_mask;
extern int _AK_EQ_GetTimeDesc(void *band, void *desc, int sample_rate);
extern int _AK_EQ_checkSetting(void *band, int sample_rate);
static const unsigned char StockEQSettings[];
static const char *const eq_type_name[];
extern unsigned int __aeabi_uidiv(unsigned int numerator, unsigned int denominator);

/* SDK eq_fix.o: data, in the stock object's order */
static const unsigned char StockEQSettings[756] = {
	0, 0, 0, 0, 31, 0, 0, 0,
	62, 0, 0, 0, 125, 0, 0, 0,
	250, 0, 0, 0, 244, 1, 0, 0,
	232, 3, 0, 0, 208, 7, 0, 0,
	160, 15, 0, 0, 64, 31, 0, 0,
	128, 62, 0, 0, 0, 0, 0, 0,
	0, 0, 0, 0, 0, 0, 0, 0,
	0, 0, 0, 0, 0, 0, 0, 0,
	0, 0, 0, 0, 0, 0, 0, 0,
	0, 0, 0, 0, 0, 0, 0, 0,
	0, 0, 0, 0, 0, 0, 0, 0,
	0, 0, 0, 0, 0, 0, 0, 0,
	0, 0, 0, 0, 0, 0, 0, 0,
	0, 0, 0, 0, 3, 0, 0, 0,
	31, 0, 0, 0, 62, 0, 0, 0,
	125, 0, 0, 0, 250, 0, 0, 0,
	188, 2, 0, 0, 232, 3, 0, 0,
	208, 7, 0, 0, 136, 19, 0, 0,
	64, 31, 0, 0, 128, 62, 0, 0,
	0, 0, 0, 24, 0, 0, 0, 0,
	0, 244, 0, 0, 0, 0, 0, 32,
	0, 0, 0, 0, 0, 0, 51, 1,
	0, 0, 0, 0, 51, 1, 0, 0,
	0, 0, 51, 1, 0, 0, 0, 0,
	5, 0, 5, 0, 5, 0, 5, 0,
	5, 0, 5, 0, 5, 0, 5, 0,
	5, 0, 5, 0, 0, 248, 255, 255,
	3, 0, 0, 0, 31, 0, 0, 0,
	62, 0, 0, 0, 125, 0, 0, 0,
	250, 0, 0, 0, 244, 1, 0, 0,
	232, 3, 0, 0, 208, 7, 0, 0,
	160, 15, 0, 0, 64, 31, 0, 0,
	128, 62, 0, 0, 0, 16, 0, 16,
	0, 0, 0, 0, 0, 0, 0, 0,
	0, 0, 0, 40, 0, 0, 0, 0,
	0, 2, 0, 2, 0, 0, 0, 0,
	0, 0, 0, 0, 0, 0, 153, 1,
	0, 0, 0, 0, 5, 0, 5, 0,
	5, 0, 5, 0, 5, 0, 5, 0,
	5, 0, 5, 0, 5, 0, 5, 0,
	0, 240, 255, 255, 2, 0, 0, 0,
	31, 0, 0, 0, 62, 0, 0, 0,
	125, 0, 0, 0, 250, 0, 0, 0,
	244, 1, 0, 0, 232, 3, 0, 0,
	208, 7, 0, 0, 160, 15, 0, 0,
	64, 31, 0, 0, 128, 62, 0, 0,
	0, 0, 0, 0, 0, 0, 0, 0,
	0, 0, 0, 32, 0, 32, 0, 0,
	0, 0, 0, 0, 0, 0, 0, 0,
	0, 0, 0, 0, 0, 0, 51, 1,
	51, 1, 0, 0, 0, 0, 0, 0,
	5, 0, 5, 0, 5, 0, 5, 0,
	5, 0, 5, 0, 5, 0, 5, 0,
	5, 0, 5, 0, 0, 216, 255, 255,
	5, 0, 0, 0, 31, 0, 0, 0,
	62, 0, 0, 0, 125, 0, 0, 0,
	250, 0, 0, 0, 188, 2, 0, 0,
	232, 3, 0, 0, 208, 7, 0, 0,
	136, 19, 0, 0, 64, 31, 0, 0,
	128, 62, 0, 0, 0, 16, 0, 24,
	0, 16, 0, 0, 0, 244, 0, 0,
	0, 0, 0, 32, 0, 0, 0, 0,
	0, 2, 0, 2, 0, 2, 0, 0,
	51, 1, 0, 0, 0, 0, 51, 1,
	0, 0, 0, 0, 5, 0, 5, 0,
	5, 0, 5, 0, 5, 0, 5, 0,
	5, 0, 5, 0, 5, 0, 5, 0,
	0, 236, 255, 255, 1, 0, 0, 0,
	31, 0, 0, 0, 62, 0, 0, 0,
	125, 0, 0, 0, 250, 0, 0, 0,
	244, 1, 0, 0, 232, 3, 0, 0,
	208, 7, 0, 0, 160, 15, 0, 0,
	64, 31, 0, 0, 128, 62, 0, 0,
	0, 0, 0, 0, 0, 40, 0, 0,
	0, 0, 0, 0, 0, 0, 0, 0,
	0, 0, 0, 0, 0, 0, 0, 0,
	51, 3, 0, 0, 0, 0, 0, 0,
	0, 0, 0, 0, 0, 0, 0, 0,
	4, 0, 5, 0, 4, 0, 5, 0,
	5, 0, 5, 0, 5, 0, 5, 0,
	0, 0, 0, 0, 0, 248, 255, 255,
	4, 0, 0, 0, 31, 0, 0, 0,
	62, 0, 0, 0, 125, 0, 0, 0,
	250, 0, 0, 0, 244, 1, 0, 0,
	232, 3, 0, 0, 208, 7, 0, 0,
	160, 15, 0, 0, 64, 31, 0, 0,
	128, 62, 0, 0, 0, 0, 0, 244,
	0, 244, 0, 0, 0, 32, 0, 32,
	0, 0, 0, 0, 0, 0, 0, 0,
	0, 0, 0, 2, 0, 2, 0, 0,
	51, 1, 51, 1, 0, 0, 0, 0,
	0, 0, 0, 0, 5, 0, 5, 0,
	5, 0, 5, 0, 5, 0, 5, 0,
	5, 0, 5, 0, 5, 0, 5, 0,
	0, 216, 255, 255
};
static const char *const eq_type_name[6] = { "none", "hpf", "lpf", "hsf", "lsf", "pf1" };

/*
 * Build one biquad time descriptor from an EQ band.
 * band words: type, fc, Q, gain. Q and gain are Q10 values divided by
 * 1023.0. Types follow eq_type_name: 1 hpf, 2 lpf, 3 hsf, 4 lsf, 5 pf1.
 * Shelf/peak A is 10^(gain/40). Output is Q28 b0,b1,b2,-a1,-a2 after
 * dividing by a0. Null pointers return 0xffff; success returns 0.
 *
 * Remaining: none beyond ordinary libm rounding of sin/cos/pow/sqrt.
 */
int _AK_EQ_GetTimeDesc(void *band, void *desc, int sample_rate)
{
	int32_t *out;
	uint32_t type;
	double q;
	double gain_db;
	double w0;
	double cos_w0;
	double a0;
	double a1;
	double a2;
	double b0;
	double b1;
	double b2;

	if (desc == 0 || band == 0)
		return 0xffff;

	out = (int32_t *)desc;
	q = (double)*(int32_t *)((char *)band + 8) / 1023.0;
	gain_db = (double)*(int32_t *)((char *)band + 12) / 1023.0;
	w0 = (double)*(uint32_t *)((char *)band + 4) * 6.283185307179586;
	w0 = w0 / (double)(unsigned int)sample_rate;
	cos_w0 = cos(w0);
	type = *(uint32_t *)band;

	if (type == 1) {
		double alpha;
		double one_plus_cos;

		alpha = (sin(w0) + sin(w0)) / (q * 4.0);
		a0 = alpha + 1.0;
		a1 = cos_w0 * -2.0;
		a2 = 1.0 - alpha;
		one_plus_cos = cos_w0 + 1.0;
		b1 = -one_plus_cos;
		b0 = one_plus_cos * 0.5;
		b2 = b0;
	} else if (type == 2) {
		double alpha;

		alpha = (sin(w0) + sin(w0)) / (q * 4.0);
		a0 = alpha + 1.0;
		a1 = cos_w0 * -2.0;
		a2 = 1.0 - alpha;
		b1 = 1.0 - cos_w0;
		b0 = b1 * 0.5;
		b2 = b0;
	} else if (type == 4) {
		double A;
		double beta;
		double Am1;
		double Ap1;
		double Am1_cos;
		double Ap1_cos;
		double sum;
		double tmp;

		A = pow(10.0, gain_db * 0.025);
		beta = (sin(w0) * sqrt(A)) / q;
		Am1 = A - 1.0;
		Am1_cos = cos_w0 * Am1;
		Ap1 = A + 1.0;
		Ap1_cos = cos_w0 * Ap1;
		sum = Am1_cos + Ap1;
		a0 = beta + sum;
		a1 = (Am1 + Ap1_cos) * -2.0;
		a2 = sum - beta;
		tmp = Ap1 - Am1_cos;
		b0 = A * (beta + tmp);
		b1 = (A + A) * (Am1 - Ap1_cos);
		b2 = A * (tmp - beta);
	} else if (type == 5) {
		double A;
		double alpha;
		double alpha_over_A;
		double A_alpha;

		A = pow(10.0, gain_db * 0.025);
		alpha = (sin(w0) + sin(w0)) / (q * 4.0);
		alpha_over_A = alpha / A;
		a0 = alpha_over_A + 1.0;
		a1 = cos_w0 * -2.0;
		a2 = 1.0 - alpha_over_A;
		A_alpha = A * alpha;
		b0 = A_alpha + 1.0;
		b2 = 1.0 - A_alpha;
		b1 = a1;
	} else if (type == 3) {
		double A;
		double beta;
		double Am1;
		double Ap1;
		double Am1_cos;
		double Ap1_cos;
		double diff;
		double sum;
		double half_a1;

		A = pow(10.0, gain_db * 0.025);
		beta = (sin(w0) * sqrt(A)) / q;
		Am1 = A - 1.0;
		Am1_cos = cos_w0 * Am1;
		Ap1 = A + 1.0;
		Ap1_cos = cos_w0 * Ap1;
		diff = Ap1 - Am1_cos;
		a0 = beta + diff;
		half_a1 = Am1 - Ap1_cos;
		a1 = half_a1 + half_a1;
		a2 = diff - beta;
		sum = Am1_cos + Ap1;
		b0 = A * (beta + sum);
		b1 = (A * -2.0) * (Am1 + Ap1_cos);
		b2 = A * (sum - beta);
	} else {
		b2 = 0.0;
		b1 = 0.0;
		b0 = 0.0;
		a2 = 0.0;
		a1 = 0.0;
		a0 = 1.0;
	}

	out[3] = (int32_t)((-(a1 / a0)) * 268435456.0);
	out[4] = (int32_t)((-(a2 / a0)) * 268435456.0);
	out[0] = (int32_t)((b0 / a0) * 268435456.0);
	out[1] = (int32_t)((b1 / a0) * 268435456.0);
	out[2] = (int32_t)((b2 / a0) * 268435456.0);
	return 0;
}

int _AK_EQ_checkSetting(void *band, int sample_rate)
{
	uint32_t fc;
	uint32_t type;
	void (*printf_cb)(const char *, ...);

	fc = *(uint32_t *)((char *)band + 4);
	if (fc > 19 &&
	    !((double)fc > (double)(sample_rate / 2) / 1.2)) {
		type = *(uint32_t *)band;
		if (*(int32_t *)((char *)band + 12) == 0 && type - 1 > 1) {
			if ((sdfilter_global_zone_mask & 2) == 0)
				return 0;
			printf_cb = (void (*)(const char *, ...))((uintptr_t *)g_sdlib_cb_V2_2)[2];
			printf_cb("## WARN: gain=0, eq fc(%d) is skipped\n", fc);
			return 0;
		}
		if (*(int32_t *)((char *)band + 8) == 0)
			*(int32_t *)((char *)band + 8) = 0x400;
		if (type - 1 <= 4)
			return 1;
		if ((sdfilter_global_zone_mask & 2) == 0)
			return 0;
		printf_cb = (void (*)(const char *, ...))((uintptr_t *)g_sdlib_cb_V2_2)[2];
		/* stock passes only the format string; %d is left unfilled */
		printf_cb("## WARN: eq fc(%d) has wrong type\n");
		return 0;
	}
	if (fc == 0)
		return 0;
	if ((sdfilter_global_zone_mask & 2) == 0)
		return 0;
	printf_cb = (void (*)(const char *, ...))((uintptr_t *)g_sdlib_cb_V2_2)[2];
	printf_cb("## WARN: eq fc(%d) is invalid!\n", fc);
	return 0;
}

/*
 * Apply a pending EQ update. Flag 1 rebuilds time descriptors from the
 * saved bands and converts preGain at +0x226 from Q10 dB to linear Q10
 * gain; stock divides by 1023.0 rather than 1024.0. Flag 2 copies a
 * 0xd8-byte time-parameter block from +0x2cc. Remaining: none beyond
 * ordinary libm rounding of pow.
 */
void _AK_EQ_ParamUpdate(void *filter, void *eq)
{
	void (*printf_cb)(const char *, ...);
	int flag;
	int nvalid;
	int i;
	int16_t preGain;
	double db;
	void *peq;
	void *band;
	void *desc;

	flag = *(int *)((char *)eq + 0x21c);
	*(int *)((char *)eq + 0x21c) = 0;
	if (*(int *)((char *)eq + 0x218) == 0) {
		memset((char *)eq + 4, 0, 0xa0);
		memset((char *)eq + 0xa4, 0, 0xa0);
	}
	if (flag == 2) {
		peq = *(void **)((char *)eq + 0x2cc);
		*((unsigned char *)eq) = (unsigned char)*(int *)peq;
		*(int *)((char *)eq + 0x220) = *(int *)((char *)peq + 8);
		*(int *)((char *)eq + 0x218) = *(int *)((char *)peq + 12);
		*(int16_t *)(*(char **)((char *)filter + 0x18) + 4) =
			(int16_t)*(int *)((char *)peq + 4);
		memcpy((char *)eq + 0x144, (char *)peq + 16,
		       (unsigned int)*(int *)((char *)peq + 12) * 0x14);
	} else if (flag == 1) {
		nvalid = *(int *)((char *)eq + 0x2c8);
		if (nvalid != 0) {
			band = (char *)eq + 0x228;
			desc = (char *)eq + 0x144;
			i = 0;
			do {
				_AK_EQ_GetTimeDesc(band, desc,
						   *(int *)((char *)filter + 0x10));
				i = i + 1;
				nvalid = *(int *)((char *)eq + 0x2c8);
				band = (char *)band + 16;
				desc = (char *)desc + 20;
			} while ((unsigned int)i < (unsigned int)nvalid);
		}
		*(int *)((char *)eq + 0x218) = nvalid;
		preGain = *(int16_t *)((char *)eq + 0x226);
		db = (double)preGain / 1023.0;
		db = db / 20.0;
		db = pow(10.0, db);
		db = db * 1024.0;
		*(int *)((char *)eq + 0x220) = (int)db;
	}
	if ((sdfilter_global_zone_mask & 0x8004) == 0x8004) {
		printf_cb = (void (*)(const char *, ...))((uintptr_t *)g_sdlib_cb_V2_2)[2];
		printf_cb("## EQ: eqEna:%d, k:%d, prevol:(%d/1024.0)\n",
			  *((unsigned char *)eq),
			  *(int *)((char *)eq + 0x218),
			  *(int *)((char *)eq + 0x220));
	}
}

int _AK_EQ_ParamSave(void *param, void *eq)
{
	void *eq_param;
	void (*printf_cb)(const char *, ...);
	uint32_t band[4];
	int sample_rate;
	int eqmode;
	int bands;
	int nvalid;
	int i;
	const unsigned char *stock;

	eq_param = *(void **)((char *)param + 0xc);
	memset(band, 0, 16);
	if ((sdfilter_global_zone_mask & 0x10) != 0) {
		printf_cb = (void (*)(const char *, ...))((uintptr_t *)g_sdlib_cb_V2_2)[2];
		printf_cb("## EQ mode:%d, bands:%d, preGain:(%d/1024.0)\n",
			  *(int32_t *)eq_param,
			  *(int32_t *)((char *)eq_param + 8),
			  *(int16_t *)((char *)eq_param + 4));
		if ((sdfilter_global_zone_mask & 0x10) != 0) {
			printf_cb = (void (*)(const char *, ...))((uintptr_t *)g_sdlib_cb_V2_2)[2];
			printf_cb("## sr:%d, ch:%d, ibps:%d, obps:%d\n",
				  *(int32_t *)((char *)param + 4),
				  *(uint16_t *)((char *)param + 8),
				  *((unsigned char *)eq + 0x2d1),
				  *((unsigned char *)eq + 0x2d0));
		}
	}

	sample_rate = *(int32_t *)((char *)param + 4);
	eqmode = *(int32_t *)eq_param;
	*(int16_t *)((char *)eq + 0x226) = *(int16_t *)((char *)eq_param + 4);
	*(int16_t *)((char *)eq + 0x224) = (int16_t)eqmode;

	nvalid = 0;
	if (eqmode == 0) {
		*(int32_t *)((char *)eq + 0x2c8) = 0;
		*((unsigned char *)eq) = 0;
		*(int32_t *)((char *)eq + 0x21c) = 1;
		return 1;
	}
	if ((uint32_t)(eqmode - 1) <= 5) {
		stock = StockEQSettings + eqmode * 0x6c;
		for (i = 0; i < 10; i++) {
			band[1] = *(uint32_t *)(stock + 4 + i * 4);
			band[3] = (uint32_t)*(int16_t *)(stock + 0x2c + i * 2);
			band[2] = *(uint16_t *)(stock + 0x40 + i * 2);
			band[0] = *(uint16_t *)(stock + 0x54 + i * 2);
			if (_AK_EQ_checkSetting(band, sample_rate) == 1) {
				memcpy((char *)eq + 0x228 + nvalid * 16, band, 16);
				nvalid = nvalid + 1;
			}
		}
		*(int16_t *)((char *)eq + 0x226) =
			(int16_t)(*(int16_t *)((char *)eq + 0x226) +
				  *(int32_t *)(stock + 0x68));
	} else if (eqmode == 7) {
		bands = *(int32_t *)((char *)eq_param + 8);
		if ((uint32_t)bands > 10) {
			if ((sdfilter_global_zone_mask & 2) != 0) {
				printf_cb = (void (*)(const char *, ...))
					((uintptr_t *)g_sdlib_cb_V2_2)[2];
				printf_cb("## WARN: invalid eq bands: %d\n", bands);
			}
			nvalid = 0;
		} else if (bands < 1) {
			nvalid = 0;
		} else {
			for (i = 0; i < bands; i++) {
				band[1] = *(uint32_t *)((char *)eq_param + 0xc + i * 4);
				band[3] = (uint32_t)*(int16_t *)((char *)eq_param +
								0x34 + i * 2);
				band[2] = *(uint16_t *)((char *)eq_param + 0x48 + i * 2);
				band[0] = *((unsigned char *)eq_param + 0x5c + i);
				if (*((unsigned char *)eq_param + 0x66 + i) == 0 &&
				    _AK_EQ_checkSetting(band, sample_rate) == 1) {
					memcpy((char *)eq + 0x228 + nvalid * 16, band, 16);
					nvalid = nvalid + 1;
					if ((sdfilter_global_zone_mask & 0x10) != 0) {
						printf_cb = (void (*)(const char *, ...))
							((uintptr_t *)g_sdlib_cb_V2_2)[2];
						printf_cb("##  %c(%s, %d, %d, %d)\n",
							  *((unsigned char *)eq_param +
							    0x66 + i) != 0 ? 'x' : ' ',
							  eq_type_name[band[0]],
							  band[1], band[3], band[2]);
					}
				} else {
					*((unsigned char *)eq_param + 0x66 + i) = 1;
					if ((sdfilter_global_zone_mask & 0x10) != 0) {
						printf_cb = (void (*)(const char *, ...))
							((uintptr_t *)g_sdlib_cb_V2_2)[2];
						printf_cb("##  %c(%s, %d, %d, %d)\n",
							  'x',
							  eq_type_name[band[0]],
							  band[1], band[3], band[2]);
					}
				}
			}
		}
	} else {
		if ((sdfilter_global_zone_mask & 2) != 0) {
			printf_cb = (void (*)(const char *, ...))((uintptr_t *)g_sdlib_cb_V2_2)[2];
			printf_cb("## WARN: invalid eqmode: %d\n", eqmode);
		}
		nvalid = 0;
	}

	*(int32_t *)((char *)eq + 0x2c8) = nvalid;
	if (nvalid > 0)
		*((unsigned char *)eq) = 1;
	else
		*((unsigned char *)eq) = 0;
	*(int32_t *)((char *)eq + 0x21c) = 1;
	return 1;
}

int _AK_EQ_Freqz(void *filter, int chan)
{
	char *eq;
	uint16_t channels;
	int nsamples;
	int32_t *work;
	void *pcm;
	int32_t gain;
	int i;
	int band;
	int nbands;
	int32_t *coeff;
	int32_t *state;
	int32_t b0, b1, b2, a1, a2;
	int32_t y1, y2, x1, x2;
	int32_t x;
	int32_t y;
	int64_t acc;
	int32_t sample;
	int32_t sign;
	void *out;

	eq = *(char **)((char *)filter + 0x40);
	channels = *(uint16_t *)((char *)filter + 0x14);
	nsamples = (int)__aeabi_uidiv(*(uint32_t *)(eq + 0x2d4), channels);
	work = *(int32_t **)(eq + 0x20c);
	pcm = **(void ***)((char *)filter + 0x38);
	gain = *(int32_t *)(eq + 0x220);

	if (*((unsigned char *)eq + 0x2d1) == 32) {
		if (channels == 2) {
			if (nsamples > 0) {
				for (i = 0; i < nsamples; i++)
					work[i] = gain * ((int32_t *)pcm)[chan + i * 2] * 8;
			}
		} else if (nsamples > 0) {
			for (i = 0; i < nsamples; i++)
				work[i] = gain * ((int32_t *)pcm)[i] * 8;
		}
	} else if (channels == 2) {
		if (nsamples > 0) {
			for (i = 0; i < nsamples; i++)
				work[i] = gain * ((int16_t *)pcm)[chan + i * 2] * 8;
		}
	} else if (nsamples > 0) {
		for (i = 0; i < nsamples; i++)
			work[i] = gain * ((int16_t *)pcm)[i] * 8;
	}

	nbands = *(int *)(eq + 0x218);
	if (nbands != 0) {
		state = (int32_t *)(eq + (chan == 0 ? 4 : 0xa4));
		coeff = (int32_t *)(eq + 0x144);
		if (nbands > 0) {
			for (band = 0; band < nbands; band++) {
				b0 = coeff[0];
				b1 = coeff[1];
				b2 = coeff[2];
				a1 = coeff[3];
				a2 = coeff[4];
				y1 = state[0];
				y2 = state[1];
				x1 = state[2];
				x2 = state[3];
				i = 0;
				while (i + 1 < nsamples) {
					x = work[i];
					acc = (int64_t)b0 * x + (int64_t)b1 * x1 +
					      (int64_t)b2 * x2 + (int64_t)a1 * y1 +
					      (int64_t)a2 * y2;
					y = (int32_t)((uint64_t)acc >> 28);
					work[i] = y;
					x2 = x1;
					x1 = x;
					y2 = y1;
					y1 = y;

					x = work[i + 1];
					acc = (int64_t)b0 * x + (int64_t)b1 * x1 +
					      (int64_t)b2 * x2 + (int64_t)a1 * y1 +
					      (int64_t)a2 * y2;
					y = (int32_t)((uint64_t)acc >> 28);
					work[i + 1] = y;
					x2 = x1;
					x1 = x;
					y2 = y1;
					y1 = y;
					i += 2;
				}
				if (i < nsamples) {
					x = work[i];
					acc = (int64_t)b0 * x + (int64_t)b1 * x1 +
					      (int64_t)b2 * x2 + (int64_t)a1 * y1 +
					      (int64_t)a2 * y2;
					y = (int32_t)((uint64_t)acc >> 28);
					work[i] = y;
					x2 = x1;
					x1 = x;
					y2 = y1;
					y1 = y;
				}
				state[0] = y1;
				state[1] = y2;
				state[2] = x1;
				state[3] = x2;
				coeff += 5;
				state += 4;
			}
		}
	}

	out = *(void **)(*(char **)((char *)filter + 0x38) + 0x10);
	if (*((unsigned char *)eq + 0x2d0) == 32) {
		if (nsamples > 0) {
			for (i = 0; i < nsamples; i++) {
				((int32_t *)out)[chan + i * channels] = work[i] >> 13;
			}
		}
	} else if (nsamples > 0) {
		for (i = 0; i < nsamples; i++) {
			sample = work[i] >> 13;
			sign = work[i] >> 31;
			if (sign != (work[i] >> 28))
				sample = (int16_t)(sign ^ 0x7fff);
			((int16_t *)out)[chan + i * channels] = (int16_t)sample;
		}
	}
	return nsamples;
}

/* hidden in the stock object */
__asm__(".hidden _AK_EQ_GetTimeDesc");
__asm__(".hidden _AK_EQ_checkSetting");
__asm__(".hidden _AK_EQ_ParamUpdate");
__asm__(".hidden _AK_EQ_ParamSave");
__asm__(".hidden _AK_EQ_Freqz");
