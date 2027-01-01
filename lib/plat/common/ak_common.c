// SPDX-License-Identifier: MIT
/* libplat_common/ak_common.c: reconstructed from the machine code of Anyka's AK3918AV130
 * libplat_common, which is published without its source.
 */
#include "ak_common.h"
#include "ak_thread.h"
#include <stdio.h>
#include <string.h>
#include "ak_dbg.h"
#include "ak_log.h"
#include "ak_mem.h"
#include <time.h>
#include <stddef.h>
#include <sys/time.h>

void output_base_module_version_info(void);
const char *ak_common_get_version(void);
void ak_sleep_ms(const int ms);
void ak_get_ostime(struct ak_timeval *tv);
time_t ak_get_os_timestamp(void);
int ak_get_localdate(struct ak_date *date);
int ak_set_localdate(const struct ak_date *date);
long ak_diff_ms_time(const struct ak_timeval *cur_time, const struct ak_timeval *pre_time);
char *ak_seconds_to_string(time_t secs);
int ak_seconds_to_date(time_t seconds, struct ak_date *date);
time_t ak_date_to_seconds(const struct ak_date *date);
int ak_date_to_string(const struct ak_date *date, char *str);
int ak_string_to_date(const char *time_str, struct ak_date *date);
int ak_sdk_init(sdk_run_config *config);
int ak_sdk_exit(void);
unsigned int ak_get_chip_id(void);
const char *ak_get_module_name(unsigned int module_id);
int ak_open(const char *pathname, int flags);
const char *ak_get_chip_type(void);

extern const char *osal_get_version(void);
static const char common_version[];
extern void osal_sleep_ms(int milliseconds);
extern void osal_get_ostime(struct ak_timeval *tv);
extern int osal_settimeofday(const struct timeval *tv, const struct timezone *tz);
extern void output_base_module_version_info(void);
extern int ak_mem_init(unsigned int mode, int dma_trace);
extern unsigned int osal_get_chip_id(void);
extern void osal_ats_start(unsigned int port);
extern void osal_its_start(unsigned int port);
static int init_flag;
static int ats_flag;
static int its_flag;
extern ak_rwlock_t tAencMux;
extern ak_rwlock_t tAdecMux;
extern ak_rwlock_t venc_mux;
extern ak_rwlock_t tAiMux;
extern ak_rwlock_t tAoMux;
extern ak_rwlock_t av_mux_mux;
extern ak_rwlock_t demux_mux;
extern ak_rwlock_t tVqeMux;
extern ak_rwlock_t svp2_mux;
extern ak_rwlock_t tAudioEffectMux;
extern ak_rwlock_t tAudioDetectMux;
extern int ak_mem_exit(void);
extern void osal_ats_stop(void);
extern void osal_its_stop(void);
extern int osal_open(const char *path, int flags);
extern int osal_get_chip_type(void);
extern const char *g_chip_type[];

/* SDK ak_common.o .rodata+0x0 (23 bytes). */
static const char common_version[23] = "libplat_common V2.0.03";
/*
 * SDK ak_common.o .rodata+0x18, 255 pointers. gcc made this table from a switch
 * over the module id. Ids without a name give "ALL", which in stock includes
 * MODULE_ID_GUI, MODULE_ID_DBG and MODULE_ID_NPU.
 */
