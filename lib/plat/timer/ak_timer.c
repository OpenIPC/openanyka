// SPDX-License-Identifier: MIT
/* libplat_timer/ak_timer.c: reconstructed from the machine code of Anyka's AK3918AV130
 * libplat_timer, which is published without its source.
 */
#include <sys/time.h>

const char *ak_timer_get_version(void);
int ak_timer_init(int sig_begin, int sig_end);
int ak_timer_create(void **timer, void (*handler)(void *), void *data);
int ak_timer_start(void *timer, const struct timeval *interval);
void ak_timer_destroy(void *timer);
void ak_timer_stop(void *timer);
int ak_timer_restart(void *timer);
int ak_timer_get_expired_times(void);

extern int osal_timer_init(int sig_begin, int sig_end);
extern int osal_timer_create(void **timer, void (*handler)(void *), void *data);
extern int osal_timer_start(void *timer, const struct timeval *interval);
extern void osal_timer_destroy(void *timer);
extern void osal_timer_stop(void *timer);
extern int osal_timer_restart(void *timer);
extern int osal_timer_get_expired_times(void);

const char *ak_timer_get_version(void)
{
	return "libplat_timer V2.0.00";
}

int ak_timer_init(int sig_begin, int sig_end)
{
	return osal_timer_init(sig_begin, sig_end);
}

int ak_timer_create(void **timer, void (*handler)(void *), void *data)
{
	return osal_timer_create(timer, handler, data);
}

int ak_timer_start(void *timer, const struct timeval *interval)
{
	return osal_timer_start(timer, interval);
}

void ak_timer_destroy(void *timer)
{
	osal_timer_destroy(timer);
}

void ak_timer_stop(void *timer)
{
	osal_timer_stop(timer);
}

int ak_timer_restart(void *timer)
{
	return osal_timer_restart(timer);
}

int ak_timer_get_expired_times(void)
{
	return osal_timer_get_expired_times();
}

