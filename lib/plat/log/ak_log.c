// SPDX-License-Identifier: MIT
/* libplat_log/ak_log.c: reconstructed from the machine code of Anyka's AK3918AV130
 * libplat_log, which is published without its source.
 */
#include <stdio.h>
#include <string.h>
#include "ak_log.h"
#include <stddef.h>
#include "ak_common.h"
#include <stdarg.h>
#include <stdlib.h>
#include <sys/time.h>
#include <time.h>

static int exec_sys_log_00010000(int module_id, int level, const char *time_str, long usec, const char *msg);
const char *ak_print_get_version(void);
int exec_print(int module_id, int level, const char *time_str, long usec, const char *msg);
int exec_sys_log(int module_id, int level, const char *time_str, long usec, const char *msg);
int ak_print(int module_id, int level, const char *fmt, ...);
void print_normal(const char *fmt, ...);
int ak_print_set_level(int module_id, int level);
int ak_print_set_syslog_level(int module_id, int level);

extern const char *ak_get_module_name(unsigned int module_id);
extern void osal_syslog(int level, const char *message);
static const char log_version[20];
static int log_level[255];
static int sys_log_level[255];
static int exec_sys_log_00010000(int module_id, int level,
				 const char *time_str, long usec,
				 const char *msg);
extern int exec_print(int module_id, int level, const char *time_str,
		      long usec, const char *msg);
extern int exec_sys_log(int module_id, int level, const char *time_str,
			long usec, const char *msg);

/* SDK ak_log.o .rodata+0x0 (20 bytes). */
static const char log_version[20] = "libplat_log V2.0.00";
/*
 * SDK ak_log.o .bss+0x0 and .bss+0x3fc, one level per module, all 0 (nothing
 * printed) until set. Keep this order: the unchecked index MODULE_ID_ALL (255)
 * reads sys_log_level[0] through log_level.
 */
static int log_level[255];
static int sys_log_level[255];

static int exec_sys_log_00010000(int module_id, int level, const char *time_str,
			  long usec, const char *msg)
{
	char buf[1024];

	memset(buf, 0, sizeof(buf));
	snprintf(buf, sizeof(buf), "[%8s][%s %03ld] %s",
		 ak_get_module_name(module_id), time_str, usec / 1000, msg);

	switch (level) {
	case LOG_LEVEL_ERROR:
	case LOG_LEVEL_WARNING:
	case LOG_LEVEL_NOTICE:
	case LOG_LEVEL_NORMAL:
	case LOG_LEVEL_INFO:
	case LOG_LEVEL_DEBUG:
		osal_syslog(level, buf);
		break;
	}

	return 0;
}

const char *ak_print_get_version(void)
{
	return log_version;
}

int exec_print(int module_id, int level, const char *time_str, long usec,
	       const char *msg)
{
	/*
	 * Vendor bug: module_id is not checked for negative values, and
	 * MODULE_ID_ALL (255) is one past the end of log_level.
	 */
	if (level > LOG_LEVEL_DEBUG || module_id > MODULE_ID_ALL)
		return ERROR_TYPE_INVALID_ARG;

	if (level > log_level[module_id])
		return 0;

	switch (level) {
	case LOG_LEVEL_ERROR:
		printf("\033[1;31m[%8s][%s %03ld] %s\033[m",
		       ak_get_module_name(module_id), time_str, usec / 1000,
		       msg);
		break;
	case LOG_LEVEL_WARNING:
		printf("\033[0;35m[%8s][%s %03ld] %s\033[m",
		       ak_get_module_name(module_id), time_str, usec / 1000,
		       msg);
		break;
	case LOG_LEVEL_NOTICE:
		printf("\033[1;33m[%8s][%s %03ld] %s\033[m",
		       ak_get_module_name(module_id), time_str, usec / 1000,
		       msg);
		break;
	case LOG_LEVEL_NORMAL:
		printf("[%8s][%s %03ld] %s",
		       ak_get_module_name(module_id), time_str, usec / 1000,
		       msg);
		break;
	case LOG_LEVEL_INFO:
		printf("\033[0;32;34m[%8s][%s %03ld] %s\033[m",
		       ak_get_module_name(module_id), time_str, usec / 1000,
		       msg);
		break;
	case LOG_LEVEL_DEBUG:
		printf("\033[0;32;32m[%8s][%s %03ld] %s\033[m",
		       ak_get_module_name(module_id), time_str, usec / 1000,
		       msg);
		break;
	}

	return 0;
}

