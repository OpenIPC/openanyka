// SPDX-License-Identifier: MIT
/* libakaudiofilter/parse_echo_param.c: reconstructed from the machine code of Anyka's AK3918AV130
 * libakaudiofilter, which is published without its source.
 */
#include <stdint.h>
#include <string.h>
#include <stdio.h>

/* SDK parse_echo_param.o: data, in the stock object's order */
union echo_eqmode_name_map_u { const void *w[6]; char bytes[24]; };
union echo_eqbypass_name_map_u { const void *w[8]; char bytes[32]; };
union echo_eqbandtype_name_map_u { const void *w[22]; char bytes[88]; };
union echo_debugzone_name_map_u { const void *w[28]; char bytes[112]; };
union graph_debugzone_name_map_u { const void *w[30]; char bytes[120]; };
union echo_mode_name_map_u { const void *w[10]; char bytes[40]; };

static void print_nr_help(void);
static void print_volume_help(void);
static void print_hs_help(void);
static void parse_echo_nr_param(void *factory, int *nr_load, int *nr_param);
static void parse_echo_hs_param(void *factory, int *hs_load, int *hs_param);
static void parse_echo_common_param(void *factory);
static void parse_echo_eq_param(void *factory, int *eq_load, void *eq_param);
static void parse_volume_param(void *factory, int *vol_load, void *vol_param);
static char *float_to_str(const char *fmt, float value);
static int stringize_nr_param(char *buf, int *param);
static int stringize_hs_param(char *buf, int *param);
static int stringize_volume_param(char *buf, int *param);
static int stringize_eq_param(char *buf, void *eq_param);
static void print_common_help(void);
static void print_eq_help(void);
static void print_echo_aslc_help(void);
static void parse_echo_aslc_param(void *factory, int *aslc_load, void *aslc_param);
static int stringize_common_param(void *hEcho);
int _SD_Echo_SetFarPathParam(void *hEcho, void *factory);
int _SD_Echo_SetNearPathParam(void *hEcho, void *factory);
char *_SD_Echo_GetFarPathParamString(void *hEcho);
char *_SD_Echo_GetNearPathParamString(void *hEcho);
void _SD_Echo_PrintFarPathParamHelp(void);
void _SD_Echo_PrintNearPathParamHelp(void);

extern uintptr_t **g_sdlib_cb_V2_2;
extern char *SD_ParamFactory_GetValue(void *factory, const char *name);
extern int str_to_int(const char *str);
extern int32_t name_to_int(const void *map, const char *name);
extern void _SD_Echo_SetDebugZones(uint32_t debugZones);
extern void SD_Graph_SetDebugZones(uint32_t debugZones);
extern void SD_ParamFactory_SetDebugZones(uint32_t debugZones);
extern void parse_filter_common_param(void *factory, void *filter_info);
extern const char filter_debugzone_name_map[];
static __thread int32_t clearAll __attribute__((tls_model("local-dynamic")));
extern double str_to_float(const char *str);
extern int str_to_pcm(const char *str);
static char g_strFloatingNum_6978[10];
static char *float_to_str(const char *fmt, float value);
extern const char *int_to_name(const void *map, int32_t value);
extern char *print_map_names(const void *map, const char *sep);
extern const char aslc_preset_name_map[];
static __thread char g_strCmdLine[1024] __attribute__((tls_model("local-dynamic")));
extern const char STR_API_CHECK_FAIL_V2_2[];
extern uint32_t sdecho_global_zone_mask;
static void parse_echo_common_param(void *factory);
static void parse_echo_eq_param(void *factory, int *eq_load, void *eq_param);
static void parse_echo_nr_param(void *factory, int *nr_load, int *nr_param);
static void parse_echo_hs_param(void *factory, int *hs_load, int *hs_param);
static void parse_echo_aslc_param(void *factory, int *aslc_load, void *aslc_param);
static void parse_volume_param(void *factory, int *vol_load, void *vol_param);
extern int _SD_Echo_GetFarEqParam(void *hEcho, void *eq_param);
extern int _SD_Echo_GetFarNrParam(void *hEcho, void *nr_param);
extern int _SD_Echo_GetFarHowlingSuppressParam(void *hEcho, void *hs_param);
extern int _SD_Echo_GetFarVolumeParam(void *hEcho, void *vol_param);
extern int _SD_Echo_GetFarAslcParam(void *hEcho, void *aslc_param);
extern int _SD_Echo_SetFarEqParam(void *hEcho, int load_module, void *eq_param);
extern int _SD_Echo_SetFarNrParam(void *hEcho, int load_module, void *nr_param);
extern int _SD_Echo_SetFarHowlingSuppressParam(void *hEcho, int load_module,
					       void *hs_param);
extern int _SD_Echo_SetFarAslcParam(void *hEcho, int load_module, void *aslc_param);
extern int _SD_Echo_SetFarVolumeParam(void *hEcho, int load_module, void *vol_param);
extern int16_t agc_lookahead_time;
extern int16_t agc_far_fadeout_time;
extern const char *SD_ParamFactory_GetValueAsynchronous(void *factory,
							const char *name);
extern int _SD_Echo_GetNrParam(void *hEcho, void *nr_param);
extern int _SD_Echo_GetRnnoiseParam(void *hEcho, void *rnnoise_param);
extern int _SD_Echo_GetAIDenoiseParam(void *hEcho, void *aidenoise_param);
extern int _SD_Echo_GetDencParam(void *hEcho, void *denc_param);
extern int _SD_Echo_GetNearEqParam(void *hEcho, void *eq_param);
extern int _SD_Echo_GetAecParam(void *hEcho, void *aec_param);
extern int _SD_Echo_GetAgcParam(void *hEcho, void *agc_param);
extern int _SD_Echo_GetNearHowlingSuppressParam(void *hEcho, void *hs_param);
extern int _SD_Echo_GetNearVolumeParam(void *hEcho, void *vol_param);
extern int _SD_Echo_GetNearAslcParam(void *hEcho, void *aslc_param);
extern int _SD_Echo_SetDencParam(void *hEcho, int load_module, void *denc_param);
extern int _SD_Echo_SetNearEqParam(void *hEcho, int load_module, void *eq_param);
extern int _SD_Echo_SetAecParam(void *hEcho, int load, void *aec_param);
extern int _SD_Echo_SetRnnoiseParam(void *echo, int load_module,
				    void *rnnoise_param);
extern int _SD_Echo_SetNrParam(void *hEcho, int load_module, void *nr_param);
extern int _SD_Echo_SetAgcParam(void *hEcho, int load_module, void *agc_param);
extern int _SD_Echo_SetAIDenoiseParam(void *echo, int load_module,
				      void *aidenoise_param);
extern int _SD_Echo_SetNearHowlingSuppressParam(void *hEcho, int load_module,
						void *hs_param);
extern int _SD_Echo_SetNearAslcParam(void *hEcho, int load_module,
				     void *aslc_param);
extern int _SD_Echo_SetNearVolumeParam(void *hEcho, int load_module,
				       void *vol_param);
static int stringize_common_param(void *hEcho);
static int stringize_eq_param(char *buf, void *eq_param);
static int stringize_nr_param(char *buf, int *param);
static int stringize_hs_param(char *buf, int *param);
static int stringize_volume_param(char *buf, int *param);
static void print_common_help(void);
static void print_eq_help(void);
static void print_nr_help(void);
static void print_hs_help(void);
static void print_volume_help(void);
static void print_echo_aslc_help(void);

static union echo_eqmode_name_map_u echo_eqmode_name_map = { { "normal", 0, "user", (const void *)0x7, 0, 0 } };
static union echo_eqbypass_name_map_u echo_eqbypass_name_map = { { "bypass", (const void *)0x1, "enable", 0, "disable", (const void *)0x1, 0, 0 } };
static char g_strFloatingNum_6978[10];
static union echo_eqbandtype_name_map_u echo_eqbandtype_name_map = { { "hpf", (const void *)0x1, "HPF", (const void *)0x1, "lpf", (const void *)0x2, "LPF", (const void *)0x2, "hsf", (const void *)0x3, "HSF", (const void *)0x3, "lsf", (const void *)0x4, "LSF", (const void *)0x4, "pf1", (const void *)0x5, "PF1", (const void *)0x5, 0, 0 } };
union echo_debugzone_name_map_u echo_debugzone_name_map = { { "error", (const void *)0x1, "warning", (const void *)0x2, "info", (const void *)0x4, "function", (const void *)0x8, "param", (const void *)0x10, "trace", (const void *)0x20, "open", (const void *)0x40, "close", (const void *)0x80, "event", (const void *)0x100, "verbose", (const void *)0x8000, "default", (const void *)0x1d7, "far_path", (const void *)0x40000, "near_path", (const void *)0x80000, 0, 0 } };
union graph_debugzone_name_map_u graph_debugzone_name_map = { { "error", (const void *)0x1, "warning", (const void *)0x2, "info", (const void *)0x4, "function", (const void *)0x8, "param", (const void *)0x10, "trace", (const void *)0x20, "open", (const void *)0x40, "close", (const void *)0x80, "event", (const void *)0x100, "verbose", (const void *)0x8000, "default", (const void *)0x3, "minimum", (const void *)0x3, "debug1", (const void *)0x10000, "debug2", (const void *)0x20000, 0, 0 } };
union echo_mode_name_map_u echo_mode_name_map = { { "ai_normal", (const void *)0x37, "ai_micArrayProcess", (const void *)0x77, "ai_getAecFrame", (const void *)0x20, "ao_normal", (const void *)0x801e, 0, 0 } };
static __thread int32_t clearAll __attribute__((tls_model("local-dynamic")));
static __thread char g_strCmdLine[1024] __attribute__((tls_model("local-dynamic")));