static const char *const CSWTCH_31[255] = {
	[0 ... 254] = "ALL",
	[MODULE_ID_MEMORY] = "MEMORY",
	[MODULE_ID_THREAD] = "THREAD",
	[MODULE_ID_LOG] = "LOG",
	[MODULE_ID_COMMON] = "COMMON",
	[MODULE_ID_IPCSRV] = "IPCSRV",
	[MODULE_ID_AI] = "AI",
	[MODULE_ID_AO] = "AO",
	[MODULE_ID_VI] = "VI",
	[MODULE_ID_VO] = "VO",
	[MODULE_ID_TIMER] = "TIMER",
	[MODULE_ID_VPSS] = "VPSS",
	[MODULE_ID_DRV] = "DRV",
	[MODULE_ID_TDE] = "TDE",
	[MODULE_ID_VENC] = "VENC",
	[MODULE_ID_VDEC] = "VDEC",
	[MODULE_ID_AENC] = "AENC",
	[MODULE_ID_ADEC] = "ADEC",
	[MODULE_ID_OSD] = "OSD",
	[MODULE_ID_MUX] = "MUX",
	[MODULE_ID_DEMUX] = "DEMUX",
	[MODULE_ID_DVR] = "DVR",
	[MODULE_ID_MD] = "MD",
	[MODULE_ID_AED] = "AED",
	[MODULE_ID_AUDIO_TOOL] = "AUDIO_TOOL",
	[MODULE_ID_VQE] = "VQE",
	[MODULE_ID_APP_VIDEO] = "APP_VIDEO",
	[MODULE_ID_DVR_IDX] = "DVR_IDX",
	[MODULE_ID_NET] = "NET",
	[MODULE_ID_OSAL] = "OSAL",
	[MODULE_ID_APP_MEM] = "APP_MEM",
	[MODULE_ID_APP_AUDIO] = "APP_AUDIO",
	[MODULE_ID_UUID] = "UUID",
	[MODULE_ID_ATC_ECHO] = "ECHO",
	[MODULE_ID_ATC_ADEC] = "SD_ADEC",
	[MODULE_ID_ATC_AENC] = "SD_AENC",
	[MODULE_ID_AKV_VENC] = "AKV_VENC",
	[MODULE_ID_AKV_VDEC] = "AKV_VDEC",
	[MODULE_ID_AKV_MUX] = "AKV_MUX",
	[MODULE_ID_AKV_DEMUX] = "AKV_DEMUX",
	[MODULE_ID_SVP] = "SVP",
	[MODULE_ID_AKV_CNN] = "AKV_CNN",
	[MODULE_ID_FR] = "FR",
	[MODULE_ID_ITS] = "ITS",
	[MODULE_ID_NNE] = "NNE",
	[MODULE_ID_SVP2] = "SVP2",
	[MODULE_ID_AUDIO_EFFECT] = "AUDIO_EFFECT",
	[MODULE_ID_AUDIO_DETECT] = "AUDIO_DETECT",
	[MODULE_ID_DUMP_FILE] = "DUMP_FILE",
	[MODULE_ID_ATC_FILTER] = "FILTER",
	[MODULE_ID_AMP_MSG] = "AMP_MSG",
	[MODULE_ID_APP] = "Application",
};
/* SDK ak_common.o .data, exported. Indexed by the result of osal_get_chip_type(). */
const char *g_chip_type[27] = {
	"UNKNOWN",
	"AK3918EV200",
	"AK3918EV300",
	"AK3918EV330",
	"AK3918EV330L",
	"AK3918EV331",
	"AK3918EV331L",
	"AK3918EV300S",
	"AK3918EV300SV",
	"AK3918EV300L",
	"KM01D",
	"KM01N",
	"AK3918AV100X",
	"AK3918AV100N",
	"AK3918AV100P",
	"KM01D_C",
	"KM01N_C",
	"AK3918AV100X_C",
	"AK3918AV100N_C",
	"AK3918AV100P_C",
	"AK3760E",
	"AK3760D",
	"KM01A",
	"KM01W",
	"AK3918AV130L",
	"AK3918AV130N",
	"AK3918AV130A",
};
/* SDK ak_common.o .bss. */
static int init_flag;
static int ats_flag;
static int its_flag;
/* Exported common symbols in stock. */
ak_rwlock_t tAencMux;
ak_rwlock_t tAdecMux;
ak_rwlock_t venc_mux;
ak_rwlock_t tAiMux;
ak_rwlock_t tAoMux;
ak_rwlock_t av_mux_mux;
ak_rwlock_t demux_mux;
ak_rwlock_t tVqeMux;
ak_rwlock_t svp2_mux;
ak_rwlock_t tAudioEffectMux;
ak_rwlock_t tAudioDetectMux;
/* Cached pointer, .bss+0x5c (LOCAL symbol g_pchip_type_str). */
static const char *g_pchip_type_str;

