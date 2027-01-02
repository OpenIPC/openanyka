// SPDX-License-Identifier: MIT
/* libakaudiofilter/ak_oper_32b.c: reconstructed from the machine code of Anyka's AK3918AV130
 * libakaudiofilter, which is published without its source.
 */
#include <stdint.h>

void sd_L_Extract_1_0(uint32_t value, uint16_t *upper, uint16_t *lower);
uint32_t sd_L_Comp_1_0(uint32_t upper, uint32_t lower);
int32_t sd_Mpy_32_1_0(int32_t hi1, int32_t lo1, int32_t hi2, int32_t lo2);
int32_t sd_Mpy_32_16_1_0(int32_t high, int32_t low, int32_t n);
int32_t sd_Mac_32_1_0(int32_t acc, int32_t hi1, int32_t lo1, int32_t hi2, int16_t lo2);
static int32_t sd_qadd_1_0(int32_t a, int32_t b);
int32_t sd_Mac_32_16_1_0(int32_t acc, int32_t hi, int32_t lo, int32_t n);
static int32_t div32_qadd(int32_t a, int32_t b);
static int32_t div32_qsub(int32_t a, int32_t b);
int32_t sd_Div_32_1_0(int32_t L_num, int32_t denom_hi, int32_t denom_lo);

extern void sd_L_Extract_1_0(uint32_t value, uint16_t *upper, uint16_t *lower);
extern int32_t sd_Mpy_32_16_1_0(int32_t high, int32_t low, int32_t n);
extern int32_t sd_Mpy_32_1_0(int32_t hi1, int32_t lo1, int32_t hi2, int32_t lo2);

void sd_L_Extract_1_0(uint32_t value, uint16_t *upper, uint16_t *lower)
{
    *upper = (uint16_t)(value >> 16);
    *lower = (uint16_t)((value & 0xffffU) >> 1);
}

uint32_t sd_L_Comp_1_0(uint32_t upper, uint32_t lower)
{
    return (upper << 16) | (lower << 1);
}

int32_t sd_Mpy_32_1_0(int32_t hi1, int32_t lo1, int32_t hi2, int32_t lo2)
{
	uint32_t prod;
	int32_t acc;
	uint32_t bits;
	int32_t part;
	int32_t sign;
	int64_t sum;

	prod = (uint32_t)hi2 * (uint32_t)hi1;
	if (prod == 0x40000000u)
		acc = 0x7fffffff;
	else
		acc = (int32_t)(prod << 1);

	prod = (uint32_t)hi1 * (uint32_t)lo2;
	bits = prod >> 15;
	if (prod & 0x80000000u)
		bits |= 0xfffe0000u;
	if (bits & 0x10000u) {
		bits = ~(bits << 16);
		bits = ~(bits >> 16);
	}
	part = (int32_t)bits;
	sign = part >> 31;
	if (sign != (part >> 15))
		part = sign ^ 0x7fff;
	part = (int16_t)part;
	part <<= 1;

	sum = (int64_t)acc + (int64_t)part;
	if (sum > 0x7fffffff)
		acc = 0x7fffffff;
	else if (sum < -0x80000000LL)
		acc = (int32_t)0x80000000;
	else
		acc = (int32_t)sum;

	prod = (uint32_t)lo1 * (uint32_t)hi2;
	bits = prod >> 15;
	if (prod & 0x80000000u)
		bits |= 0xfffe0000u;
	if (bits & 0x10000u) {
		bits = ~(bits << 16);
		bits = ~(bits >> 16);
	}
	part = (int32_t)bits;
	sign = part >> 31;
	if (sign != (part >> 15))
		part = sign ^ 0x7fff;
	part = (int16_t)part;
	part <<= 1;

	sum = (int64_t)acc + (int64_t)part;
	if (sum > 0x7fffffff)
		return 0x7fffffff;
	if (sum < -0x80000000LL)
		return (int32_t)0x80000000;
	return (int32_t)sum;
}

int32_t sd_Mpy_32_16_1_0(int32_t high, int32_t low, int32_t n)
{
	int32_t acc;
	volatile int32_t part;
	int32_t addend;
	int64_t sum;

	acc = n * high;
	if (acc == 0x40000000)
		acc = 0x7fffffff;
	else
		acc = acc << 1;

	part = (n * low) >> 15;
	if (((uint32_t)part & 0x10000u) != 0)
		part = (int32_t)(int16_t)part;
	addend = part;
	if ((addend >> 31) != (addend >> 15))
		addend = (addend >> 31) ^ 0x7fff;
	addend = (int16_t)addend;
	addend = addend << 1;

	sum = (int64_t)acc + (int64_t)addend;
	if (sum > 0x7fffffff)
		return 0x7fffffff;
	if (sum < -0x80000000LL)
		return (int32_t)0x80000000;
	return (int32_t)sum;
}

