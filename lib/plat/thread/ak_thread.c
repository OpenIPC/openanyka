// SPDX-License-Identifier: MIT
/* libplat_thread/ak_thread.c: reconstructed from the machine code of Anyka's AK3918AV130
 * libplat_thread, which is published without its source.
 */
#include <string.h>
#include <pthread.h>
#include <sched.h>
#include "ak_common.h"
#include "ak_log.h"
#include "ak_thread.h"
#include <ak_thread.h>
#include <semaphore.h>

const char *ak_thread_get_version(void);
int ak_thread_create(ak_pthread_t *id, thread_func func, void *arg, int stack_size, int priority);
int ak_thread_join(ak_pthread_t id);
int ak_thread_detach(ak_pthread_t id);
int ak_thread_cancel(ak_pthread_t id);
void ak_thread_exit(void);
long int ak_thread_get_tid(void);
int ak_thread_mutex_lock(ak_mutex_t *mutex);
int ak_thread_mutex_unlock(ak_mutex_t *mutex);
int ak_thread_mutex_destroy(ak_mutex_t *mutex);
int ak_thread_sem_init(ak_sem_t *sem, unsigned int value);
int ak_thread_sem_post(ak_sem_t *sem);
int ak_thread_sem_wait(ak_sem_t *sem);
int ak_thread_sem_destroy(ak_sem_t *sem);
int ak_thread_sem_trywait(ak_sem_t *sem);
int ak_thread_sem_timedwait(ak_sem_t *sem, const struct timespec *abs_timeout);
int ak_thread_set_name(const char *name);
int ak_thread_cond_init(ak_cond_t *cond);
int ak_thread_cond_destroy(ak_cond_t *cond);
int ak_thread_cond_wait(ak_cond_t *cond, ak_mutex_t *mutex);
int ak_thread_cond_timedwait(ak_cond_t *cond, ak_mutex_t *mutex, const struct timespec *abstime);
int ak_thread_cond_signal(ak_cond_t *cond);
int ak_thread_cond_broadcast(ak_cond_t *cond);
int ak_thread_mutexattr_init(ak_mutexattr_t *attr);
int ak_thread_mutexattr_destroy(ak_mutexattr_t *attr);
int ak_thread_mutexattr_settype(ak_mutexattr_t *attr, int kind);
int ak_thread_mutexattr_gettype(const ak_mutexattr_t *attr, int *kind);
int ak_thread_rwlock_init(ak_rwlock_t *rwlock, ak_rwlockattr_t *rwlockattr);
int ak_thread_rwlock_destroy(ak_rwlock_t *rwlock);
int ak_thread_rwlock_rdlock(ak_rwlock_t *rwlock);
int ak_thread_rwlock_wrlock(ak_rwlock_t *rwlock);
int ak_thread_rwlock_tryrdlock(ak_rwlock_t *rwlock);
int ak_thread_rwlock_trywrlock(ak_rwlock_t *rwlock);
int ak_thread_rwlock_unlock(ak_rwlock_t *rwlock);
int ak_thread_rwlockattr_init(ak_rwlockattr_t *rwlockattr);
int ak_thread_rwlockattr_destroy(ak_rwlockattr_t *rwlockattr);
int ak_thread_rwlockattr_getpshared(ak_rwlockattr_t *rwlockattr, int *value);
int ak_thread_rwlockattr_setpshared(ak_rwlockattr_t *rwlockattr, int value);
__attribute__((section(".fastbootcode"))) __attribute__((section(".fastbootcode"))) int ak_thread_mutex_init(ak_mutex_t *mutex, ak_mutexattr_t *attr);

static const char thread_version[];
extern int osal_thread_get_tid(void);
extern int osal_thread_set_name(const char *name);

static const char thread_version[] = "libplat_thread V2.0.00";

const char *ak_thread_get_version(void)
{
	return thread_version;
}