static void print_nr_help(void)
{
	void (*printf_cb)(const char *, ...) =
		(void (*)(const char *, ...))((uintptr_t *)g_sdlib_cb_V2_2)[2];

	printf_cb("  nrLoad={1|0}                      load nr? default is nrEna\n");
	printf_cb = (void (*)(const char *, ...))((uintptr_t *)g_sdlib_cb_V2_2)[2];
	printf_cb("  nrEna={1|0}                       enable nr?\n");
	printf_cb = (void (*)(const char *, ...))((uintptr_t *)g_sdlib_cb_V2_2)[2];
	printf_cb("  noiseSuppressDb=<input_int>\n");
}

static void print_volume_help(void)
{
	void (*printf_cb)(const char *, ...) =
		(void (*)(const char *, ...))((uintptr_t *)g_sdlib_cb_V2_2)[2];

	printf_cb("  volLoad={1|0}                     load volume control? default is decided by whether vol_dB is set\n");
	printf_cb = (void (*)(const char *, ...))((uintptr_t *)g_sdlib_cb_V2_2)[2];
	printf_cb("  limit=<input_value>               input_val can be pcm value, x.xxdB or x.xxFS\n");
	printf_cb = (void (*)(const char *, ...))((uintptr_t *)g_sdlib_cb_V2_2)[2];
	printf_cb("  vol_dB={x.xxdB}\n");
}

static void print_hs_help(void)
{
	void (*printf_cb)(const char *, ...) =
		(void (*)(const char *, ...))((uintptr_t *)g_sdlib_cb_V2_2)[2];

	printf_cb("  hsLoad={1|0}                      load hs? default is hsEna\n");
	printf_cb = (void (*)(const char *, ...))((uintptr_t *)g_sdlib_cb_V2_2)[2];
	printf_cb("  hsEna={1|0}                       enable hs?\n");
	printf_cb = (void (*)(const char *, ...))((uintptr_t *)g_sdlib_cb_V2_2)[2];
	printf_cb("  hsAlgorithm={0|1|2}               use algorithm 1 or 2\n");
	printf_cb = (void (*)(const char *, ...))((uintptr_t *)g_sdlib_cb_V2_2)[2];
	printf_cb("  hsDurationMs=<input_int>\n");
	printf_cb = (void (*)(const char *, ...))((uintptr_t *)g_sdlib_cb_V2_2)[2];
	printf_cb("  paprThr=<input_int>\n");
	printf_cb = (void (*)(const char *, ...))((uintptr_t *)g_sdlib_cb_V2_2)[2];
	printf_cb("  pnprThr=<input_int>\n");
	printf_cb = (void (*)(const char *, ...))((uintptr_t *)g_sdlib_cb_V2_2)[2];
	printf_cb("  phprThr=<input_int>\n");
	printf_cb = (void (*)(const char *, ...))((uintptr_t *)g_sdlib_cb_V2_2)[2];
	printf_cb("  ptprThr=<input_int>\n");
}

static void parse_echo_nr_param(void *factory, int *nr_load, int *nr_param)
{
	char *value;

	value = SD_ParamFactory_GetValue(factory, "nrEna");
	if (value != 0) {
		int n = str_to_int(value);

		nr_param[0] = n;
		nr_load[0] = n;
	}
	value = SD_ParamFactory_GetValue(factory, "nrLoad");
	if (value != 0)
		nr_load[0] = str_to_int(value);
	value = SD_ParamFactory_GetValue(factory, "noiseSuppressDb");
	if (value == 0)
		return;
	*(short *)(nr_param + 1) = (short)str_to_int(value);
}

static void parse_echo_hs_param(void *factory, int *hs_load, int *hs_param)
{
	char *value;

	value = SD_ParamFactory_GetValue(factory, "hsEna");
	if (value != 0) {
		int n = str_to_int(value);

		hs_param[0] = n;
		hs_load[0] = n;
	}
	value = SD_ParamFactory_GetValue(factory, "hsLoad");
	if (value != 0)
		hs_load[0] = str_to_int(value);
	value = SD_ParamFactory_GetValue(factory, "hsAlgorithm");
	if (value != 0)
		hs_param[1] = str_to_int(value);
	value = SD_ParamFactory_GetValue(factory, "hsDurationMs");
	if (value != 0)
		*(short *)(hs_param + 2) = (short)str_to_int(value);
	value = SD_ParamFactory_GetValue(factory, "paprThr");
	if (value != 0)
		*(short *)((char *)hs_param + 10) = (short)str_to_int(value);
	value = SD_ParamFactory_GetValue(factory, "pnprThr");
	if (value != 0)
		*(short *)(hs_param + 3) = (short)str_to_int(value);
	value = SD_ParamFactory_GetValue(factory, "phprThr");
	if (value != 0)
		*(short *)((char *)hs_param + 14) = (short)str_to_int(value);
	value = SD_ParamFactory_GetValue(factory, "ptprThr");
	if (value == 0)
		return;
	*(short *)(hs_param + 4) = (short)str_to_int(value);
}

static void parse_echo_common_param(void *factory)
{
	char filter_info[228];
	char *value;
	char *token;
	uint32_t zones;

	clearAll = str_to_int(SD_ParamFactory_GetValue(factory, "clearAll"));

	value = SD_ParamFactory_GetValue(factory, "echo_DebugZones");
	if (value != 0) {
		token = strtok_r(value, " ,\t|", (char **)filter_info);
		if (token == 0) {
			zones = 0;
		} else {
			zones = 0;
			do {
				zones |= (uint32_t)name_to_int(echo_debugzone_name_map.bytes,
							      token);
				token = strtok_r(0, " ,\t|", (char **)filter_info);
			} while (token != 0);
		}
		_SD_Echo_SetDebugZones(zones);
	}

	value = SD_ParamFactory_GetValue(factory, "graph_DebugZones");
	if (value != 0) {
		token = strtok_r(value, " ,\t|", (char **)filter_info);
		if (token == 0) {
			zones = 0;
		} else {
			zones = 0;
			do {
				zones |= (uint32_t)name_to_int(graph_debugzone_name_map.bytes,
							      token);
				token = strtok_r(0, " ,\t|", (char **)filter_info);
			} while (token != 0);
		}
		SD_Graph_SetDebugZones(zones);
	}

	value = SD_ParamFactory_GetValue(factory, "paramFactory_DebugZones");
	if (value != 0) {
		token = strtok_r(value, " ,\t|", (char **)filter_info);
		if (token == 0) {
			zones = 0;
		} else {
			zones = 0;
			do {
				zones |= (uint32_t)name_to_int(filter_debugzone_name_map,
							      token);
				token = strtok_r(0, " ,\t|", (char **)filter_info);
			} while (token != 0);
		}
		SD_ParamFactory_SetDebugZones(zones);
	}

	parse_filter_common_param(factory, filter_info);
}

static void parse_echo_eq_param(void *factory, int *eq_load, void *eq_param)
{
	char *value;
	char *save;
	char *token;
	int bands;
	int i;

	value = SD_ParamFactory_GetValue(factory, "eqmode");
	if (value != 0) {
		*(int32_t *)eq_param = name_to_int(echo_eqmode_name_map.bytes, value);
		*eq_load = 1;
	}
	value = SD_ParamFactory_GetValue(factory, "eqLoad");
	if (value != 0)
		*eq_load = str_to_int(value);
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
			(unsigned char)name_to_int(echo_eqbandtype_name_map.bytes, token);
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
			(unsigned char)name_to_int(echo_eqbypass_name_map.bytes, token);
	}
}

static void parse_volume_param(void *factory, int *vol_load, void *vol_param)
{
	char *value;

	value = SD_ParamFactory_GetValue(factory, "limit");
	if (value != 0)
		*(int *)vol_param = str_to_pcm(value);
	value = SD_ParamFactory_GetValue(factory, "vol_dB");
	if (value != 0) {
		*((int *)vol_param + 1) = (int)(str_to_float(value) * 1024.0);
		*vol_load = 1;
	}
	value = SD_ParamFactory_GetValue(factory, "volLoad");
	if (value != 0)
		*vol_load = str_to_int(value);
}

static char *float_to_str(const char *fmt, float value)
{
	char *p;
	char *dot;
	char c;

	sprintf(g_strFloatingNum_6978, fmt, value);
	c = g_strFloatingNum_6978[0];
	if (c != '\0') {
		p = g_strFloatingNum_6978;
		dot = 0;
		for (;;) {
			if (c == '.')
				dot = p;
			c = p[1];
			if (c == '\0')
				break;
			p++;
		}
		if (dot != 0) {
			c = *p;
			while (c == '0') {
				*p = '\0';
				p--;
				c = *p;
			}
			if (c == '.')
				*p = '\0';
		}
	}
	return g_strFloatingNum_6978;
}

static int stringize_nr_param(char *buf, int *param)
{
	char *p;

	sprintf(buf, "--nrEna=%d ", param[0]);
	p = buf;
	while (*p != '\0')
		p++;
	sprintf(p, "--noiseSuppressDb=%d ", *(short *)(param + 1));
	while (*p != '\0')
		p++;
	return (int)(p - buf);
}