/* Publishes each base module's version string as a debug statistic. */
void output_base_module_version_info(void)
{
	char buf[100];

	memset(buf, 0, sizeof(buf));
	sprintf(buf, "Version=%s", ak_print_get_version());
	ak_debug_info(MODULE_ID_LOG, DBG_TYPE_STAT, buf);

	memset(buf, 0, sizeof(buf));
	sprintf(buf, "Version=%s", osal_get_version());
	ak_debug_info(MODULE_ID_OSAL, DBG_TYPE_STAT, buf);

	memset(buf, 0, sizeof(buf));
	sprintf(buf, "Version=%s", ak_mem_get_version());
	ak_debug_info(MODULE_ID_MEMORY, DBG_TYPE_STAT, buf);

	memset(buf, 0, sizeof(buf));
	sprintf(buf, "Version=%s", ak_thread_get_version());
	ak_debug_info(MODULE_ID_THREAD, DBG_TYPE_STAT, buf);

	memset(buf, 0, sizeof(buf));
	sprintf(buf, "Version=%s", common_version);
	ak_debug_info(MODULE_ID_COMMON, DBG_TYPE_STAT, buf);
}

const char *ak_common_get_version(void)
{
	return common_version;
}

/* Tail-calls osal_sleep_ms with the same argument; the SDK prototype is void. */
void ak_sleep_ms(const int ms)
{
	osal_sleep_ms(ms);
}

/* Tail-calls osal_get_ostime with the same argument; the SDK prototype is void. */
void ak_get_ostime(struct ak_timeval *tv)
{
	osal_get_ostime(tv);
}

/* Stock passes a NULL pointer to time() as a tail call, so the result is returned. */
time_t ak_get_os_timestamp(void)
{
	return time(NULL);
}

int ak_get_localdate(struct ak_date *date)
{
	struct timeval tv;
	struct timezone tz;
	struct tm tm;

	if (date == NULL)
		return ERROR_TYPE_POINTER_NULL;

	tv.tv_sec = 0;
	tv.tv_usec = 0;
	tz.tz_minuteswest = 0;
	tz.tz_dsttime = 0;
	gettimeofday(&tv, &tz);
	memset(&tm, 0, sizeof(tm));
	localtime_r(&tv.tv_sec, &tm);

	date->year = tm.tm_year + 1900;
	date->month = tm.tm_mon;
	date->day = tm.tm_mday - 1;
	date->hour = tm.tm_hour;
	date->minute = tm.tm_min;
	date->second = tm.tm_sec;
	/* Vendor bug: this is the DST type, not the time zone offset. */
	date->timezone = tz.tz_dsttime;
	return 0;
}

/*
 * month and day count from 0. All fields except year are range-checked as
 * unsigned values, so negative ones are rejected too.
 */