int ak_thread_create(ak_pthread_t *id, thread_func func, void *arg,
		     int stack_size, int priority)
{
	pthread_attr_t attr;
	int ret;

	memset(&attr, 0, sizeof(attr));
	ret = pthread_attr_init(&attr);
	if (ret != 0) {
		ak_print(MODULE_ID_THREAD, LOG_LEVEL_ERROR,
			 "[%s:%d] pthread_attr_init, ret: %d, %s\n",
			 __func__, 38, ret, strerror(ret));
		return ret;
	}

	/* A priority of -1 keeps the default scheduling attributes. */
	if (priority != -1) {
		struct sched_param param;

		ret = pthread_attr_setinheritsched(&attr,
						   PTHREAD_EXPLICIT_SCHED);
		if (ret != 0) {
			ak_print(MODULE_ID_THREAD, LOG_LEVEL_ERROR,
				 "[%s:%d] setinheritsched, ret: %d, %s\n",
				 __func__, 48, ret, strerror(ret));
			goto out;
		}

		ret = pthread_attr_setschedpolicy(&attr, SCHED_RR);
		if (ret != 0) {
			ak_print(MODULE_ID_THREAD, LOG_LEVEL_ERROR,
				 "[%s:%d] setschedpolicy, ret: %d, %s\n",
				 __func__, 59, ret, strerror(ret));
			goto out;
		}

		param.sched_priority = priority;
		ret = pthread_attr_setschedparam(&attr, &param);
		if (ret != 0) {
			ak_print(MODULE_ID_THREAD, LOG_LEVEL_ERROR,
				 "[%s:%d] setschedparam, ret: %d, %s\n",
				 __func__, 68, ret, strerror(ret));
			goto out;
		}
	}

	ret = pthread_attr_setstacksize(&attr, stack_size);
	if (ret != 0) {
		ak_print(MODULE_ID_THREAD, LOG_LEVEL_ERROR,
			 "[%s:%d] setstacksize, ret: %d, %s\n",
			 __func__, 76, ret, strerror(ret));
		goto out;
	}

	ret = pthread_create(id, &attr, func, arg);
	if (ret != 0)
		ak_print(MODULE_ID_THREAD, LOG_LEVEL_ERROR,
			 "[%s:%d] pthread_create, ret: %d, %s\n",
			 __func__, 83, ret, strerror(ret));

out:
	pthread_attr_destroy(&attr);
	return ret;
}

int ak_thread_join(ak_pthread_t id)
{
	return pthread_join(id, NULL);
}

int ak_thread_detach(ak_pthread_t id)
{
	return pthread_detach(id);
}

int ak_thread_cancel(ak_pthread_t id)
{
	return pthread_cancel(id);
}

void ak_thread_exit(void)
{
	pthread_exit(NULL);
}

long int ak_thread_get_tid(void)
{
	return osal_thread_get_tid();
}

int ak_thread_mutex_lock(ak_mutex_t *mutex)
{
	return pthread_mutex_lock(mutex);
}

int ak_thread_mutex_unlock(ak_mutex_t *mutex)
{
	return pthread_mutex_unlock(mutex);
}

int ak_thread_mutex_destroy(ak_mutex_t *mutex)
{
	return pthread_mutex_destroy(mutex);
}

int ak_thread_sem_init(ak_sem_t *sem, unsigned int value)
{
	return sem_init(sem, 0, value);
}

int ak_thread_sem_post(ak_sem_t *sem)
{
	return sem_post(sem);
}

int ak_thread_sem_wait(ak_sem_t *sem)
{
	return sem_wait(sem);
}

int ak_thread_sem_destroy(ak_sem_t *sem)
{
	return sem_destroy(sem);
}

int ak_thread_sem_trywait(ak_sem_t *sem)
{
	return sem_trywait(sem);
}

int ak_thread_sem_timedwait(ak_sem_t *sem, const struct timespec *abs_timeout)
{
	return sem_timedwait(sem, abs_timeout);
}

