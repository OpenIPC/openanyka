// SPDX-License-Identifier: MIT
/* libakaudiofilter/iirnotch.c: reconstructed from the machine code of Anyka's AK3918AV130
 * libakaudiofilter, which is published without its source.
 */
#include <stdint.h>

static int32_t iir_qadd(int32_t a, int32_t b);
static int32_t iir_qsub(int32_t a, int32_t b);
static int16_t iir_sxth(int32_t x);
static int32_t iirnotch_cos_poly(int16_t x);
void iirnotch(int freq, int bin, int sample_rate, void *coeff_a, void *coeff_b);

static const int32_t iirnotchGain[];

/* SDK iirnotch.o: data, in the stock object's order */
static const int32_t iirnotchGain[129] = {
	2147483647, 2121448254, 2096029024, 2071196947, 2046924686, 2023186452, 1999957891, 1977215987,
	1954938966, 1933106207, 1911698168, 1890696311, 1870083034, 1849841612, 1829956137, 1810411466,
	1791193173, 1772287505, 1753681335, 1735362129, 1717317906, 1699537205, 1682009054, 1664722941,
	1647668786, 1630836915, 1614218039, 1597803226, 1581583885, 1565551747, 1549698840, 1534017481,
	1518500250, 1503139983, 1487929751, 1472862851, 1457932792, 1443133280, 1428458209, 1413901652,
	1399457845, 1385121183, 1370886205, 1356747591, 1342700150, 1328738809, 1314858614, 1301054712,
	1287322352, 1273656874, 1260053704, 1246508346, 1233016378, 1219573443, 1206175247, 1192817550,
	1179496163, 1166206941, 1152945779, 1139708605, 1126491377, 1113290077, 1100100706, 1086919280,
	1073741824, 1060564368, 1047382942, 1034193571, 1020992271, 1007775043, 994537869, 981276707,
	967987485, 954666098, 941308401, 927910205, 914467270, 900975302, 887429944, 873826774,
	860161296, 846428936, 832625034, 818744839, 804783498, 790736057, 776597443, 762362465,
	748025803, 733581996, 719025439, 704350368, 689550856, 674620797, 659553897, 644343665,
	628983398, 613466167, 597784808, 581931901, 565899763, 549680422, 533265609, 516646733,
	499814862, 482760707, 465474594, 447946443, 430165742, 412121519, 393802313, 375196143,
	356290475, 337072182, 317527511, 297642036, 277400614, 256787337, 235785480, 214377441,
	192544682, 170267661, 147525757, 124297196, 100558962, 76286701, 51454624, 26035394,
	0
};

static int32_t iir_qadd(int32_t a, int32_t b)
{
	int64_t sum = (int64_t)a + (int64_t)b;

	if (sum > 2147483647)
		return 2147483647;
	if (sum < -2147483647 - 1)
		return (int32_t)0x80000000;
	return (int32_t)sum;
}

static int32_t iir_qsub(int32_t a, int32_t b)
{
	int64_t diff = (int64_t)a - (int64_t)b;

	if (diff > 2147483647)
		return 2147483647;
	if (diff < -2147483647 - 1)
		return (int32_t)0x80000000;
	return (int32_t)diff;
}

static int16_t iir_sxth(int32_t x)
{
	return (int16_t)x;
}

static int32_t iirnotch_cos_poly(int16_t x)
{
	int32_t sq;
	int16_t x2;
	int16_t t;
	int32_t acc;
	int32_t clamped;

	sq = iir_qadd(0x4000, (int32_t)x * (int32_t)x);
	x2 = iir_sxth(sq >> 15);
	t = iir_sxth(iir_qadd(0x2055, iir_qadd(0x4000, (int32_t)x2 * -626) >> 15));
	t = iir_sxth(iir_qadd((int32_t)0xffffe21d,
			      iir_qadd(0x4000, (int32_t)x2 * (int32_t)t) >> 15));
	acc = iir_qadd(0x4000, (int32_t)t * (int32_t)x2) >> 15;
	acc = iir_qadd(iir_qsub(0x7fff0000, (int32_t)x2 << 16) >> 16, acc);
	clamped = iir_sxth(acc);
	if (clamped >= 0x7ffe)
		clamped = 0x7ffe;
	return iir_qadd(0x10000, clamped << 16) >> 16;
}

void iirnotch(int freq, int bin, int sample_rate, void *coeff_a, void *coeff_b)
{
	int32_t *a = coeff_a;
	int32_t *b = coeff_b;
	uint32_t mag;
	int32_t phase;
	int32_t cosine;
	int32_t gain;
	int32_t scaled;

	mag = (uint32_t)freq;
	mag = mag - (mag >> 31);
	mag = mag ^ (uint32_t)((int32_t)mag >> 31);
	phase = (int32_t)(mag << 13) / (sample_rate >> 2);
	phase &= 0x1ffff;
	if (phase > 0x10000)
		phase = iir_qsub(0x20000, phase);

	if ((phase & 0x7fff) == 0) {
		if ((phase & 0xffff) != 0)
			cosine = 0;
		else if (phase != 0)
			cosine = (int32_t)0xffff8001;
		else
			cosine = 0x7fff;
	} else if (phase < 0x8000) {
		cosine = iirnotch_cos_poly(iir_sxth(phase));
	} else {
		cosine = iir_sxth(-iirnotch_cos_poly(iir_sxth(-phase)));
	}

	gain = iirnotchGain[bin];
	b[0] = 0x3ffffff;
	b[1] = (int32_t)(((int64_t)(-gain) * (int64_t)cosine) >> 19);
	b[2] = iir_qsub(gain >> 4, 0x3ffffff);
	scaled = gain >> 5;
	a[0] = scaled;
	a[1] = b[1];
	a[2] = scaled;
}

/* hidden in the stock object */
__asm__(".hidden iirnotch");
