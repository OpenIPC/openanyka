// SPDX-License-Identifier: MIT
/*
 * The interface of Anyka's AK3918AV130 libraries, as programs built for the
 * SDK expect it: the declarations of the SDK's ak_log.h without its comments.
 */
#ifndef _AK_LOG_H_
#define _AK_LOG_H_

enum LOG_LEVEL {
    LOG_LEVEL_RESERVED = 0,
    LOG_LEVEL_ERROR,
    LOG_LEVEL_WARNING,
    LOG_LEVEL_NOTICE,
    LOG_LEVEL_NORMAL,
    LOG_LEVEL_INFO,
    LOG_LEVEL_DEBUG,
};

int ak_print(int module_id, int level, \
    const char *fmt, ...)__attribute__((format(printf,3,4)));

#define ak_print_error(module_id, fmt, arg...) \
    ak_print(module_id, LOG_LEVEL_ERROR, fmt, ##arg)
#define ak_print_warning(module_id, fmt, arg...) \
    ak_print(module_id, LOG_LEVEL_WARNING, fmt, ##arg)
#define ak_print_notice(module_id, fmt, arg...) \
    ak_print(module_id, LOG_LEVEL_NOTICE, fmt, ##arg)
#define ak_print_normal(module_id, fmt, arg...) \
    ak_print(module_id, LOG_LEVEL_NORMAL, fmt, ##arg)
#define ak_print_info(module_id, fmt, arg...) \
    ak_print(module_id, LOG_LEVEL_INFO, fmt, ##arg)
#define ak_print_debug(module_id, fmt, arg...) \
    ak_print(module_id, LOG_LEVEL_DEBUG, fmt, ##arg)

#define ak_print_error_ex(module_id, fmt, arg...) \
    ak_print(module_id, LOG_LEVEL_ERROR, "[%s:%d] "fmt, \
        (char *)__func__, __LINE__, ##arg)
#define ak_print_warning_ex(module_id, fmt, arg...) \
    ak_print(module_id, LOG_LEVEL_WARNING, "[%s:%d] "fmt, \
        (char *)__func__, __LINE__, ##arg)
#define ak_print_notice_ex(module_id, fmt, arg...) \
    ak_print(module_id, LOG_LEVEL_NOTICE, "[%s:%d] "fmt, \
        (char *)__func__, __LINE__, ##arg)
#define ak_print_normal_ex(module_id, fmt, arg...) \
    ak_print(module_id, LOG_LEVEL_NORMAL, "[%s:%d] "fmt, \
        (char *)__func__, __LINE__, ##arg)
#define ak_print_info_ex(module_id, fmt, arg...) \
    ak_print(module_id, LOG_LEVEL_INFO, "[%s:%d] "fmt, \
        (char *)__func__, __LINE__, ##arg)
#define ak_print_debug_ex(module_id, fmt, arg...) \
    ak_print(module_id, LOG_LEVEL_DEBUG,  "[%s:%d] "fmt, \
        (char *)__func__, __LINE__, ##arg)

const char* ak_print_get_version(void);

int ak_print_set_level(int module_id, int level);

int ak_print_set_syslog_level(int module_id, int level);

#endif
