// SPDX-License-Identifier: MIT
/* libakaudiofilter/parse_filter_param.c: reconstructed from the machine code of Anyka's AK3918AV130
 * libakaudiofilter, which is published without its source.
 */
#include <stdint.h>
#include <string.h>

/* SDK parse_filter_param.o: data, in the stock object's order */
union filter_debugzone_name_map_u { const void *w[30]; char bytes[120]; };

void parse_filter_common_param(void *factory, void *filter_info);

extern char *SD_ParamFactory_GetValue(void *factory, const char *name);
extern int str_to_int(const char *str);
extern int32_t name_to_int(const void *map, const char *name);
extern void _SD_Filter_SetDebugZones(uint32_t debugZones);

union filter_debugzone_name_map_u filter_debugzone_name_map = { { "error", (const void *)0x1, "warning", (const void *)0x2, "info", (const void *)0x4, "function", (const void *)0x8, "param", (const void *)0x10, "trace", (const void *)0x20, "open", (const void *)0x40, "close", (const void *)0x80, "event", (const void *)0x100, "verbose", (const void *)0x8000, "default", (const void *)0x1c7, "minimum", (const void *)0x3, "debug1", (const void *)0x10000, "debug2", (const void *)0x20000, 0, 0 } };

void parse_filter_common_param(void *factory, void *filter_info)
{
	char *value;
	char *save;
	char *token;
	uint32_t zones;

	value = SD_ParamFactory_GetValue(factory, "SampleRate");
	if (value != 0)
		*(int *)((char *)filter_info + 4) = str_to_int(value);
	value = SD_ParamFactory_GetValue(factory, "Channels");
	if (value != 0)
		*(short *)((char *)filter_info + 8) = (short)str_to_int(value);
	value = SD_ParamFactory_GetValue(factory, "BitsPerSample");
	if (value != 0)
		*(short *)((char *)filter_info + 10) = (short)str_to_int(value);
	value = SD_ParamFactory_GetValue(factory, "filter_DebugZones");
	if (value == 0)
		value = SD_ParamFactory_GetValue(factory, "DebugZones");
	if (value == 0)
		return;
	token = strtok_r(value, " ,\t|", &save);
	if (token == 0) {
		zones = 0;
	} else {
		zones = 0;
		do {
			zones |= (uint32_t)name_to_int(filter_debugzone_name_map.bytes,
						      token);
			token = strtok_r(0, " ,\t|", &save);
		} while (token != 0);
	}
	_SD_Filter_SetDebugZones(zones);
}

