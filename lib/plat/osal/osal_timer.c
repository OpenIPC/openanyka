// SPDX-License-Identifier: MIT
/* libplat_osal/osal_timer.c: reconstructed from the machine code of Anyka's AK3918AV130
 * libplat_osal, which is published without its source.
 */
#include <signal.h>
#include <stdint.h>
#include <string.h>
#include <sys/prctl.h>
#include <time.h>
#include <errno.h>
#include <pthread.h>
#include "ak_log.h"
#include <stdio.h>
#include <sys/time.h>
#include <stddef.h>

static void *thread_func(void *arg);
int osal_timer_init(int begin, int end);
int osal_timer_create(void **timer, void (*handler)(void *), void *arg);
int osal_timer_start(void *timer, const struct timeval *interval);
void osal_timer_destroy(void *timer);
void osal_timer_stop(void *timer);
int osal_timer_restart(void *timer);
int osal_timer_get_expired_times(void);

static unsigned char gc_init;
static unsigned char ga_sigthread[8840];
static int gi_sig_begin;
static int gi_sig_end;
extern int osal_timer_init(int, int);
static void *thread_func(void *);
extern int osal_timer_start(void *timer, const struct timeval *interval);
extern void osal_timer_stop(void *timer);

/* SDK osal_timer.o .data and .bss. There are 65 0x88-byte signal entries. */
static int gi_sig_begin = 34;
static int gi_sig_end = 64;
static unsigned char gc_init;
/* The initializer makes the merger see an object, not a prototype; still .bss. */
static __attribute__((aligned(4))) unsigned char ga_sigthread[8840] = { 0 };

static void *thread_func(void *arg)
{
    unsigned char *p = arg;
    struct timespec timeout = { 1, 0 };
    sigset_t set;
    siginfo_t info;
    int result;

    memset(&info, 0, sizeof(info));
    prctl(PR_SET_NAME, p + 0x17);
    sigemptyset(&set);
    sigaddset(&set, *(int32_t *)(p + 8));
    do {
        result = sigtimedwait(&set, &info, &timeout);
        if (result == *(int32_t *)(p + 8))
            (*(void (**)(void *))(p + 12))(*(void **)(p + 16));
    } while (p[0x14] != 1);
    p[0x15] = 0;
    if (p[0x16] == 1)
        timer_delete((timer_t)(uintptr_t)*(uint32_t *)(p + 4));
    /*
     * Stock sets no result: r0 holds whatever the last call returned. The only
     * pthread_join() passes NULL and ignores it.
     */
    return NULL;
}

int osal_timer_init(int begin, int end)
{
    sigset_t set;
    int i, error;
    if (gc_init == 1)
        return 0;
    if (!begin) begin = 34;
    if (!end) end = 64;
    if (begin < 34) {
        ak_print(9, 1, "[%s:%d] sig_begin= %d < %d \n", "osal_timer_init", 103, begin, 34);
        return -1;
    }
    if (end > 64) {
        ak_print(9, 1, "[%s:%d] sig_end= %d > %d \n", "osal_timer_init", 108, end, 64);
        return -1;
    }
    gi_sig_begin = begin;
    gi_sig_end = end;
    memset(ga_sigthread, 0, 0x2288);
    sigemptyset(&set);
    for (i = begin; i <= end; ++i)
        sigaddset(&set, i);
    if (pthread_sigmask(SIG_BLOCK, &set, NULL) != 0) {
        error = errno;
        ak_print(9, 1, "[%s:%d] errno= %d error= '%s'\n", "osal_timer_init", 123, error, strerror(error));
    }
    gc_init = 1;
    return 0;
}

int osal_timer_create(void **timer, void (*handler)(void *), void *arg)
{
    int signal;
    unsigned char *p;
    if (!gc_init)
        osal_timer_init(0, 0);
    if (!handler || !timer) {
        ak_print(9, 1, "[%s:%d] Invalid argument\n", "osal_timer_create", 148);
        return -1;
    }
    for (signal = gi_sig_begin; signal <= gi_sig_end; ++signal) {
        p = ga_sigthread + signal * 0x88;
        if (*(int32_t *)(p + 8) == 0)
            break;
    }
    if (signal > gi_sig_end || signal == 0)
        return -1;
    p = ga_sigthread + signal * 0x88;
    *(int32_t *)(p + 0x3c) = signal;
    *(int32_t *)(p + 8) = signal;
    *(void (**)(void *))(p + 12) = handler;
    *(void **)(p + 16) = arg;
    *(int32_t *)(p + 0x40) = 0;
    p[0x14] = p[0x15] = p[0x16] = 0;
    snprintf((char *)p + 0x17, 32, "ak_timer.%d", signal);
    *timer = p;
    return 0;
}

