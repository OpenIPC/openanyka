// SPDX-License-Identifier: MIT
/* libakaudiofilter/parse_pcmbuf_param.c: reconstructed from the machine code of Anyka's AK3918AV130
 * libakaudiofilter, which is published without its source.
 */

void parse_pcmbuf_param(void *factory, void *pcmbuf_param);

extern char *SD_ParamFactory_GetValue(void *factory, const char *name);
extern int str_to_int(const char *str);

void parse_pcmbuf_param(void *factory, void *pcmbuf_param)
{
	char *value;

	value = SD_ParamFactory_GetValue(factory, "InputSampleRate");
	if (value != 0)
		*(int *)pcmbuf_param = str_to_int(value);
	value = SD_ParamFactory_GetValue(factory, "OutputSampleRate");
	if (value != 0)
		*((int *)pcmbuf_param + 1) = str_to_int(value);
	value = SD_ParamFactory_GetValue(factory, "bufSize");
	if (value != 0)
		*((int *)pcmbuf_param + 2) = str_to_int(value);
	value = SD_ParamFactory_GetValue(factory, "frameSize");
	if (value != 0)
		*(short *)((char *)pcmbuf_param + 12) = (short)str_to_int(value);
	value = SD_ParamFactory_GetValue(factory, "upperBound");
	if (value == 0)
		return;
	*(int *)((char *)pcmbuf_param + 16) = str_to_int(value);
}