int ak_set_localdate(const struct ak_date *date)
{
	struct timeval tv;
	struct timezone tz;
	struct tm tm;
	unsigned int max_day;

	if (date == NULL)
		return ERROR_TYPE_POINTER_NULL;

	memset(&tm, 0, sizeof(tm));
	tv.tv_sec = 0;
	tv.tv_usec = 0;
	tz.tz_minuteswest = 0;
	tz.tz_dsttime = 0;

	if (date->year < 1900) {
		ak_print(MODULE_ID_COMMON, LOG_LEVEL_ERROR,
			 "year must equal or greater than 1900!\n");
		return ERROR_TYPE_INVALID_ARG;
	}

	if ((unsigned int)date->month > 11) {
		ak_print(MODULE_ID_COMMON, LOG_LEVEL_ERROR,
			 "month must in [0, 11]!\n");
		return ERROR_TYPE_INVALID_ARG;
	}

	switch (date->month) {
	case 1:
		if ((date->year % 4 == 0 && date->year % 100 != 0) ||
		    date->year % 400 == 0)
			max_day = 28;
		else
			max_day = 27;
		break;
	case 3:
	case 5:
	case 8:
	case 10:
		max_day = 29;
		break;
	default:
		max_day = 30;
		break;
	}
	if ((unsigned int)date->day > max_day) {
		ak_print(MODULE_ID_COMMON, LOG_LEVEL_ERROR, "day error!\n");
		return ERROR_TYPE_INVALID_ARG;
	}

	if ((unsigned int)date->hour > 23) {
		ak_print(MODULE_ID_COMMON, LOG_LEVEL_ERROR,
			 "hour must in [0, 23]!\n");
		return ERROR_TYPE_INVALID_ARG;
	}

	if ((unsigned int)date->minute > 59) {
		ak_print(MODULE_ID_COMMON, LOG_LEVEL_ERROR,
			 "minute must in [0, 59]!\n");
		return ERROR_TYPE_INVALID_ARG;
	}

	if ((unsigned int)date->second > 59) {
		ak_print(MODULE_ID_COMMON, LOG_LEVEL_ERROR,
			 "second must in [0, 59]!\n");
		return ERROR_TYPE_INVALID_ARG;
	}

	if ((unsigned int)date->timezone > 23) {
		ak_print(MODULE_ID_COMMON, LOG_LEVEL_ERROR,
			 "timezone must in [0, 23]!\n");
		return ERROR_TYPE_INVALID_ARG;
	}

	tm.tm_year = date->year - 1900;
	tm.tm_mon = date->month;
	tm.tm_mday = date->day + 1;
	tm.tm_hour = date->hour;
	tm.tm_min = date->minute;
	tm.tm_sec = date->second;
	/* Vendor bug: the time zone is stored as the DST type. */
	tz.tz_dsttime = date->timezone;

	tv.tv_sec = mktime(&tm);
	tv.tv_usec = 0;
	return osal_settimeofday(&tv, &tz);
}

/* The microseconds are truncated to ms separately, with unsigned divisions. */
long ak_diff_ms_time(const struct ak_timeval *cur_time,
		     const struct ak_timeval *pre_time)
{
	if (cur_time == NULL || pre_time == NULL)
		return 0;

	return (cur_time->sec * 1000 + cur_time->usec / 1000) -
	       (pre_time->sec * 1000 + pre_time->usec / 1000);
}

/*
 * Formats secs as local time "%.4d-%.2d-%.2d %.2d:%.2d:%.2d" into a static
 * 80-byte buffer and returns it. The buffer is shared between calls.
 */
char *ak_seconds_to_string(time_t secs)
{
	static char time_str[80];
	struct tm tm;

	memset(&tm, 0, sizeof(tm));
	localtime_r(&secs, &tm);
	sprintf(time_str, "%.4d-%.2d-%.2d %.2d:%.2d:%.2d",
		tm.tm_year + 1900, tm.tm_mon + 1, tm.tm_mday,
		tm.tm_hour, tm.tm_min, tm.tm_sec);
	return time_str;
}

/*
 * Breaks seconds into local time in a struct ak_date. The stored day is 0-based
 * (tm_mday - 1) and the year is absolute. Returns ERROR_TYPE_INVALID_ARG (0x101)
 * for a NULL date, 0 otherwise. The timezone field is set to 0 as in stock.
 */
int ak_seconds_to_date(time_t seconds, struct ak_date *date)
{
	struct tm tm;

	if (date == NULL)
		return ERROR_TYPE_INVALID_ARG;

	memset(&tm, 0, sizeof(tm));
	localtime_r(&seconds, &tm);
	date->year = tm.tm_year + 1900;
	date->month = tm.tm_mon;
	date->day = tm.tm_mday - 1;
	date->hour = tm.tm_hour;
	date->minute = tm.tm_min;
	date->second = tm.tm_sec;
	date->timezone = 0;
	return 0;
}