int ak_thread_set_name(const char *name)
{
	char buf[16] = { 0 };

	if (!name) {
		/*
		 * Stock logs and does not return here. It then runs strncpy()
		 * with the NULL name, which looks like a vendor bug; kept as is.
		 */
		ak_print(1, 1, "[%s:%d] invalid name\n", __func__, 207);
	}
	strncpy(buf, name, 15);
	return osal_thread_set_name(buf);
}

int ak_thread_cond_init(ak_cond_t *cond)
{
	return pthread_cond_init(cond, NULL);
}

int ak_thread_cond_destroy(ak_cond_t *cond)
{
	return pthread_cond_destroy(cond);
}

int ak_thread_cond_wait(ak_cond_t *cond, ak_mutex_t *mutex)
{
	return pthread_cond_wait(cond, mutex);
}

int ak_thread_cond_timedwait(ak_cond_t *cond, ak_mutex_t *mutex,
			     const struct timespec *abstime)
{
	return pthread_cond_timedwait(cond, mutex, abstime);
}

int ak_thread_cond_signal(ak_cond_t *cond)
{
	return pthread_cond_signal(cond);
}

int ak_thread_cond_broadcast(ak_cond_t *cond)
{
	return pthread_cond_broadcast(cond);
}

int ak_thread_mutexattr_init(ak_mutexattr_t *attr)
{
	return pthread_mutexattr_init(attr);
}

int ak_thread_mutexattr_destroy(ak_mutexattr_t *attr)
{
	return pthread_mutexattr_destroy(attr);
}

int ak_thread_mutexattr_settype(ak_mutexattr_t *attr, int kind)
{
	if ((unsigned int)kind < 2)
		return pthread_mutexattr_settype(attr, kind);

	ak_print(1, 3, "Mutex type(%d) not support!\n", kind);
	return 0x104;
}

int ak_thread_mutexattr_gettype(const ak_mutexattr_t *attr, int *kind)
{
	return pthread_mutexattr_gettype(attr, kind);
}

int ak_thread_rwlock_init(ak_rwlock_t *rwlock, ak_rwlockattr_t *rwlockattr)
{
	return pthread_rwlock_init(rwlock, rwlockattr);
}

int ak_thread_rwlock_destroy(ak_rwlock_t *rwlock)
{
	return pthread_rwlock_destroy(rwlock);
}

int ak_thread_rwlock_rdlock(ak_rwlock_t *rwlock)
{
	return pthread_rwlock_rdlock(rwlock);
}

int ak_thread_rwlock_wrlock(ak_rwlock_t *rwlock)
{
	return pthread_rwlock_wrlock(rwlock);
}

int ak_thread_rwlock_tryrdlock(ak_rwlock_t *rwlock)
{
	return pthread_rwlock_tryrdlock(rwlock);
}

int ak_thread_rwlock_trywrlock(ak_rwlock_t *rwlock)
{
	return pthread_rwlock_trywrlock(rwlock);
}

int ak_thread_rwlock_unlock(ak_rwlock_t *rwlock)
{
	return pthread_rwlock_unlock(rwlock);
}

int ak_thread_rwlockattr_init(ak_rwlockattr_t *rwlockattr)
{
	return pthread_rwlockattr_init(rwlockattr);
}

int ak_thread_rwlockattr_destroy(ak_rwlockattr_t *rwlockattr)
{
	return pthread_rwlockattr_destroy(rwlockattr);
}

int ak_thread_rwlockattr_getpshared(ak_rwlockattr_t *rwlockattr, int *value)
{
	return pthread_rwlockattr_getpshared(rwlockattr, value);
}

int ak_thread_rwlockattr_setpshared(ak_rwlockattr_t *rwlockattr, int value)
{
	return pthread_rwlockattr_setpshared(rwlockattr, value);
}

__attribute__((section(".fastbootcode"))) __attribute__((section(".fastbootcode")))
int ak_thread_mutex_init(ak_mutex_t *mutex, ak_mutexattr_t *attr)
{
	return pthread_mutex_init(mutex, attr);
}