static int stringize_hs_param(char *buf, int *param)
{
	char *p;

	sprintf(buf, "--hsEna=%d ", param[0]);
	p = buf;
	while (*p != '\0')
		p++;
	sprintf(p, "--hsAlgorithm=%d ", param[1]);
	while (*p != '\0')
		p++;
	sprintf(p, "--hsDurationMs=%d ", *(short *)((char *)param + 8));
	while (*p != '\0')
		p++;
	sprintf(p, "--paprThr=%d ", *(short *)((char *)param + 10));
	while (*p != '\0')
		p++;
	sprintf(p, "--pnprThr=%d ", *(short *)((char *)param + 12));
	while (*p != '\0')
		p++;
	sprintf(p, "--phprThr=%d ", *(short *)((char *)param + 14));
	while (*p != '\0')
		p++;
	sprintf(p, "--ptprThr=%d ", *(short *)((char *)param + 16));
	while (*p != '\0')
		p++;
	return (int)(p - buf);
}

static int stringize_volume_param(char *buf, int *param)
{
	char *p;

	sprintf(buf, "--limit=%sFS ", float_to_str("%0.2f", (float)param[0] * (1.0f / 32768.0f)));
	p = buf;
	if (*p != 0) {
		do {
			p++;
		} while (*p != 0);
	}
	sprintf(p, "--vol_dB=%sdB ", float_to_str("%0.2f", (float)param[1] * (1.0f / 1024.0f)));
	if (*p != 0) {
		do {
			p++;
		} while (*p != 0);
	}
	return (int)(p - buf);
}

/*
 * Remaining uncertainty: the stack frame leaves about 1004 bytes for the
 * bands scratch string; 1024 is used here. Closing quote always overwrites
 * the last two bytes of that scratch string, matching stock.
 */
static int stringize_eq_param(char *buf, void *eq_param)
{
	char *p;
	char *bp;
	char bands[1024];
	const char *name;
	int bands_n;
	int i;

	name = int_to_name(echo_eqmode_name_map.bytes, *(int32_t *)eq_param);
	if (name == 0)
		name = "unknown";
	sprintf(buf, "--eqmode=%s ", name);
	p = buf;
	if (*p != '\0') {
		do {
			p++;
		} while (*p != '\0');
	}

	sprintf(p, "--preGain=%0.2fdB ",
		(double)((float)*(int16_t *)((char *)eq_param + 4) *
			 (1.0f / 1024.0f)));
	if (*p != '\0') {
		do {
			p++;
		} while (*p != '\0');
	}

	bands_n = *(int32_t *)((char *)eq_param + 8);
	sprintf(bands, "\"%d, ", bands_n);
	bp = bands;
	if (*bp != '\0') {
		do {
			bp++;
		} while (*bp != '\0');
	}

	if (bands_n > 0) {
		for (i = 0; i < bands_n; i++) {
			name = int_to_name(echo_eqbandtype_name_map.bytes,
					   *((unsigned char *)eq_param + 0x5c + i));
			if (name == 0)
				name = "unknown";
			sprintf(bp, "%s %d %sdB ", name,
				*(int32_t *)((char *)eq_param + 12 + i * 4),
				float_to_str("%0.2f",
					     (float)*(int16_t *)((char *)eq_param +
								 0x34 + i * 2) *
						     (1.0f / 1024.0f)));
			if (*bp != '\0') {
				do {
					bp++;
				} while (*bp != '\0');
			}
			name = int_to_name(echo_eqbypass_name_map.bytes,
					   *((unsigned char *)eq_param + 0x66 + i));
			if (name == 0)
				name = "unknown";
			sprintf(bp, "%s %s, ",
				float_to_str("%0.2f",
					     (float)*(uint16_t *)((char *)eq_param +
								  0x48 + i * 2) *
						     (1.0f / 1024.0f)),
				name);
			if (*bp != '\0') {
				do {
					bp++;
				} while (*bp != '\0');
			}
		}
	}

	bp -= 2;
	sprintf(bp, "\"");
	if (*bp != '\0') {
		do {
			bp++;
		} while (*bp != '\0');
	}

	sprintf(p, "--bands=%s ", bands);
	if (*p != '\0') {
		do {
			p++;
		} while (*p != '\0');
	}
	return (int)(p - buf);
}

static void print_common_help(void)
{
	void (*printf_cb)(const char *, ...);
	char *names;

	printf_cb = (void (*)(const char *, ...))((uintptr_t *)g_sdlib_cb_V2_2)[2];
	printf_cb("  clearAll={1|0}                     clear all params of this path. defaut: 0\n");
	printf_cb = (void (*)(const char *, ...))((uintptr_t *)g_sdlib_cb_V2_2)[2];
	printf_cb("  echo_DebugZones=\"<zone_name> ...\"\n");
	printf_cb = (void (*)(const char *, ...))((uintptr_t *)g_sdlib_cb_V2_2)[2];
	names = print_map_names(echo_debugzone_name_map.bytes, ", ");
	printf_cb("      zone_name(s) can be {%s}, divided by space, ',' or '|'\n", names);
	printf_cb = (void (*)(const char *, ...))((uintptr_t *)g_sdlib_cb_V2_2)[2];
	printf_cb("  graph_DebugZones=\"<zone_name> ...\"\n");
	printf_cb = (void (*)(const char *, ...))((uintptr_t *)g_sdlib_cb_V2_2)[2];
	names = print_map_names(graph_debugzone_name_map.bytes, ", ");
	printf_cb("      zone_name(s) can be {%s}, divided by space, ',' or '|'\n", names);
	printf_cb = (void (*)(const char *, ...))((uintptr_t *)g_sdlib_cb_V2_2)[2];
	printf_cb("  filter_DebugZones=\"<zone_name> ...\"\n");
	printf_cb = (void (*)(const char *, ...))((uintptr_t *)g_sdlib_cb_V2_2)[2];
	names = print_map_names(filter_debugzone_name_map, ", ");
	printf_cb("      zone_name(s) can be {%s}, divided by space, ',' or '|'\n", names);
	printf_cb = (void (*)(const char *, ...))((uintptr_t *)g_sdlib_cb_V2_2)[2];
	printf_cb("  paramFactory_DebugZones=\"<zone_name> ...\"\n");
	printf_cb = (void (*)(const char *, ...))((uintptr_t *)g_sdlib_cb_V2_2)[2];
	names = print_map_names(filter_debugzone_name_map, ", ");
	printf_cb("      zone_name(s) can be {%s}, divided by space, ',' or '|'\n", names);
}

static void print_eq_help(void)
{
	void (*printf_cb)(const char *, ...);
	char *names;

	printf_cb = (void (*)(const char *, ...))((uintptr_t *)g_sdlib_cb_V2_2)[2];
	printf_cb("  eqLoad={1|0}                      load eq? default is whether eqmode is set\n");
	printf_cb = (void (*)(const char *, ...))((uintptr_t *)g_sdlib_cb_V2_2)[2];
	names = print_map_names(echo_eqmode_name_map.bytes, " | ");
	printf_cb("  eqmode={ %s }\n", names);
	printf_cb = (void (*)(const char *, ...))((uintptr_t *)g_sdlib_cb_V2_2)[2];
	printf_cb("  preGain={x.xxdB}\n");
	printf_cb = (void (*)(const char *, ...))((uintptr_t *)g_sdlib_cb_V2_2)[2];
	printf_cb("  bands=\"<#band>, <band0_param>, <band1_param>, ...\"\n");
	printf_cb = (void (*)(const char *, ...))((uintptr_t *)g_sdlib_cb_V2_2)[2];
	printf_cb("      each <bandx_param> is a set of <type> <freq_Hz> <gain_dB> <Q> <bypass>\n");
	printf_cb = (void (*)(const char *, ...))((uintptr_t *)g_sdlib_cb_V2_2)[2];
	names = print_map_names(echo_eqbandtype_name_map.bytes, ", ");
	printf_cb("      type is one of { %s }\n", names);
	printf_cb = (void (*)(const char *, ...))((uintptr_t *)g_sdlib_cb_V2_2)[2];
	names = print_map_names(echo_eqbypass_name_map.bytes, ", ");
	printf_cb("      bypass is one of { %s }\n", names);
}