/*
 * Converts a struct ak_date to seconds with mktime(). The stored day is 0-based
 * (tm_mday = day + 1) and the stored year is absolute (tm_year = year - 1900).
 * Returns (time_t)-1 for a NULL date. The timezone field is not read, as in stock.
 */
time_t ak_date_to_seconds(const struct ak_date *date)
{
	struct tm tm;

	if (date == NULL)
		return (time_t)-1;

	memset(&tm, 0, sizeof(tm));
	tm.tm_year = date->year - 1900;
	tm.tm_mon = date->month;
	tm.tm_mday = date->day + 1;
	tm.tm_hour = date->hour;
	tm.tm_min = date->minute;
	tm.tm_sec = date->second;
	return mktime(&tm);
}

int ak_date_to_string(const struct ak_date *date, char *str)
{
	if (str == NULL || date == NULL)
		return 0x100;
	sprintf(str, "%4.4d%2.2d%2.2d-%2.2d%2.2d%2.2d",
		date->year, date->month + 1, date->day + 1,
		date->hour, date->minute, date->second);
	return 0;
}

/* Parses "yyyyMMdd-HHmmss"; month and day are stored counting from 0. */
int ak_string_to_date(const char *time_str, struct ak_date *date)
{
	int year = 0;
	int month = 0;
	int day = 0;
	int hour = 0;
	int minute = 0;
	int second = 0;

	if (date == NULL || time_str == NULL)
		return ERROR_TYPE_POINTER_NULL;

	if (sscanf(time_str, "%4d%2d%2d-%2d%2d%2d", &year, &month, &day,
		   &hour, &minute, &second) != 6)
		return ERROR_TYPE_INVALID_ARG;

	date->timezone = 0;
	date->month = month - 1;
	date->day = day - 1;
	date->year = year;
	date->hour = hour;
	date->minute = minute;
	date->second = second;

	return AK_SUCCESS;
}