int osal_timer_start(void *timer, const struct timeval *interval)
{
    unsigned char *p = timer;
    int32_t *stored;
    int32_t sec, nsec;
    int error;
    timer_t id;
    struct sigevent event;
    struct itimerspec spec;
    const char *fmt = "[%s:%d] timer_t_id= %p i_signal= %d tv_sec= %ld tv_nsec= %ld\n";
    if (!p) {
        ak_print(9, 1, "[%s:%d] Invalid argument\n", "osal_timer_start", 190);
        return -1;
    }
    if (p[0x15] != 1) {
        p[0x15] = 1;
        pthread_create((pthread_t *)p, NULL, thread_func, p);
    }
    if (p[0x16] == 1)
        return 0;
    memset(&event, 0, sizeof(event));
    event.sigev_value.sival_int = *(int32_t *)(p + 0x38);
    event.sigev_signo = *(int32_t *)(p + 0x3c);
    event.sigev_notify = *(int32_t *)(p + 0x40);
    if (timer_create(CLOCK_MONOTONIC, &event, &id) < 0) {
        error = errno;
        ak_print(9, 1, "[%s:%d] errno= %d error= '%s'\n", "osal_timer_start", 207, error, strerror(error));
        ak_print(9, 1, "[%s:%d] p_sigthread->sigevent_set.sigev_notify= %d p_sigthread->sigevent_set.sigev_signo = %d\n", "osal_timer_start", 212, *(int32_t *)(p + 0x40), *(int32_t *)(p + 0x3c));
        return -1;
    }
    *(uint32_t *)(p + 4) = (uintptr_t)id;
    stored = (int32_t *)(p + 0x78);
    if (interval) {
        sec = (int32_t)interval->tv_sec;
        nsec = (int32_t)((uint32_t)interval->tv_usec * 1000U);
        stored[0] = stored[2] = sec;
        stored[1] = stored[3] = nsec;
    }
    sec = stored[0];
    nsec = stored[1];
    if (stored[2] == 0 && stored[3] == 0) {
        ak_print(9, 1, fmt, "osal_timer_start", 228, id, *(int32_t *)(p + 8), (long)sec, (long)nsec);
        return -1;
    }
    ak_print(9, 5, fmt, "osal_timer_start", 235, id, *(int32_t *)(p + 8), (long)sec, (long)nsec);
    spec.it_interval.tv_sec = stored[0];
    spec.it_interval.tv_nsec = stored[1];
    spec.it_value.tv_sec = stored[2];
    spec.it_value.tv_nsec = stored[3];
    if (timer_settime(id, 0, &spec, NULL) < 0) {
        error = errno;
        ak_print(9, 1, "[%s:%d] errno= %d error= '%s'\n", "osal_timer_start", 241, error, strerror(error));
        return -1;
    }
    p[0x16] = 1;
    return 0;
}

void osal_timer_destroy(void *timer)
{
    int first, last, i;
    unsigned char *p;
    if (timer) {
        first = last = *(int32_t *)((unsigned char *)timer + 8);
    } else {
        first = gi_sig_begin;
        last = gi_sig_end;
    }
    for (i = first; i <= last; ++i) {
        p = ga_sigthread + i * 0x88;
        if (p[0x15] == 1) {
            p[0x14] = 1;
            pthread_join((pthread_t)(uintptr_t)*(uint32_t *)p, NULL);
            memset(p, 0, 0x88);
        }
    }
    if (!timer)
        memset(ga_sigthread, 0, 0x2288);
    gc_init = 0;
}

void osal_timer_stop(void *timer)
{
    unsigned char *bytes = timer;
    int timer_id;
    int ret;
    int error;

    if (timer == NULL)
        return;

    if (bytes[0x16] != 1)
        return;

    timer_id = *(int *)(bytes + 4);
    ret = timer_delete((timer_t)timer_id);
    if (ret < 0) {
        error = errno;
        ak_print(9, 1, "[%s:%d] errno= %d error= '%s'\n",
                 "osal_timer_stop", 300, error, strerror(error));
        return;
    }

    bytes[0x16] = 0;
    *(int *)(bytes + 4) = 0;
}

int osal_timer_restart(void *timer)
{
    /* The stock code returns 0, not an error, for a NULL timer. */
    if (timer == NULL)
        return 0;

    osal_timer_stop(timer);

    /* A NULL interval reuses the one stored by the previous start. */
    return osal_timer_start(timer, NULL);
}

int osal_timer_get_expired_times(void)
{
	ak_print(9, 1, "[%s:%d] not support api \n",
	         "osal_timer_get_expired_times", 336);
	return -1;
}