int exec_sys_log(int module_id, int level, const char *time_str, long usec,
		 const char *msg)
{
	/*
	 * Vendor bug: module_id is not checked for negative values, and
	 * MODULE_ID_ALL (255) is one past the end of sys_log_level.
	 */
	if (level > LOG_LEVEL_DEBUG || module_id > MODULE_ID_ALL)
		return ERROR_TYPE_INVALID_ARG;

	if (level > sys_log_level[module_id])
		return 0;

	return exec_sys_log_00010000(module_id, level, time_str, usec, msg);
}

int ak_print(int module_id, int level, const char *fmt, ...)
{
	char buf[1024];
	char time_str[26] = { 0 };
	struct timeval tv;
	struct tm tm;
	time_t sec;
	va_list ap;
	char *long_msg = NULL;
	int len;

	/*
	 * Vendor bug: module_id is not checked for negative values, and
	 * MODULE_ID_ALL (255) is one past the end of both level tables.
	 */
	if (level > LOG_LEVEL_DEBUG || module_id > MODULE_ID_ALL)
		return ERROR_TYPE_INVALID_ARG;

	if (level > sys_log_level[module_id] && level > log_level[module_id])
		return 0;

	memset(buf, 0, sizeof(buf));
	va_start(ap, fmt);
	len = vsnprintf(buf, sizeof(buf), fmt, ap);
	va_end(ap);

	/* Vendor bug: len == 1024 is also truncated but is not retried. */
	if (len > 1024) {
		int size = ((len >> 10) + 1) * 1024;

		long_msg = malloc(size);
		if (!long_msg)
			return ERROR_TYPE_MALLOC_FAILED;

		va_start(ap, fmt);
		len = vsnprintf(long_msg, size, fmt, ap);
		va_end(ap);
	}

	memset(&tm, 0, sizeof(tm));
	gettimeofday(&tv, NULL);
	sec = tv.tv_sec;
	localtime_r(&sec, &tm);
	strftime(time_str, sizeof(time_str), "%Y-%m-%d %H:%M:%S", &tm);

	if (level <= log_level[module_id])
		exec_print(module_id, level, time_str, tv.tv_usec,
			   len > 1024 ? long_msg : buf);

	if (level <= sys_log_level[module_id]) {
		/* syslog gets at most the first 1023 bytes */
		if (len > 1024)
			snprintf(buf, sizeof(buf), "%s", long_msg);
		exec_sys_log(module_id, level, time_str, tv.tv_usec, buf);
	}

	fflush(stdout);
	fflush(stderr);
	if (long_msg)
		free(long_msg);

	return 0;
}

void print_normal(const char *fmt, ...)
{
	char buf[1024];
	va_list ap;

	va_start(ap, fmt);
	memset(buf, 0, sizeof(buf));
	vsnprintf(buf, sizeof(buf), fmt, ap);
	va_end(ap);
	ak_print(3, LOG_LEVEL_NORMAL, buf);
}

int ak_print_set_level(int module_id, int level)
{
	int i;

	/* Vendor bug: negative module_id and level are accepted. */
	if (level > LOG_LEVEL_DEBUG || module_id > MODULE_ID_ALL) {
		ak_print(MODULE_ID_LOG, LOG_LEVEL_ERROR,
			 "Set print level failed, module_id = %d, level = %d\n",
			 module_id, level);
		return ERROR_TYPE_INVALID_ARG;
	}

	if (module_id == MODULE_ID_ALL) {
		for (i = 0; i < 255; i++)
			log_level[i] = level;
	} else {
		log_level[module_id] = level;
	}

	return 0;
}

int ak_print_set_syslog_level(int module_id, int level)
{
	int i;

	/* Vendor bug: negative module_id and level are accepted. */
	if (level > LOG_LEVEL_DEBUG || module_id > MODULE_ID_ALL) {
		/*
		 * Vendor bug: the caller's module_id is used as the log's
		 * module, so an out-of-range module_id prints nothing.
		 */
		ak_print(module_id, LOG_LEVEL_ERROR,
			 "set syslog level failed, module_id = %d, level = %d\n",
			 module_id, level);
		return ERROR_TYPE_INVALID_ARG;
	}

	if (module_id == MODULE_ID_ALL) {
		for (i = 0; i < 255; i++)
			sys_log_level[i] = level;
	} else {
		sys_log_level[module_id] = level;
	}

	return 0;
}