static void print_echo_aslc_help(void)
{
	void (*printf_cb)(const char *, ...);
	char *names;

	printf_cb = (void (*)(const char *, ...))((uintptr_t *)g_sdlib_cb_V2_2)[2];
	printf_cb("  aslcLoad={1|0}\n");
	printf_cb = (void (*)(const char *, ...))((uintptr_t *)g_sdlib_cb_V2_2)[2];
	printf_cb("  aslcEna={1|0}\n");
	printf_cb = (void (*)(const char *, ...))((uintptr_t *)g_sdlib_cb_V2_2)[2];
	printf_cb("  aslcLimitLevel=<input_val>        input_val can be pcm value, x.xxdB or x.xxFS\n");
	printf_cb = (void (*)(const char *, ...))((uintptr_t *)g_sdlib_cb_V2_2)[2];
	printf_cb("  aslcStartLevel=<input_val>        input_val can be pcm value, x.xxdB or x.xxFS\n");
	printf_cb = (void (*)(const char *, ...))((uintptr_t *)g_sdlib_cb_V2_2)[2];
	printf_cb("  jointChannels={0|1|2}\n");
	printf_cb = (void (*)(const char *, ...))((uintptr_t *)g_sdlib_cb_V2_2)[2];
	printf_cb("  lookAheadTime=<input_ms>\n");
	printf_cb = (void (*)(const char *, ...))((uintptr_t *)g_sdlib_cb_V2_2)[2];
	printf_cb("  gainAttackTime=<input_ms>\n");
	printf_cb = (void (*)(const char *, ...))((uintptr_t *)g_sdlib_cb_V2_2)[2];
	printf_cb("  gainReleaseTime=<input_ms>\n");
	printf_cb = (void (*)(const char *, ...))((uintptr_t *)g_sdlib_cb_V2_2)[2];
	names = print_map_names(aslc_preset_name_map, " | ");
	printf_cb("  aslcPreset={ %s }\n", names);
	printf_cb = (void (*)(const char *, ...))((uintptr_t *)g_sdlib_cb_V2_2)[2];
	printf_cb("  vol_dB={x.xxdB}\n");
	printf_cb = (void (*)(const char *, ...))((uintptr_t *)g_sdlib_cb_V2_2)[2];
	printf_cb("  milestone=\"<num_of_milestone>, <stone_0>, <stone_1>, ...\"\n");
	printf_cb = (void (*)(const char *, ...))((uintptr_t *)g_sdlib_cb_V2_2)[2];
	printf_cb("    each <stone_x> is a set of <x_value> <y_value>, values can be pcm value, x.xxdB or x.xxFS\n");
}

static void parse_echo_aslc_param(void *factory, int *aslc_load, void *aslc_param)
{
	char *param = aslc_param;
	char *value;
	char *save;
	int nstone;
	int i;
	int16_t limit;

	value = SD_ParamFactory_GetValue(factory, "aslcEna");
	if (value != 0) {
		*param = (char)str_to_int(value);
		*aslc_load = 1;
	}
	value = SD_ParamFactory_GetValue(factory, "aslcLoad");
	if (value != 0)
		*aslc_load = str_to_int(value);
	value = SD_ParamFactory_GetValue(factory, "aslcLimitLevel");
	if (value != 0)
		*(int16_t *)(param + 2) = (int16_t)str_to_pcm(value);
	value = SD_ParamFactory_GetValue(factory, "aslcStartLevel");
	if (value != 0)
		*(int16_t *)(param + 4) = (int16_t)str_to_pcm(value);
	value = SD_ParamFactory_GetValue(factory, "jointChannels");
	if (value != 0)
		*(int16_t *)(param + 12) = (int16_t)str_to_int(value);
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
			name_to_int(aslc_preset_name_map, value);
}

/* stock: stringize_common_param.constprop.1, buffer folded to g_strCmdLine */
static int stringize_common_param(void *hEcho)
{
	char *p;
	const char *mode;

	sprintf(g_strCmdLine, "--pathId=%d ", *((unsigned char *)hEcho + 7));
	p = g_strCmdLine;
	if (*p != '\0') {
		do {
			p++;
		} while (*p != '\0');
	}
	mode = int_to_name(echo_mode_name_map.bytes, *(uint16_t *)((char *)hEcho + 8));
	if (mode != 0)
		sprintf(p, "--pathMode=%s ", mode);
	else
		sprintf(p, "--pathMode=0x%x ", *(uint16_t *)((char *)hEcho + 8));
	if (*p != '\0') {
		do {
			p++;
		} while (*p != '\0');
	}
	return (int)(p - g_strCmdLine);
}

/*
 * g_sdlib_cb_V2_2 holds the callback table pointer; stock indexes it directly.
 * Stock leaves vol_param untouched when _SD_Echo_GetFarVolumeParam fails
 * and only clears vol_load. Volume is applied only when aslc_load is 0
 * after parse_echo_aslc_param.
 */
int _SD_Echo_SetFarPathParam(void *hEcho, void *factory)
{
	uintptr_t *cb;
	void (*printf_cb)(const char *, ...);
	int eq_load;
	int nr_load;
	int hs_load;
	int vol_load;
	int aslc_load;
	int ret;
	unsigned char eq_param[0x84] __attribute__((aligned(4)));
	unsigned char nr_param[8] __attribute__((aligned(4)));
	unsigned char hs_param[0x14] __attribute__((aligned(4)));
	unsigned char vol_param[8] __attribute__((aligned(4)));
	unsigned char aslc_param[0x74] __attribute__((aligned(4)));

	if (hEcho == 0) {
		cb = (uintptr_t *)g_sdlib_cb_V2_2;
		printf_cb = (void (*)(const char *, ...))cb[2];
		printf_cb(STR_API_CHECK_FAIL_V2_2, "_SD_Echo_SetFarPathParam",
			  "hEcho");
		return 0;
	}
	if (factory == 0) {
		cb = (uintptr_t *)g_sdlib_cb_V2_2;
		printf_cb = (void (*)(const char *, ...))cb[2];
		printf_cb(STR_API_CHECK_FAIL_V2_2, "_SD_Echo_SetFarPathParam",
			  "factory");
		return 0;
	}
	if ((sdecho_global_zone_mask & 8) != 0) {
		cb = (uintptr_t *)g_sdlib_cb_V2_2;
		printf_cb = (void (*)(const char *, ...))cb[2];
		printf_cb("## ++ %s (%p)\n", "_SD_Echo_SetFarPathParam", hEcho);
	}

	parse_echo_common_param(factory);
	if (clearAll == 0) {
		eq_load = 1;
		nr_load = 1;
		hs_load = 1;
		vol_load = 1;
		aslc_load = 1;
		if (_SD_Echo_GetFarEqParam(hEcho, eq_param) <= 0) {
			eq_load = 0;
			memset(eq_param, 0, 0x84);
		}
		if (_SD_Echo_GetFarNrParam(hEcho, nr_param) <= 0) {
			nr_load = 0;
			memset(nr_param, 0, 8);
		}
		if (_SD_Echo_GetFarHowlingSuppressParam(hEcho, hs_param) <= 0) {
			hs_load = 0;
			memset(hs_param, 0, 0x14);
		}
		if (_SD_Echo_GetFarVolumeParam(hEcho, vol_param) <= 0)
			vol_load = 0;
		if (_SD_Echo_GetFarAslcParam(hEcho, aslc_param) <= 0) {
			aslc_load = 0;
			memset(aslc_param, 0, 0x74);
		}
	} else {
		eq_load = 0;
		nr_load = 0;
		hs_load = 0;
		vol_load = 0;
		aslc_load = 0;
		memset(eq_param, 0, 0x84);
		memset(nr_param, 0, 8);
		memset(hs_param, 0, 0x14);
		memset(vol_param, 0, 8);
		memset(aslc_param, 0, 0x74);
	}

	parse_echo_eq_param(factory, &eq_load, eq_param);
	_SD_Echo_SetFarEqParam(hEcho, eq_load, eq_param);
	parse_echo_nr_param(factory, &nr_load, (int *)nr_param);
	_SD_Echo_SetFarNrParam(hEcho, nr_load, nr_param);
	parse_echo_hs_param(factory, &hs_load, (int *)hs_param);
	_SD_Echo_SetFarHowlingSuppressParam(hEcho, hs_load, hs_param);
	aslc_load = 0;
	parse_echo_aslc_param(factory, &aslc_load, aslc_param);
	ret = _SD_Echo_SetFarAslcParam(hEcho, aslc_load, aslc_param);
	if (aslc_load == 0) {
		parse_volume_param(factory, &vol_load, vol_param);
		ret = _SD_Echo_SetFarVolumeParam(hEcho, vol_load, vol_param);
	}
	if ((sdecho_global_zone_mask & 8) != 0) {
		cb = (uintptr_t *)g_sdlib_cb_V2_2;
		printf_cb = (void (*)(const char *, ...))cb[2];
		printf_cb("## -- %s (%p)\n", "_SD_Echo_SetFarPathParam", hEcho);
	}
	return ret;
}

/*
 * g_sdlib_cb_V2_2 holds the callback table pointer; stock indexes it directly.
 * NR, RNNoise and AIDenoise are fetched even when clearAll is set, then
 * memset on the clearAll path. As for the other modules, hs_load starts at 1
 * and is cleared when _SD_Echo_GetNearHowlingSuppressParam fails. Volume is applied only when
 * aslc_load is 0 after parse_echo_aslc_param. Stock leaves vol_param
 * untouched when _SD_Echo_GetNearVolumeParam fails and only clears vol_load.
 */
