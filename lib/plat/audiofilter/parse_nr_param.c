// SPDX-License-Identifier: MIT
/* libakaudiofilter/parse_nr_param.c: reconstructed from the machine code of Anyka's AK3918AV130
 * libakaudiofilter, which is published without its source.
 */
#include <stdint.h>

void parse_nr_param(void *factory, void *nr_param);

extern char *SD_ParamFactory_GetValue(void *factory, const char *name);
extern int str_to_int(const char *str);
extern int str_to_pcm(const char *str);
extern double str_to_float(const char *str);

void parse_nr_param(void *factory, void *nr_param)
{
	char *value;

	value = SD_ParamFactory_GetValue(factory, "nrEna");
	if (value != 0)
		*(int *)nr_param = str_to_int(value);
	value = SD_ParamFactory_GetValue(factory, "agcEna");
	if (value != 0)
		*((int *)nr_param + 1) = str_to_int(value);
	value = SD_ParamFactory_GetValue(factory, "agcLevel");
	if (value != 0)
		*((int *)nr_param + 2) = str_to_pcm(value);
	value = SD_ParamFactory_GetValue(factory, "maxGain");
	if (value != 0)
		*(uint16_t *)((char *)nr_param + 12) = (uint16_t)str_to_int(value);
	value = SD_ParamFactory_GetValue(factory, "minGain");
	if (value != 0)
		*(uint16_t *)((char *)nr_param + 14) =
			(uint16_t)(int)(str_to_float(value) * 1024.0);
	value = SD_ParamFactory_GetValue(factory, "noiseSuppressDb");
	if (value != 0)
		*(int16_t *)((char *)nr_param + 16) = (int16_t)str_to_int(value);
	value = SD_ParamFactory_GetValue(factory, "nearSensitivity");
	if (value == 0)
		return;
	*(int16_t *)((char *)nr_param + 18) = (int16_t)str_to_int(value);
}

