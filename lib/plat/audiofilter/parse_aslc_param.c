// SPDX-License-Identifier: MIT
/* libakaudiofilter/parse_aslc_param.c: reconstructed from the machine code of Anyka's AK3918AV130
 * libakaudiofilter, which is published without its source.
 */
#include <stdint.h>
#include <string.h>

/* SDK parse_aslc_param.o: data, in the stock object's order */
union aslc_preset_name_map_u { const void *w[8]; char bytes[32]; };

void parse_aslc_param(void *factory, void *aslc_param);

extern char *SD_ParamFactory_GetValue(void *factory, const char *name);
extern int str_to_int(const char *str);
extern int str_to_pcm(const char *str);
extern double str_to_float(const char *str);
extern int32_t name_to_int(const void *map, const char *name);

union aslc_preset_name_map_u aslc_preset_name_map = { { "limiter", 0, "noise_gate", (const void *)0x1, "user_defined", (const void *)0x2, 0, 0 } };

void parse_aslc_param(void *factory, void *aslc_param)
{
	char *param = aslc_param;
	char *value;
	char *save;
	int nstone;
	int i;
	int16_t limit;

	value = SD_ParamFactory_GetValue(factory, "aslcEna");
	if (value != 0)
		*param = (char)str_to_int(value);
	value = SD_ParamFactory_GetValue(factory, "aslcLimitLevel");
	if (value != 0)
		*(int16_t *)(param + 2) = (int16_t)str_to_pcm(value);
	value = SD_ParamFactory_GetValue(factory, "aslcStartLevel");
	if (value != 0)
		*(int16_t *)(param + 4) = (int16_t)str_to_pcm(value);
	value = SD_ParamFactory_GetValue(factory, "jointChannels");
	if (value != 0)
		*(int16_t *)(param + 12) = (int16_t)str_to_int(value);
	value = SD_ParamFactory_GetValue(factory, "maxLenin");
	if (value != 0)
		*(int16_t *)(param + 14) = (int16_t)str_to_int(value);
	value = SD_ParamFactory_GetValue(factory, "lookAheadTime");
	if (value != 0)
		*(int32_t *)(param + 16) = str_to_int(value);
	value = SD_ParamFactory_GetValue(factory, "gainAttackTime");
	if (value != 0)
		*(int32_t *)(param + 20) = str_to_int(value);
	value = SD_ParamFactory_GetValue(factory, "gainReleaseTime");
	if (value != 0)
		*(int32_t *)(param + 24) = str_to_int(value);
	limit = *(int16_t *)(param + 2);
	if (limit == 0)
		limit = (int16_t)0x8000;
	*(int16_t *)(param + 2) = limit;
	value = SD_ParamFactory_GetValue(factory, "vol_dB");
	if (value != 0)
		*(int32_t *)(param + 8) = (int)(str_to_float(value) * 1024.0);
	value = SD_ParamFactory_GetValue(factory, "milestone");
	if (value != 0) {
		nstone = str_to_int(strtok_r(value, " ,\t", &save));
		*(int32_t *)(param + 32) = nstone;
		if (nstone > 0) {
			i = 0;
			do {
				*(int32_t *)(param + 36 + i * 8) =
					str_to_pcm(strtok_r(0, " ,\t", &save));
				*(int32_t *)(param + 40 + i * 8) =
					str_to_pcm(strtok_r(0, " ,\t", &save));
				i++;
			} while (i < *(int32_t *)(param + 32));
		}
		*(int32_t *)(param + 28) = 2;
	}
	value = SD_ParamFactory_GetValue(factory, "aslcPreset");
	if (value != 0)
		*(int32_t *)(param + 28) =
			name_to_int(aslc_preset_name_map.bytes, value);
}