int _SD_Echo_SetNearPathParam(void *hEcho, void *factory)
{
	uintptr_t *cb;
	void (*printf_cb)(const char *, ...);
	char *value;
	char *token;
	char *save;
	int nr_load;
	int rnnoise_load;
	int aidenoise_load;
	int prev_nr_kind;
	int nr_was_active;
	int denc_load;
	int eq_load;
	int aec_load;
	int agc_load;
	int hs_load;
	int vol_load;
	int aslc_load;
	int n;
	int i;
	int ret;
	unsigned char nr_param[8] __attribute__((aligned(4)));
	unsigned char rnnoise_param[8] __attribute__((aligned(4)));
	unsigned char aidenoise_param[0x18] __attribute__((aligned(4)));
	unsigned char denc_param[0x78] __attribute__((aligned(4)));
	unsigned char eq_param[0x84] __attribute__((aligned(4)));
	unsigned char aec_param[0x14] __attribute__((aligned(4)));
	unsigned char agc_param[0x10] __attribute__((aligned(4)));
	unsigned char hs_param[0x14] __attribute__((aligned(4)));
	unsigned char vol_param[8] __attribute__((aligned(4)));
	unsigned char aslc_param[0x74] __attribute__((aligned(4)));

	if (hEcho == 0) {
		cb = (uintptr_t *)g_sdlib_cb_V2_2;
		printf_cb = (void (*)(const char *, ...))cb[2];
		printf_cb(STR_API_CHECK_FAIL_V2_2, "_SD_Echo_SetNearPathParam",
			  "hEcho");
		return 0;
	}
	if (factory == 0) {
		cb = (uintptr_t *)g_sdlib_cb_V2_2;
		printf_cb = (void (*)(const char *, ...))cb[2];
		printf_cb(STR_API_CHECK_FAIL_V2_2, "_SD_Echo_SetNearPathParam",
			  "factory");
		return 0;
	}
	if ((sdecho_global_zone_mask & 8) != 0) {
		cb = (uintptr_t *)g_sdlib_cb_V2_2;
		printf_cb = (void (*)(const char *, ...))cb[2];
		printf_cb("## ++ %s (%p)\n", "_SD_Echo_SetNearPathParam", hEcho);
	}

	parse_echo_common_param(factory);
	nr_load = 1;
	if (_SD_Echo_GetNrParam(hEcho, nr_param) > 0) {
		prev_nr_kind = 1;
	} else {
		nr_load = 0;
		prev_nr_kind = 0;
		memset(nr_param, 0, 8);
	}
	if (_SD_Echo_GetRnnoiseParam(hEcho, rnnoise_param) > 0) {
		rnnoise_load = 1;
		prev_nr_kind = 2;
	} else {
		rnnoise_load = 0;
		memset(rnnoise_param, 0, 8);
	}
	if (_SD_Echo_GetAIDenoiseParam(hEcho, aidenoise_param) > 0) {
		nr_was_active = 0;
		aidenoise_load = 1;
		prev_nr_kind = 3;
	} else {
		memset(aidenoise_param, 0, 0x18);
		aidenoise_load = 0;
		nr_was_active = prev_nr_kind == 1;
	}

	/* stock passes a stale stack word here when the module is loaded or
	 * clearAll is set; non-zero in practice, so start at 1 */
	hs_load = 1;
	if (clearAll == 0) {
		denc_load = 1;
		eq_load = 1;
		vol_load = 1;
		aslc_load = 1;
		if (_SD_Echo_GetDencParam(hEcho, denc_param) <= 0) {
			denc_load = 0;
			memset(denc_param, 0, 0x78);
		}
		if (_SD_Echo_GetNearEqParam(hEcho, eq_param) <= 0) {
			eq_load = 0;
			memset(eq_param, 0, 0x84);
		}
		if (_SD_Echo_GetAecParam(hEcho, aec_param) > 0) {
			aec_load = 1;
		} else {
			aec_load = 0;
			memset(aec_param, 0, 0x14);
		}
		if (_SD_Echo_GetAgcParam(hEcho, agc_param) > 0) {
			agc_load = 1;
		} else {
			agc_load = 0;
			memset(agc_param, 0, 0x10);
		}
		if (_SD_Echo_GetNearHowlingSuppressParam(hEcho, hs_param) <= 0) {
			hs_load = 0;
			memset(hs_param, 0, 0x14);
		}
		if (_SD_Echo_GetNearVolumeParam(hEcho, vol_param) <= 0)
			vol_load = 0;
		if (_SD_Echo_GetNearAslcParam(hEcho, aslc_param) <= 0) {
			aslc_load = 0;
			memset(aslc_param, 0, 0x74);
		}
	} else {
		denc_load = 0;
		eq_load = 0;
		aec_load = 0;
		agc_load = 0;
		vol_load = 0;
		aslc_load = 0;
		nr_load = 0;
		rnnoise_load = 0;
		aidenoise_load = 0;
		memset(denc_param, 0, 0x78);
		memset(eq_param, 0, 0x84);
		memset(aec_param, 0, 0x14);
		memset(nr_param, 0, 8);
		memset(rnnoise_param, 0, 8);
		memset(aidenoise_param, 0, 0x18);
		memset(agc_param, 0, 0x10);
		memset(hs_param, 0, 0x14);
		memset(vol_param, 0, 8);
		memset(aslc_param, 0, 0x74);
	}

	value = SD_ParamFactory_GetValue(factory, "dencLoad");
	if (value != 0)
		denc_load = str_to_int(value);
	value = SD_ParamFactory_GetValue(factory, "arrayGeometry");
	if (value != 0) {
		token = strtok_r(value, " ,\t", &save);
		n = str_to_int(token);
		*(int32_t *)(denc_param + 4) = n;
		if ((uint32_t)n > 4)
			*(int32_t *)(denc_param + 4) = 4;
		n = *(int32_t *)(denc_param + 4);
		if (n != 0) {
			for (i = 0; i < n; i++) {
				token = strtok_r(0, " ,\t", &save);
				*(int32_t *)(denc_param + 8 + i * 12) =
					(int)(str_to_float(token) * 32768.0);
				token = strtok_r(0, " ,\t", &save);
				*(int32_t *)(denc_param + 12 + i * 12) =
					(int)(str_to_float(token) * 32768.0);
				token = strtok_r(0, " ,\t", &save);
				*(int32_t *)(denc_param + 16 + i * 12) =
					(int)(str_to_float(token) * 32768.0);
			}
		}
	}
	value = SD_ParamFactory_GetValue(factory, "targetSpherical");
	if (value != 0) {
		token = strtok_r(value, " ,\t", &save);
		*(int32_t *)(denc_param + 0x38) =
			(int)(str_to_float(token) * 32768.0);
		token = strtok_r(0, " ,\t", &save);
		*(int32_t *)(denc_param + 0x3c) =
			(int)(str_to_float(token) * 32768.0);
		token = strtok_r(0, " ,\t", &save);
		*(int32_t *)(denc_param + 0x40) =
			(int)(str_to_float(token) * 32768.0);
	}
	value = SD_ParamFactory_GetValue(factory, "numInterf");
	if (value != 0)
		*(int32_t *)(denc_param + 0x44) = str_to_int(value);
	value = SD_ParamFactory_GetValue(factory, "interfSpherical");
	if (value != 0) {
		token = strtok_r(value, " ,\t", &save);
		*(int32_t *)(denc_param + 0x48) =
			(int)(str_to_float(token) * 32768.0);
		token = strtok_r(0, " ,\t", &save);
		*(int32_t *)(denc_param + 0x4c) =
			(int)(str_to_float(token) * 32768.0);
		token = strtok_r(0, " ,\t", &save);
		*(int32_t *)(denc_param + 0x50) =
			(int)(str_to_float(token) * 32768.0);
	}
	value = SD_ParamFactory_GetValue(factory, "interfSphericals");
	if (value != 0) {
		token = strtok_r(value, " ,\t", &save);
		n = str_to_int(token);
		*(int32_t *)(denc_param + 0x44) = n;
		if ((uint32_t)n > 4)
			*(int32_t *)(denc_param + 0x44) = 4;
		n = *(int32_t *)(denc_param + 0x44);
		if (n != 0) {
			for (i = 0; i < n; i++) {
				token = strtok_r(0, " ,\t", &save);
				*(int32_t *)(denc_param + 0x48 + i * 12) =
					(int)(str_to_float(token) * 32768.0);
				token = strtok_r(0, " ,\t", &save);
				*(int32_t *)(denc_param + 0x4c + i * 12) =
					(int)(str_to_float(token) * 32768.0);
				token = strtok_r(0, " ,\t", &save);
				*(int32_t *)(denc_param + 0x50 + i * 12) =
					(int)(str_to_float(token) * 32768.0);
			}
		}
	}
	_SD_Echo_SetDencParam(hEcho, denc_load, denc_param);

	parse_echo_eq_param(factory, &eq_load, eq_param);
	_SD_Echo_SetNearEqParam(hEcho, eq_load, eq_param);

	value = SD_ParamFactory_GetValue(factory, "aecEna");
	if (value != 0) {
		aec_load = str_to_int(value);
		*(int32_t *)aec_param = aec_load;
	}
	value = SD_ParamFactory_GetValue(factory, "aecLoad");
	if (value != 0)
		aec_load = str_to_int(value);
	value = SD_ParamFactory_GetValue(factory, "tail");
	if (value != 0)
		*(uint16_t *)(aec_param + 4) = (uint16_t)str_to_int(value);
	value = SD_ParamFactory_GetValue(factory, "farDigiGain");
	if (value != 0)
		*(int16_t *)(aec_param + 6) =
			(int16_t)(int)(str_to_float(value) * 1024.0);
	value = SD_ParamFactory_GetValue(factory, "nearDigiGain");
	if (value != 0)
		*(int16_t *)(aec_param + 8) =
			(int16_t)(int)(str_to_float(value) * 1024.0);
	value = SD_ParamFactory_GetValue(factory, "farLimit");
	if (value != 0)
		*(int32_t *)(aec_param + 12) = str_to_pcm(value);
	value = SD_ParamFactory_GetValue(factory, "farBreakdownThresh");
	if (value != 0)
		*(int32_t *)(aec_param + 16) = str_to_pcm(value);
	_SD_Echo_SetAecParam(hEcho, aec_load, aec_param);

	value = SD_ParamFactory_GetValue(factory, "rnnoiseEna");
	if (value != 0) {
		rnnoise_load = str_to_int(value);
		*(int32_t *)rnnoise_param = rnnoise_load;
	}
	value = SD_ParamFactory_GetValue(factory, "rnnoiseLoad");
	if (value != 0)
		rnnoise_load = str_to_int(value);
	value = SD_ParamFactory_GetValue(factory, "rnnoiseSampleRate");
	if (value != 0)
		*(int32_t *)(rnnoise_param + 4) = str_to_int(value);

	parse_echo_nr_param(factory, &nr_load, (int *)nr_param);

	value = SD_ParamFactory_GetValue(factory, "agcEna");
	if (value != 0) {
		agc_load = str_to_int(value);
		*(int32_t *)agc_param = agc_load;
	}
	value = SD_ParamFactory_GetValue(factory, "agcLoad");
	if (value != 0)
		agc_load = str_to_int(value);
	value = SD_ParamFactory_GetValue(factory, "agcLevel");
	if (value != 0)
		*(int32_t *)(agc_param + 4) = str_to_pcm(value);
	value = SD_ParamFactory_GetValue(factory, "maxGain");
	if (value != 0)
		*(uint16_t *)(agc_param + 8) = (uint16_t)str_to_int(value);
	value = SD_ParamFactory_GetValue(factory, "minGain");
	if (value != 0)
		*(int16_t *)(agc_param + 10) =
			(int16_t)(int)(str_to_float(value) * 1024.0);
	value = SD_ParamFactory_GetValue(factory, "nearSensitivity");
	if (value != 0)
		*(int16_t *)(agc_param + 12) = (int16_t)str_to_int(value);
	value = SD_ParamFactory_GetValue(factory, "agcLookaheadTime");
	if (value != 0)
		agc_lookahead_time = (int16_t)str_to_int(value);
	value = SD_ParamFactory_GetValue(factory, "agcFarFadeoutTime");
	if (value != 0)
		agc_far_fadeout_time = (int16_t)str_to_int(value);

	value = SD_ParamFactory_GetValue(factory, "aidenoiseEna");
	if (value != 0) {
		aidenoise_load = str_to_int(value);
		*(int32_t *)aidenoise_param = aidenoise_load;
	}
	value = SD_ParamFactory_GetValue(factory, "aidenoiseLoad");
	if (value != 0)
		aidenoise_load = str_to_int(value);
	value = SD_ParamFactory_GetValue(factory, "numFrameDescriptor");
	if (value != 0)
		*(uint16_t *)(aidenoise_param + 12) =
			(uint16_t)str_to_int(value);
	value = (char *)SD_ParamFactory_GetValueAsynchronous(factory,
							     "modelName");
	if (value != 0)
		*(char **)(aidenoise_param + 16) = value;

	if (aidenoise_load + rnnoise_load + nr_load > 1) {
		cb = (uintptr_t *)g_sdlib_cb_V2_2;
		printf_cb = (void (*)(const char *, ...))cb[2];
		printf_cb("warn: only one noise reduction module can be loaded\n");
	}

	if (aidenoise_load == 1) {
		nr_load = 0;
		rnnoise_load = 0;
	} else if (rnnoise_load == 1) {
		nr_load = 0;
		if (prev_nr_kind == 3) {
			_SD_Echo_SetAIDenoiseParam(hEcho, 0, 0);
			if (nr_load == 0 && nr_was_active) {
				aidenoise_load = 0;
				_SD_Echo_SetNrParam(hEcho, 0, 0);
			}
			goto apply_nr;
		}
		aidenoise_load = 0;
	} else if (nr_load == 1) {
		rnnoise_load = 0;
		if (prev_nr_kind == 3) {
			_SD_Echo_SetAIDenoiseParam(hEcho, 0, 0);
			if (nr_load == 0 && nr_was_active) {
				aidenoise_load = 0;
				_SD_Echo_SetNrParam(hEcho, 0, 0);
			}
			goto apply_nr;
		}
		aidenoise_load = 0;
	} else if (aidenoise_load == 0) {
		if (prev_nr_kind == 3) {
			_SD_Echo_SetAIDenoiseParam(hEcho, 0, 0);
			if (nr_load == 0 && nr_was_active) {
				aidenoise_load = 0;
				_SD_Echo_SetNrParam(hEcho, 0, 0);
			}
			goto apply_nr;
		}
		aidenoise_load = 0;
	}

	if (prev_nr_kind == 2 && rnnoise_load == 0)
		_SD_Echo_SetRnnoiseParam(hEcho, 0, 0);
	if (nr_load == 0 && nr_was_active)
		_SD_Echo_SetNrParam(hEcho, 0, 0);

apply_nr:
	if (aidenoise_load == 1) {
		_SD_Echo_SetAIDenoiseParam(hEcho, 1, aidenoise_param);
	} else if (rnnoise_load == 1) {
		_SD_Echo_SetRnnoiseParam(hEcho, 1, rnnoise_param);
	} else if (nr_load == 1) {
		_SD_Echo_SetNrParam(hEcho, 1, nr_param);
		_SD_Echo_SetAgcParam(hEcho, agc_load, agc_param);
	}

	parse_echo_hs_param(factory, &hs_load, (int *)hs_param);
	_SD_Echo_SetNearHowlingSuppressParam(hEcho, hs_load, hs_param);
	aslc_load = 0;
	parse_echo_aslc_param(factory, &aslc_load, aslc_param);
	ret = _SD_Echo_SetNearAslcParam(hEcho, aslc_load, aslc_param);
	if (aslc_load == 0) {
		parse_volume_param(factory, &vol_load, vol_param);
		ret = _SD_Echo_SetNearVolumeParam(hEcho, vol_load, vol_param);
	}
	if ((sdecho_global_zone_mask & 8) != 0) {
		cb = (uintptr_t *)g_sdlib_cb_V2_2;
		printf_cb = (void (*)(const char *, ...))cb[2];
		printf_cb("## -- %s (%p)\n", "_SD_Echo_SetNearPathParam", hEcho);
	}
	return ret;
}

