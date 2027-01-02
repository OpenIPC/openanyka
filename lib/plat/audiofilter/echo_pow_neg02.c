// SPDX-License-Identifier: MIT
/* libakaudiofilter/echo_pow_neg02.c: reconstructed from the machine code of Anyka's AK3918AV130
 * libakaudiofilter, which is published without its source.
 */
#include <stdint.h>

int echo_powNeg02_32_se(uint32_t x);

static const int32_t powtable[];
static const int8_t pow_expntable[];
static const uint32_t powtable_adjust[];

/* SDK echo_pow_neg02.o: data, in the stock object's order */
static const int32_t powtable[65] = {
	32767, 32767, 28525, 26303, 24833, 23749, 22898, 22203,
	21618, 21115, 20675, 20284, 19934, 19618, 19329, 19064,
	18820, 18593, 18382, 18184, 17998, 17823, 17658, 17502,
	17354, 17213, 17078, 16950, 16827, 16709, 16596, 16488,
	16384, 16283, 16186, 16092, 16002, 15915, 15830, 15748,
	15668, 15591, 15516, 15443, 15373, 15304, 15236, 15171,
	15107, 15045, 14985, 14925, 14867, 14811, 14756, 14702,
	14649, 14597, 14546, 14497, 14448, 14400, 14354, 14308,
	14263
};
static const int8_t pow_expntable[66] = {
	0, 0, 1, 4, 1, 4, 1, 4,
	1, 4, 1, 4, 1, 4, 7, 3,
	7, 3, 7, 3, 7, 3, 7, 3,
	7, 3, 13, 2, 13, 2, 13, 2,
	13, 2, 13, 2, 13, 2, 19, 1,
	19, 1, 19, 1, 19, 1, 19, 1,
	19, 1, 25, 0, 25, 0, 25, 0,
	25, 0, 25, 0, 25, 0, -5, 5,
	-11, 6
};
static const uint32_t powtable_adjust[7] = {
	32767, 14263, 6208, 2702, 1176, 512, 223
};

int echo_powNeg02_32_se(uint32_t x)
{
	uint32_t scale;
	int32_t y;
	int32_t idx;
	int16_t delta;
	uint32_t frac;
	int shift;
	unsigned sh;

	if (x >= 0x40000000u) {
		x >>= 5;
		scale = 0x200;
	} else if (x == 0) {
		scale = 0x7fff;
		shift = 0;
		x <<= shift;
	} else {
		shift = pow_expntable[__builtin_clz(x ^ (x << 1)) * 2];
		scale = powtable_adjust[(uint8_t)pow_expntable[shift * 2 + 1]];
		/* ARM LSL by register uses the low 8 bits; amounts >= 32 yield 0. */
		sh = (unsigned)shift & 0xff;
		if (sh >= 32)
			x = 0;
		else
			x <<= sh;
	}

	if ((int32_t)x < 1) {
		y = 0;
	} else {
		idx = (int32_t)x >> 25;
		delta = (int16_t)(powtable[idx + 1] - powtable[idx]);
		frac = (x << 7) >> 17;
		y = powtable[idx] + ((delta * (int32_t)frac) >> 15);
	}
	return (int)(((uint64_t)(uint32_t)y * scale) >> 15);
}

/* hidden in the stock object */
__asm__(".hidden echo_powNeg02_32_se");