int32_t sd_Mac_32_1_0(int32_t acc, int32_t hi1, int32_t lo1, int32_t hi2,
		      int16_t lo2)
{
	uint32_t prod;
	int32_t term;
	uint32_t bits;
	int32_t part;
	int32_t sign;
	int64_t sum;

	prod = (uint32_t)hi2 * (uint32_t)hi1;
	if (prod == 0x40000000u)
		term = 0x7fffffff;
	else
		term = (int32_t)(prod << 1);

	sum = (int64_t)acc + (int64_t)term;
	if (sum > 0x7fffffff)
		acc = 0x7fffffff;
	else if (sum < -0x80000000LL)
		acc = (int32_t)0x80000000;
	else
		acc = (int32_t)sum;

	prod = (uint32_t)(int32_t)lo2 * (uint32_t)hi1;
	bits = prod >> 15;
	if (prod & 0x80000000u)
		bits |= 0xfffe0000u;
	if (bits & 0x10000u) {
		bits = ~(bits << 16);
		bits = ~(bits >> 16);
	}
	part = (int32_t)bits;
	sign = part >> 31;
	if (sign != (part >> 15))
		part = sign ^ 0x7fff;
	part = (int16_t)part;
	part <<= 1;

	sum = (int64_t)acc + (int64_t)part;
	if (sum > 0x7fffffff)
		acc = 0x7fffffff;
	else if (sum < -0x80000000LL)
		acc = (int32_t)0x80000000;
	else
		acc = (int32_t)sum;

	prod = (uint32_t)lo1 * (uint32_t)hi2;
	bits = prod >> 15;
	if (prod & 0x80000000u)
		bits |= 0xfffe0000u;
	if (bits & 0x10000u) {
		bits = ~(bits << 16);
		bits = ~(bits >> 16);
	}
	part = (int32_t)bits;
	sign = part >> 31;
	if (sign != (part >> 15))
		part = sign ^ 0x7fff;
	part = (int16_t)part;
	part <<= 1;

	sum = (int64_t)acc + (int64_t)part;
	if (sum > 0x7fffffff)
		return 0x7fffffff;
	if (sum < -0x80000000LL)
		return (int32_t)0x80000000;
	return (int32_t)sum;
}

static int32_t sd_qadd_1_0(int32_t a, int32_t b)
{
	int64_t sum = (int64_t)a + (int64_t)b;

	if (sum > 2147483647)
		return 2147483647;
	if (sum < -2147483647 - 1)
		return (int32_t)0x80000000;
	return (int32_t)sum;
}

int32_t sd_Mac_32_16_1_0(int32_t acc, int32_t hi, int32_t lo, int32_t n)
{
	uint32_t prod;
	int32_t term;
	uint32_t bits;
	int32_t part;
	int32_t sign;

	prod = (uint32_t)n * (uint32_t)hi;
	if (prod == 0x40000000u)
		term = 0x7fffffff;
	else
		term = (int32_t)(prod << 1);
	acc = sd_qadd_1_0(acc, term);

	prod = (uint32_t)n * (uint32_t)lo;
	bits = prod >> 15;
	if (prod & 0x80000000u)
		bits |= 0xfffe0000u;
	if (bits & 0x10000u) {
		bits = ~(bits << 16);
		bits = ~(bits >> 16);
	}
	part = (int32_t)bits;
	sign = part >> 31;
	if (sign != (part >> 15))
		part = sign ^ 0x7fff;
	part = (int16_t)part;
	part <<= 1;
	return sd_qadd_1_0(acc, part);
}

static int32_t div32_qadd(int32_t a, int32_t b)
{
	int64_t sum = (int64_t)a + (int64_t)b;

	if (sum > 2147483647)
		return 2147483647;
	if (sum < -2147483647 - 1)
		return (int32_t)0x80000000;
	return (int32_t)sum;
}

static int32_t div32_qsub(int32_t a, int32_t b)
{
	int64_t diff = (int64_t)a - (int64_t)b;

	if (diff > 2147483647)
		return 2147483647;
	if (diff < -2147483647 - 1)
		return (int32_t)0x80000000;
	return (int32_t)diff;
}

int32_t sd_Div_32_1_0(int32_t L_num, int32_t denom_hi, int32_t denom_lo)
{
	int32_t approx;
	int32_t rem;
	int32_t quot;
	int16_t iter;
	int32_t prod;
	uint16_t hi;
	uint16_t lo;
	uint16_t n_hi;
	uint16_t n_lo;
	int32_t shifted;

	if (denom_hi <= 0x3ffe) {
		approx = 0;
	} else if (denom_hi == 0x3fff) {
		approx = 0x7fff;
	} else {
		rem = 0x3fff;
		quot = 0;
		iter = 15;
		do {
			quot = quot << 1;
			rem = rem << 1;
			if (denom_hi > rem) {
				quot = (int16_t)quot;
			} else {
				rem = div32_qsub(rem, denom_hi);
				quot = (int16_t)(div32_qadd(quot << 16, 0x10000) >> 16);
			}
			iter = (int16_t)(iter - 1);
		} while (iter != 0);
		approx = quot;
	}

	prod = sd_Mpy_32_16_1_0(denom_hi, denom_lo, approx);
	prod = div32_qsub(0x7fffffff, prod);
	sd_L_Extract_1_0((uint32_t)prod, &hi, &lo);
	prod = sd_Mpy_32_16_1_0((int16_t)hi, (int16_t)lo, approx);
	sd_L_Extract_1_0((uint32_t)prod, &hi, &lo);
	sd_L_Extract_1_0((uint32_t)L_num, &n_hi, &n_lo);
	prod = sd_Mpy_32_1_0((int16_t)n_hi, (int16_t)n_lo, (int16_t)hi, (int16_t)lo);

	shifted = prod << 2;
	if (prod != (shifted >> 2))
		shifted = (prod >> 31) ^ 0x7fffffff;
	return shifted;
}

