// SPDX-License-Identifier: MIT
/* libplat_osal/osal_log.c: reconstructed from the machine code of Anyka's AK3918AV130
 * libplat_osal, which is published without its source.
 */
#include <syslog.h>
#include <ak_log.h>

void osal_syslog(int level, const char *message);

void osal_syslog(int level, const char *message)
{
    int priority;

    switch (level) {
    case LOG_LEVEL_ERROR:
        priority = LOG_ERR;
        break;
    case LOG_LEVEL_WARNING:
        priority = LOG_WARNING;
        break;
    case LOG_LEVEL_NOTICE:
        priority = LOG_NOTICE;
        break;
    case LOG_LEVEL_NORMAL:
    case LOG_LEVEL_INFO:
        priority = LOG_INFO;
        break;
    case LOG_LEVEL_DEBUG:
        priority = LOG_DEBUG;
        break;
    default:
        return;
    }

    /* Stock tail-calls syslog; the message is its format string (vendor bug). */
    syslog(priority, message);
}