/*
 * Stock zeros the 0x14-byte howling buffer only when GetFarHowlingSuppressParam
 * fails. EQ, NR and volume fail paths leave those stack buffers as the getters
 * left them. g_sdlib_cb_V2_2 holds the callback table pointer.
 */
char *_SD_Echo_GetFarPathParamString(void *hEcho)
{
	uintptr_t *cb;
	void (*printf_cb)(const char *, ...);
	char *p;
	int n;
	unsigned char eq_param[0x84] __attribute__((aligned(4)));
	unsigned char nr_param[8] __attribute__((aligned(4)));
	unsigned char hs_param[0x14] __attribute__((aligned(4)));
	unsigned char vol_param[8] __attribute__((aligned(4)));

	if (hEcho == 0) {
		cb = (uintptr_t *)g_sdlib_cb_V2_2;
		printf_cb = (void (*)(const char *, ...))cb[2];
		printf_cb(STR_API_CHECK_FAIL_V2_2, "_SD_Echo_GetFarPathParamString",
			  "hEcho");
		return 0;
	}
	if ((sdecho_global_zone_mask & 8) != 0) {
		cb = (uintptr_t *)g_sdlib_cb_V2_2;
		printf_cb = (void (*)(const char *, ...))cb[2];
		printf_cb("## ++ %s (%p)\n", "_SD_Echo_GetFarPathParamString",
			  hEcho);
	}

	n = stringize_common_param(hEcho);
	p = g_strCmdLine + n;

	if (_SD_Echo_GetFarEqParam(hEcho, eq_param) <= 0) {
		sprintf(p, "--eqLoad=%d ", 0);
		if (*p != '\0') {
			do {
				p++;
			} while (*p != '\0');
		}
	} else {
		sprintf(p, "--eqLoad=%d ", 1);
		if (*p != '\0') {
			do {
				p++;
			} while (*p != '\0');
		}
		p += stringize_eq_param(p, eq_param);
	}

	if (_SD_Echo_GetFarNrParam(hEcho, nr_param) <= 0) {
		sprintf(p, "--nrLoad=%d ", 0);
		if (*p != '\0') {
			do {
				p++;
			} while (*p != '\0');
		}
	} else {
		sprintf(p, "--nrLoad=%d ", 1);
		if (*p != '\0') {
			do {
				p++;
			} while (*p != '\0');
		}
		p += stringize_nr_param(p, (int *)nr_param);
	}

	if (_SD_Echo_GetFarHowlingSuppressParam(hEcho, hs_param) <= 0) {
		sprintf(p, "--hsLoad=%d ", 0);
		if (*p != '\0') {
			do {
				p++;
			} while (*p != '\0');
		}
		memset(hs_param, 0, 0x14);
	} else {
		sprintf(p, "--hsLoad=%d ", 1);
		if (*p != '\0') {
			do {
				p++;
			} while (*p != '\0');
		}
		p += stringize_hs_param(p, (int *)hs_param);
	}

	if (_SD_Echo_GetFarVolumeParam(hEcho, vol_param) <= 0) {
		sprintf(p, "--volLoad=%d ", 0);
		if (*p != '\0') {
			do {
				p++;
			} while (*p != '\0');
		}
	} else {
		sprintf(p, "--volLoad=%d ", 1);
		if (*p != '\0') {
			do {
				p++;
			} while (*p != '\0');
		}
		stringize_volume_param(p, (int *)vol_param);
	}

	if ((sdecho_global_zone_mask & 8) != 0) {
		cb = (uintptr_t *)g_sdlib_cb_V2_2;
		printf_cb = (void (*)(const char *, ...))cb[2];
		printf_cb("## -- %s (%p)\n", "_SD_Echo_GetFarPathParamString",
			  hEcho);
	}
	return g_strCmdLine;
}