int ak_sdk_init(sdk_run_config *config)
{
	unsigned int port;

	if (config == NULL) {
		ak_print(MODULE_ID_COMMON, LOG_LEVEL_ERROR,
			 "config param is NULL!\n");
		return ERROR_TYPE_INVALID_ARG;
	}

	if ((unsigned int)config->mem_trace_flag > 1) {
		ak_print(MODULE_ID_COMMON, LOG_LEVEL_ERROR,
			 "mem_trace_flag %d error!\n", config->mem_trace_flag);
		return ERROR_TYPE_INVALID_ARG;
	}

	if ((unsigned int)config->dma_mem_trace_flag > 1) {
		ak_print(MODULE_ID_COMMON, LOG_LEVEL_ERROR,
			 "dma_mem_trace_flag %d error!\n",
			 config->dma_mem_trace_flag);
		return ERROR_TYPE_INVALID_ARG;
	}

	/* init_flag counts the calls; only the first one initialises. */
	if (init_flag > 0) {
		init_flag++;
		ak_print(MODULE_ID_COMMON, LOG_LEVEL_NOTICE,
			 "SDK already init!\n");
		return AK_SUCCESS;
	}
	init_flag++;

	ak_mem_init(config->mem_trace_flag, config->dma_mem_trace_flag);
	ak_print_set_level(MODULE_ID_ALL, LOG_LEVEL_NORMAL);
	ak_print_set_syslog_level(MODULE_ID_ALL, LOG_LEVEL_NORMAL);

	ak_thread_rwlock_init(&tAencMux, NULL);
	ak_thread_rwlock_init(&tAdecMux, NULL);
	ak_thread_rwlock_init(&venc_mux, NULL);
	ak_thread_rwlock_init(&tAiMux, NULL);
	ak_thread_rwlock_init(&tAoMux, NULL);
	ak_thread_rwlock_init(&av_mux_mux, NULL);
	ak_thread_rwlock_init(&demux_mux, NULL);
	ak_thread_rwlock_init(&tVqeMux, NULL);
	ak_thread_rwlock_init(&svp2_mux, NULL);
	ak_thread_rwlock_init(&tAudioEffectMux, NULL);
	ak_thread_rwlock_init(&tAudioDetectMux, NULL);

	output_base_module_version_info();

	if (osal_get_chip_id() == (unsigned int)-1) {
		ak_print(MODULE_ID_COMMON, LOG_LEVEL_ERROR,
			 "Get chip id failed!\n");
		return AK_FAILED;
	}

	/*
	 * A tool server flag is 0 (off), 1 (default port) or a port number.
	 * Vendor behaviour: the flags are checked only here, after init_flag
	 * was raised, so a rejected flag leaves the SDK marked as initialised.
	 */
	port = config->audio_tool_server_flag;
	if (port > 1 && (port < 1025 || port > 65535)) {
		ak_print(MODULE_ID_COMMON, LOG_LEVEL_ERROR,
			 "audio_tool_server_flag should be in range [0|1|1025-65535]");
		return ERROR_TYPE_INVALID_ARG;
	}
	if (port != 0) {
		osal_ats_start(port);
		ats_flag = 1;
	}

	port = config->isp_tool_server_flag;
	if (port > 1 && (port < 1025 || port > 65535)) {
		ak_print(MODULE_ID_COMMON, LOG_LEVEL_ERROR,
			 "isp_tool_server_flag should be in range [0|1|1025-65535]");
		return ERROR_TYPE_INVALID_ARG;
	}
	if (port != 0) {
		osal_its_start(port);
		its_flag = 1;
	}

	return AK_SUCCESS;
}

int ak_sdk_exit(void)
{
	if (init_flag <= 0) {
		ak_print(MODULE_ID_COMMON, LOG_LEVEL_ERROR, "Sdk Not init !");
		return ERROR_TYPE_NOT_INIT;
	}

	if (init_flag != 1) {
		init_flag--;
		return 0;
	}
	init_flag = 0;

	/*
	 * tAudioDetectMux and tAudioEffectMux are not destroyed here, and
	 * ats_flag and its_flag are left set.
	 */
	ak_thread_rwlock_destroy(&tAencMux);
	ak_thread_rwlock_destroy(&tAdecMux);
	ak_thread_rwlock_destroy(&venc_mux);
	ak_thread_rwlock_destroy(&tAiMux);
	ak_thread_rwlock_destroy(&tAoMux);
	ak_thread_rwlock_destroy(&av_mux_mux);
	ak_thread_rwlock_destroy(&demux_mux);
	ak_thread_rwlock_destroy(&tVqeMux);
	ak_thread_rwlock_destroy(&svp2_mux);

	if (ats_flag == 1)
		osal_ats_stop();
	if (its_flag == 1)
		osal_its_stop();
	ak_mem_exit();
	return 0;
}

/*
 * No SDK header declares this function. It tail-calls osal_get_chip_id, so the
 * callee's unsigned int result in r0 is returned unchanged.
 */
unsigned int ak_get_chip_id(void)
{
	return osal_get_chip_id();
}

const char *ak_get_module_name(unsigned int module_id)
{
	if (module_id < 0xff)
		return CSWTCH_31[module_id];
	return "ALL";
}

/* Tail-calls osal_open with the same arguments; the result in r0 is returned. */
int ak_open(const char *pathname, int flags)
{
	return osal_open(pathname, flags);
}

const char *ak_get_chip_type(void)
{
	if (g_pchip_type_str == NULL)
		g_pchip_type_str = g_chip_type[osal_get_chip_type()];
	return g_pchip_type_str;
}

