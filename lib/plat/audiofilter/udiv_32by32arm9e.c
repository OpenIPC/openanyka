// SPDX-License-Identifier: MIT
/* libakaudiofilter/udiv_32by32arm9e.o: reconstructed from the machine code of Anyka's AK3918AV130
 * libakaudiofilter, which is published without its source.
 */
#include <stdint.h>

static int clz32(uint32_t x);
uint32_t udiv_32by32_arm9e(uint32_t divisor, uint32_t dividend);

/*
 * Local .text label t32. 64-byte seed table for the reciprocal of a
 * divisor whose leading 1 has been shifted into bit 31. Index is
 * (normalized >> 25) - 64, i.e. bits 30:25 of that normalized value.
 */
static const uint8_t t32[64] = {
	0xff, 0xfc, 0xf8, 0xf4, 0xf0, 0xed, 0xea, 0xe6,
	0xe3, 0xe0, 0xdd, 0xda, 0xd7, 0xd4, 0xd2, 0xcf,
	0xcc, 0xca, 0xc7, 0xc5, 0xc3, 0xc0, 0xbe, 0xbc,
	0xba, 0xb8, 0xb6, 0xb4, 0xb2, 0xb0, 0xae, 0xac,
	0xaa, 0xa8, 0xa7, 0xa5, 0xa3, 0xa2, 0xa0, 0x9f,
	0x9d, 0x9c, 0x9a, 0x99, 0x97, 0x96, 0x94, 0x93,
	0x92, 0x90, 0x8f, 0x8e, 0x8d, 0x8c, 0x8a, 0x89,
	0x88, 0x87, 0x86, 0x85, 0x84, 0x83, 0x82, 0x81
};

static int clz32(uint32_t x)
{
	int n;

	if (x == 0)
		return 32;
	n = 0;
	while ((x & 0x80000000u) == 0) {
		x <<= 1;
		n++;
	}
	return n;
}

/*
 * ARM9E unsigned 32/32 divide. r0 = divisor, r1 = dividend.
 * Stock also leaves the remainder in r1; callers in this library use
 * only the quotient, matching the existing uint32_t prototype.
 * Divisor 0 or 1 returns the dividend (stock remainder 0). The
 * carry-clear tail at udiv_by_0_or_1 would return 0xffffffff, but
 * subs of clz-7 always leaves carry set when that path is reached.
 */
uint32_t udiv_32by32_arm9e(uint32_t divisor, uint32_t dividend)
{
	int clz;
	int sh;
	uint32_t recip;
	uint32_t neg_d;
	uint32_t tmp;
	uint32_t quot;
	uint32_t rem;
	uint32_t sum;
	int64_t acc;

	clz = clz32(divisor);
	neg_d = 0u - divisor;

	if (divisor != 0)
		recip = t32[((divisor << clz) >> 25) - 64];
	else
		recip = 0;

	if (divisor <= 1)
		return dividend;

	sh = clz - 7;
	if (sh >= 0) {
		recip <<= sh;
		tmp = recip * neg_d;
		/* smlawt r0, r0, ip, r0 */
		recip = (uint32_t)((int32_t)recip +
				   (int32_t)(((int64_t)(int32_t)recip *
					      (int16_t)(tmp >> 16)) >> 16));
		tmp = recip * neg_d;
		/* smlal: {recip, 0} + signed(tmp * recip) */
		acc = ((int64_t)(int32_t)recip << 32) +
		      (int64_t)(int32_t)tmp * (int32_t)recip;
		recip = (uint32_t)((uint64_t)acc >> 32);

		quot = (uint32_t)(((uint64_t)dividend * recip) >> 32);
		rem = dividend + neg_d;
		rem += quot * neg_d;
		sum = rem + neg_d;
		if (sum < rem)
			rem -= neg_d;
		else
			quot += 1;
		/* addpl uses N from the cmn, not from the corrected rem */
		if ((sum & 0x80000000u) == 0) {
			rem += neg_d << 1;
			quot += 2;
		}
		return quot;
	}

	recip = (recip - 4) >> -sh;
	quot = (uint32_t)(((uint64_t)dividend * recip) >> 32);
	rem = dividend + quot * neg_d;
	sum = neg_d + (rem >> 1);
	if (sum < neg_d) {
		rem += neg_d << 1;
		quot += 2;
	}
	sum = neg_d + rem;
	if (sum < neg_d) {
		rem += neg_d;
		quot += 1;
	}
	return quot;
}