/*
 * Stock zeros the 0x14-byte howling buffer only when
 * GetNearHowlingSuppressParam fails. DENC, EQ, NR and volume fail paths leave
 * those stack buffers as the getters left them. Geometry uses %0.3f and
 * 1/32768; interference sphericals use %0.2f. minGain is loaded unsigned.
 * The stack frame leaves about 1004 bytes for the DENC scratch string; 1024
 * is used here. Closing quote always overwrites the last two bytes of that
 * scratch string, matching stock. g_sdlib_cb_V2_2 holds the callback table
 * pointer.
 */
char *_SD_Echo_GetNearPathParamString(void *hEcho)
{
	uintptr_t *cb;
	void (*printf_cb)(const char *, ...);
	char *p;
	char *bp;
	int n;
	int i;
	unsigned char denc_param[0x78] __attribute__((aligned(4)));
	unsigned char eq_param[0x84] __attribute__((aligned(4)));
	unsigned char aec_param[0x14] __attribute__((aligned(4)));
	unsigned char nr_param[8] __attribute__((aligned(4)));
	unsigned char agc_param[0x10] __attribute__((aligned(4)));
	unsigned char hs_param[0x14] __attribute__((aligned(4)));
	unsigned char vol_param[8] __attribute__((aligned(4)));
	char scratch[1024];

	if (hEcho == 0) {
		cb = (uintptr_t *)g_sdlib_cb_V2_2;
		printf_cb = (void (*)(const char *, ...))cb[2];
		printf_cb(STR_API_CHECK_FAIL_V2_2, "_SD_Echo_GetNearPathParamString",
			  "hEcho");
		return 0;
	}
	if ((sdecho_global_zone_mask & 8) != 0) {
		cb = (uintptr_t *)g_sdlib_cb_V2_2;
		printf_cb = (void (*)(const char *, ...))cb[2];
		printf_cb("## ++ %s (%p)\n", "_SD_Echo_GetNearPathParamString",
			  hEcho);
	}

	n = stringize_common_param(hEcho);
	p = g_strCmdLine + n;

	if (_SD_Echo_GetDencParam(hEcho, denc_param) <= 0) {
		sprintf(p, "--dencLoad=%d ", 0);
		if (*p != '\0') {
			do {
				p++;
			} while (*p != '\0');
		}
	} else {
		sprintf(p, "--dencLoad=%d ", 1);
		if (*p != '\0') {
			do {
				p++;
			} while (*p != '\0');
		}

		n = *(int32_t *)(denc_param + 4);
		sprintf(scratch, "\"%d, ", n);
		bp = scratch;
		if (*bp != '\0') {
			do {
				bp++;
			} while (*bp != '\0');
		}
		if (n > 0) {
			for (i = 0; i < n; i++) {
				sprintf(bp, "%s ",
					float_to_str("%0.3f",
						     (float)*(int32_t *)(denc_param + 8 + i * 12) *
							     (1.0f / 32768.0f)));
				if (*bp != '\0') {
					do {
						bp++;
					} while (*bp != '\0');
				}
				sprintf(bp, "%s ",
					float_to_str("%0.3f",
						     (float)*(int32_t *)(denc_param + 12 + i * 12) *
							     (1.0f / 32768.0f)));
				if (*bp != '\0') {
					do {
						bp++;
					} while (*bp != '\0');
				}
				sprintf(bp, "%s, ",
					float_to_str("%0.3f",
						     (float)*(int32_t *)(denc_param + 16 + i * 12) *
							     (1.0f / 32768.0f)));
				if (*bp != '\0') {
					do {
						bp++;
					} while (*bp != '\0');
				}
			}
		}
		bp -= 2;
		sprintf(bp, "\"");
		if (*bp != '\0') {
			do {
				bp++;
			} while (*bp != '\0');
		}
		sprintf(p, "--arrayGeometry=%s ", scratch);
		if (*p != '\0') {
			do {
				p++;
			} while (*p != '\0');
		}

		sprintf(scratch, "\"%s ",
			float_to_str("%0.3f",
				     (float)*(int32_t *)(denc_param + 0x38) *
					     (1.0f / 32768.0f)));
		bp = scratch;
		if (*bp != '\0') {
			do {
				bp++;
			} while (*bp != '\0');
		}
		sprintf(bp, "%s ",
			float_to_str("%0.3f",
				     (float)*(int32_t *)(denc_param + 0x3c) *
					     (1.0f / 32768.0f)));
		if (*bp != '\0') {
			do {
				bp++;
			} while (*bp != '\0');
		}
		sprintf(bp, "%s\"",
			float_to_str("%0.3f",
				     (float)*(int32_t *)(denc_param + 0x40) *
					     (1.0f / 32768.0f)));
		if (*bp != '\0') {
			do {
				bp++;
			} while (*bp != '\0');
		}
		sprintf(p, "--targetSpherical=%s ", scratch);
		if (*p != '\0') {
			do {
				p++;
			} while (*p != '\0');
		}

		n = *(int32_t *)(denc_param + 0x44);
		sprintf(scratch, "\"%d, ", n);
		bp = scratch;
		if (*bp != '\0') {
			do {
				bp++;
			} while (*bp != '\0');
		}
		if (n > 0) {
			for (i = 0; i < n; i++) {
				sprintf(bp, "%s ",
					float_to_str("%0.2f",
						     (float)*(int32_t *)(denc_param + 0x48 + i * 12) *
							     (1.0f / 32768.0f)));
				if (*bp != '\0') {
					do {
						bp++;
					} while (*bp != '\0');
				}
				sprintf(bp, "%s ",
					float_to_str("%0.2f",
						     (float)*(int32_t *)(denc_param + 0x4c + i * 12) *
							     (1.0f / 32768.0f)));
				if (*bp != '\0') {
					do {
						bp++;
					} while (*bp != '\0');
				}
				sprintf(bp, "%s, ",
					float_to_str("%0.2f",
						     (float)*(int32_t *)(denc_param + 0x50 + i * 12) *
							     (1.0f / 32768.0f)));
				if (*bp != '\0') {
					do {
						bp++;
					} while (*bp != '\0');
				}
			}
		}
		bp -= 2;
		sprintf(bp, "\"");
		if (*bp != '\0') {
			do {
				bp++;
			} while (*bp != '\0');
		}
		sprintf(p, "--interfSphericals=%s ", scratch);
		if (*p != '\0') {
			do {
				p++;
			} while (*p != '\0');
		}
	}

	if (_SD_Echo_GetNearEqParam(hEcho, eq_param) <= 0) {
		sprintf(p, "--eqLoad=%d ", 0);
		if (*p != '\0') {
			do {
				p++;
			} while (*p != '\0');
		}
	} else {
		sprintf(p, "--eqLoad=%d ", 1);
		if (*p != '\0') {
			do {
				p++;
			} while (*p != '\0');
		}
		p += stringize_eq_param(p, eq_param);
	}

	if (_SD_Echo_GetAecParam(hEcho, aec_param) <= 0) {
		sprintf(p, "--aecLoad=%d ", 0);
		if (*p != '\0') {
			do {
				p++;
			} while (*p != '\0');
		}
	} else {
		sprintf(p, "--aecLoad=%d ", 1);
		if (*p != '\0') {
			do {
				p++;
			} while (*p != '\0');
		}
		sprintf(p, "--aecEna=%d ", *(int32_t *)aec_param);
		if (*p != '\0') {
			do {
				p++;
			} while (*p != '\0');
		}
		sprintf(p, "--tail=%d ", *(uint16_t *)(aec_param + 4));
		if (*p != '\0') {
			do {
				p++;
			} while (*p != '\0');
		}
		sprintf(p, "--farDigiGain=%s ",
			float_to_str("%0.2f",
				     (float)*(int16_t *)(aec_param + 6) *
					     (1.0f / 1024.0f)));
		if (*p != '\0') {
			do {
				p++;
			} while (*p != '\0');
		}
		sprintf(p, "--nearDigiGain=%s ",
			float_to_str("%0.2f",
				     (float)*(int16_t *)(aec_param + 8) *
					     (1.0f / 1024.0f)));
		if (*p != '\0') {
			do {
				p++;
			} while (*p != '\0');
		}
		sprintf(p, "--farLimit=%sFS ",
			float_to_str("%0.2f",
				     (float)*(int32_t *)(aec_param + 12) *
					     (1.0f / 32768.0f)));
		if (*p != '\0') {
			do {
				p++;
			} while (*p != '\0');
		}
		sprintf(p, "--farBreakdownThresh=%sFS ",
			float_to_str("%0.2f",
				     (float)*(int32_t *)(aec_param + 16) *
					     (1.0f / 32768.0f)));
		if (*p != '\0') {
			do {
				p++;
			} while (*p != '\0');
		}
	}

	if (_SD_Echo_GetNrParam(hEcho, nr_param) <= 0) {
		sprintf(p, "--nrLoad=%d ", 0);
		if (*p != '\0') {
			do {
				p++;
			} while (*p != '\0');
		}
	} else {
		sprintf(p, "--nrLoad=%d ", 1);
		if (*p != '\0') {
			do {
				p++;
			} while (*p != '\0');
		}
		p += stringize_nr_param(p, (int *)nr_param);
	}

	if (_SD_Echo_GetAgcParam(hEcho, agc_param) <= 0) {
		sprintf(p, "--agcLoad=%d ", 0);
		if (*p != '\0') {
			do {
				p++;
			} while (*p != '\0');
		}
	} else {
		sprintf(p, "--agcLoad=%d ", 1);
		if (*p != '\0') {
			do {
				p++;
			} while (*p != '\0');
		}
		sprintf(p, "--agcEna=%d ", *(int32_t *)agc_param);
		if (*p != '\0') {
			do {
				p++;
			} while (*p != '\0');
		}
		sprintf(p, "--agcLevel=%sFS ",
			float_to_str("%0.2f",
				     (float)*(uint32_t *)(agc_param + 4) *
					     (1.0f / 32768.0f)));
		if (*p != '\0') {
			do {
				p++;
			} while (*p != '\0');
		}
		sprintf(p, "--maxGain=%d ", *(uint16_t *)(agc_param + 8));
		if (*p != '\0') {
			do {
				p++;
			} while (*p != '\0');
		}
		sprintf(p, "--minGain=%s ",
			float_to_str("%0.2f",
				     (float)*(uint16_t *)(agc_param + 10) *
					     (1.0f / 1024.0f)));
		if (*p != '\0') {
			do {
				p++;
			} while (*p != '\0');
		}
		sprintf(p, "--nearSensitivity=%d ", *(int16_t *)(agc_param + 12));
		if (*p != '\0') {
			do {
				p++;
			} while (*p != '\0');
		}
	}

	if (_SD_Echo_GetNearHowlingSuppressParam(hEcho, hs_param) <= 0) {
		sprintf(p, "--hsLoad=%d ", 0);
		if (*p != '\0') {
			do {
				p++;
			} while (*p != '\0');
		}
		memset(hs_param, 0, 0x14);
	} else {
		sprintf(p, "--hsLoad=%d ", 1);
		if (*p != '\0') {
			do {
				p++;
			} while (*p != '\0');
		}
		p += stringize_hs_param(p, (int *)hs_param);
	}

	if (_SD_Echo_GetNearVolumeParam(hEcho, vol_param) <= 0) {
		sprintf(p, "--volLoad=%d ", 0);
		if (*p != '\0') {
			do {
				p++;
			} while (*p != '\0');
		}
	} else {
		sprintf(p, "--volLoad=%d ", 1);
		if (*p != '\0') {
			do {
				p++;
			} while (*p != '\0');
		}
		stringize_volume_param(p, (int *)vol_param);
	}

	if ((sdecho_global_zone_mask & 8) != 0) {
		cb = (uintptr_t *)g_sdlib_cb_V2_2;
		printf_cb = (void (*)(const char *, ...))cb[2];
		printf_cb("## -- %s (%p)\n", "_SD_Echo_GetNearPathParamString",
			  hEcho);
	}
	return g_strCmdLine;
}

