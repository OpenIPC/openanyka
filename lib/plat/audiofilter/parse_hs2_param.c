// SPDX-License-Identifier: MIT
/* libakaudiofilter/parse_hs2_param.c: reconstructed from the machine code of Anyka's AK3918AV130
 * libakaudiofilter, which is published without its source.
 */

void parse_hs2_param(void *factory, void *hs_param);

extern char *SD_ParamFactory_GetValue(void *factory, const char *name);
extern int str_to_int(const char *str);

void parse_hs2_param(void *factory, void *hs_param)
{
	char *value;

	value = SD_ParamFactory_GetValue(factory, "hsEna");
	if (value != 0)
		*(short *)hs_param = (short)str_to_int(value);
	value = SD_ParamFactory_GetValue(factory, "paprThr");
	if (value != 0)
		*(short *)((char *)hs_param + 2) = (short)str_to_int(value);
	value = SD_ParamFactory_GetValue(factory, "pnprThr");
	if (value != 0)
		*(short *)((char *)hs_param + 4) = (short)str_to_int(value);
	value = SD_ParamFactory_GetValue(factory, "phprThr");
	if (value != 0)
		*(short *)((char *)hs_param + 6) = (short)str_to_int(value);
	value = SD_ParamFactory_GetValue(factory, "ipmpThr");
	if (value != 0)
		*(short *)((char *)hs_param + 8) = (short)str_to_int(value);
	value = SD_ParamFactory_GetValue(factory, "ipmpCanNumFrames");
	if (value != 0)
		*(short *)((char *)hs_param + 10) = (short)str_to_int(value);
	value = SD_ParamFactory_GetValue(factory, "durationMs");
	if (value != 0)
		*(short *)((char *)hs_param + 12) = (short)str_to_int(value);
	value = SD_ParamFactory_GetValue(factory, "ptprThr");
	if (value != 0)
		*(short *)((char *)hs_param + 14) = (short)str_to_int(value);
	value = SD_ParamFactory_GetValue(factory, "imsdThr");
	if (value != 0)
		*(short *)((char *)hs_param + 16) = (short)str_to_int(value);
	value = SD_ParamFactory_GetValue(factory, "imsdHisNumFrames");
	if (value == 0)
		return;
	*(short *)((char *)hs_param + 18) = (short)str_to_int(value);
}

