// SPDX-License-Identifier: MIT
/* libakaudiofilter/parse_eq_param.c: reconstructed from the machine code of Anyka's AK3918AV130
 * libakaudiofilter, which is published without its source.
 */
#include <stdint.h>
#include <string.h>

/* SDK parse_eq_param.o: data, in the stock object's order */
union eqmode_name_map_u { const void *w[6]; char bytes[24]; };
union eqbandtype_name_map_u { const void *w[22]; char bytes[88]; };
union eqbypass_name_map_u { const void *w[8]; char bytes[32]; };

void parse_eq_param(void *factory, void *eq_param);

extern char *SD_ParamFactory_GetValue(void *factory, const char *name);
extern int str_to_int(const char *str);
extern double str_to_float(const char *str);
extern int32_t name_to_int(const void *map, const char *name);

union eqmode_name_map_u eqmode_name_map = { { "normal", 0, "user", (const void *)0x7, 0, 0 } };
union eqbandtype_name_map_u eqbandtype_name_map = { { "hpf", (const void *)0x1, "HPF", (const void *)0x1, "lpf", (const void *)0x2, "LPF", (const void *)0x2, "hsf", (const void *)0x3, "HSF", (const void *)0x3, "lsf", (const void *)0x4, "LSF", (const void *)0x4, "pf1", (const void *)0x5, "PF1", (const void *)0x5, 0, 0 } };
union eqbypass_name_map_u eqbypass_name_map = { { "bypass", (const void *)0x1, "enable", 0, "disable", (const void *)0x1, 0, 0 } };

void parse_eq_param(void *factory, void *eq_param)
{
	char *value;
	char *save;
	char *token;
	int bands;
	int i;

	value = SD_ParamFactory_GetValue(factory, "eqmode");
	if (value != 0)
		*(int32_t *)eq_param = name_to_int(eqmode_name_map.bytes, value);

	value = SD_ParamFactory_GetValue(factory, "preGain");
	if (value != 0)
		*(int16_t *)((char *)eq_param + 4) =
			(int16_t)(int)(str_to_float(value) * 1024.0);

	value = SD_ParamFactory_GetValue(factory, "bands");
	if (value == 0)
		return;
	token = strtok_r(value, " ,\t", &save);
	bands = str_to_int(token);
	*(int32_t *)((char *)eq_param + 8) = bands;
	if (bands <= 0)
		return;
	for (i = 0; i < bands; i++) {
		token = strtok_r(0, " ,\t", &save);
		*((unsigned char *)eq_param + 0x5c + i) =
			(unsigned char)name_to_int(eqbandtype_name_map.bytes, token);
		token = strtok_r(0, " ,\t", &save);
		*(int32_t *)((char *)eq_param + 12 + i * 4) = str_to_int(token);
		token = strtok_r(0, " ,\t", &save);
		*(int16_t *)((char *)eq_param + 0x34 + i * 2) =
			(int16_t)(int)(str_to_float(token) * 1024.0);
		token = strtok_r(0, " ,\t", &save);
		*(uint16_t *)((char *)eq_param + 0x48 + i * 2) =
			(uint16_t)(unsigned int)(str_to_float(token) * 1024.0);
		token = strtok_r(0, " ,\t", &save);
		*((unsigned char *)eq_param + 0x66 + i) =
			(unsigned char)name_to_int(eqbypass_name_map.bytes, token);
	}
}