void _SD_Echo_PrintFarPathParamHelp(void)
{
	void (*printf_cb)(const char *, ...);

	print_common_help();
	printf_cb = (void (*)(const char *, ...))((uintptr_t *)g_sdlib_cb_V2_2)[2];
	printf_cb("eq:\n");
	print_eq_help();
	printf_cb = (void (*)(const char *, ...))((uintptr_t *)g_sdlib_cb_V2_2)[2];
	printf_cb("nr:\n");
	print_nr_help();
	printf_cb = (void (*)(const char *, ...))((uintptr_t *)g_sdlib_cb_V2_2)[2];
	printf_cb("howling_suppress:\n");
	print_hs_help();
	printf_cb = (void (*)(const char *, ...))((uintptr_t *)g_sdlib_cb_V2_2)[2];
	printf_cb("volume:\n");
	print_volume_help();
	printf_cb = (void (*)(const char *, ...))((uintptr_t *)g_sdlib_cb_V2_2)[2];
	printf_cb("aslc (overwrite volume):\n");
	print_echo_aslc_help();
}

/* g_sdlib_cb_V2_2 holds the callback table pointer; stock indexes it directly. */
void _SD_Echo_PrintNearPathParamHelp(void)
{
	uintptr_t *cb;
	void (*printf_cb)(const char *, ...);

	print_common_help();
	cb = (uintptr_t *)g_sdlib_cb_V2_2;
	printf_cb = (void (*)(const char *, ...))cb[2];
	printf_cb("d-enc:\n");
	printf_cb = (void (*)(const char *, ...))cb[2];
	printf_cb("  dencLoad={1|0}                    load denc?\n");
	printf_cb = (void (*)(const char *, ...))cb[2];
	printf_cb("  arrayGeometry=\"<#numMic>, <mic0_param>, <mic1_param>, ...\"\n");
	printf_cb = (void (*)(const char *, ...))cb[2];
	printf_cb("  targetSpherical=\"<azimuth>, <elevation>, <radius>\"\n");
	printf_cb = (void (*)(const char *, ...))cb[2];
	printf_cb("  interfSphericals=\"<numInterf>, <interf0>, <interf1>, ...\"\n");
	printf_cb = (void (*)(const char *, ...))cb[2];
	printf_cb("      each <interfx> is a set of <azimuth> <elevation> <radius>\n");
	printf_cb = (void (*)(const char *, ...))cb[2];
	printf_cb("eq:\n");
	print_eq_help();
	cb = (uintptr_t *)g_sdlib_cb_V2_2;
	printf_cb = (void (*)(const char *, ...))cb[2];
	printf_cb("aec:\n");
	printf_cb = (void (*)(const char *, ...))cb[2];
	printf_cb("  aecLoad={1|0}                     load aec? default is aecEna\n");
	printf_cb = (void (*)(const char *, ...))cb[2];
	printf_cb("  aecEna={1|0}                      enable aec?\n");
	printf_cb = (void (*)(const char *, ...))cb[2];
	printf_cb("  tail=<#samples>                   tail size\n");
	printf_cb = (void (*)(const char *, ...))cb[2];
	printf_cb("  farDigiGain={x.xx}                digital gain for far signal\n");
	printf_cb = (void (*)(const char *, ...))cb[2];
	printf_cb("  nearDigiGain={x.xx}               digital gain for near signal\n");
	printf_cb = (void (*)(const char *, ...))cb[2];
	printf_cb("  farLimit=<input_value>            max amplitude of far samples,\n");
	printf_cb = (void (*)(const char *, ...))cb[2];
	printf_cb("                                      input_val can be pcm value, x.xxdB or x.xxFS\n");
	printf_cb = (void (*)(const char *, ...))cb[2];
	printf_cb("  farBreakdownThresh=<input_value>  breakdown threshold of far samples,\n");
	printf_cb = (void (*)(const char *, ...))cb[2];
	printf_cb("                                      input_val can be pcm value, x.xxdB or x.xxFS\n");
	printf_cb = (void (*)(const char *, ...))cb[2];
	printf_cb("nr:\n");
	print_nr_help();
	cb = (uintptr_t *)g_sdlib_cb_V2_2;
	printf_cb = (void (*)(const char *, ...))cb[2];
	printf_cb("agc:\n");
	printf_cb = (void (*)(const char *, ...))cb[2];
	printf_cb("  agcLoad={1|0}                     load agc? default is agcEna\n");
	printf_cb = (void (*)(const char *, ...))cb[2];
	printf_cb("  agcEna={1|0}                      enable agc?\n");
	printf_cb = (void (*)(const char *, ...))cb[2];
	printf_cb("  agcLevel=<input_value>            input_val can be pcm value, x.xxdB or x.xxFS\n");
	printf_cb = (void (*)(const char *, ...))cb[2];
	printf_cb("  maxGain=<input_int>\n");
	printf_cb = (void (*)(const char *, ...))cb[2];
	printf_cb("  minGain={x.xx}\n");
	printf_cb = (void (*)(const char *, ...))cb[2];
	printf_cb("  nearSensitivity={1-100}\n");
	printf_cb = (void (*)(const char *, ...))cb[2];
	printf_cb("AIDenoise:\n");
	printf_cb = (void (*)(const char *, ...))cb[2];
	printf_cb("  aidenoiseLoad={1|0}\n");
	printf_cb = (void (*)(const char *, ...))cb[2];
	printf_cb("  aidenoiseEna={1|0}\n");
	printf_cb = (void (*)(const char *, ...))cb[2];
	printf_cb("  modelName=<input_file_name>\n");
	printf_cb = (void (*)(const char *, ...))cb[2];
	printf_cb("NOTE: noise reduction modules are exclusive. loading precedence is AIDenoise > nr\n");
	printf_cb = (void (*)(const char *, ...))cb[2];
	printf_cb("howling_suppress:\n");
	print_hs_help();
	cb = (uintptr_t *)g_sdlib_cb_V2_2;
	printf_cb = (void (*)(const char *, ...))cb[2];
	printf_cb("volume:\n");
	print_volume_help();
	cb = (uintptr_t *)g_sdlib_cb_V2_2;
	printf_cb = (void (*)(const char *, ...))cb[2];
	printf_cb("aslc (overwrite volume):\n");
	print_echo_aslc_help();
}

