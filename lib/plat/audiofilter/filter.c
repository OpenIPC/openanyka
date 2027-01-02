// SPDX-License-Identifier: MIT
/* libakaudiofilter/filter.c: reconstructed from the machine code of Anyka's AK3918AV130
 * libakaudiofilter, which is published without its source.
 */
#include <stdint.h>
#include <string.h>

static int64_t iir_sat_q15(int64_t acc);
void iirFilterProcess(void *filter, short *out, int len, short *in);

/*
 * Cascade of enabled biquads. Each stage snapshots `out` into `in`, then
 * writes Direct-Form-I results back to `out`. Sample 1 is always stored,
 * even when len < 2. Feedback tap 0 of each 3-word group is unused.
 * howlingSuppressionProcess is the known caller; coeff names follow the
 * input/output roles in this function, not iirnotch's argument names.
 */
static int64_t iir_sat_q15(int64_t acc)
{
	if (acc < -32768)
		return -32768;
	if (acc > 32767)
		return 32767;
	return acc;
}

void iirFilterProcess(void *filter, short *out, int len, short *in)
{
	short nstage;
	short stage;
	short k;
	short *enable;
	int32_t *b_coeff;
	int32_t *a_coeff;
	int32_t b0;
	int32_t b1;
	int32_t b2;
	int32_t a1;
	int32_t a2;
	int64_t y0;
	int64_t acc;

	nstage = *(short *)filter;
	if (nstage <= 0)
		return;

	stage = 0;
	do {
		enable = *(short **)((char *)filter + 4);
		if (enable[stage] != 0) {
			memcpy(in, out, (unsigned int)len << 1);
			b_coeff = *(int32_t **)((char *)filter + 8);
			a_coeff = *(int32_t **)((char *)filter + 12);
			b0 = b_coeff[stage * 3];
			y0 = iir_sat_q15(((int64_t)in[0] * (int64_t)b0) >> 26);
			out[0] = (short)y0;

			b1 = b_coeff[stage * 3 + 1];
			a1 = a_coeff[stage * 3 + 1];
			acc = (int64_t)in[0] * (int64_t)b1;
			acc += (int64_t)in[1] * (int64_t)b0;
			acc -= (int64_t)a1 * y0;
			out[1] = (short)iir_sat_q15(acc >> 26);

			if (len > 2) {
				b2 = b_coeff[stage * 3 + 2];
				a2 = a_coeff[stage * 3 + 2];
				k = 2;
				do {
					acc = (int64_t)in[k - 2] * (int64_t)b2;
					acc += (int64_t)in[k - 1] * (int64_t)b1;
					acc += (int64_t)in[k] * (int64_t)b0;
					acc -= (int64_t)out[k - 2] * (int64_t)a2;
					acc -= (int64_t)out[k - 1] * (int64_t)a1;
					out[k] = (short)iir_sat_q15(acc >> 26);
					k = (short)(k + 1);
				} while (len != k);
			}
		}
		stage = (short)(stage + 1);
		nstage = *(short *)filter;
	} while (stage < nstage);
}

/* hidden in the stock object */
__asm__(".hidden iirFilterProcess");
