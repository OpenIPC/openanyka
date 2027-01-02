// SPDX-License-Identifier: MIT
/*
 * The interface of Anyka's AK3918AV130 libraries, as programs built for the
 * SDK expect it: the declarations of the SDK's ak_thread.h without its comments.
 */
#ifndef _AK_THREAD_H_
#define _AK_THREAD_H_

#include <semaphore.h>
#include <pthread.h>

#define ANYKA_THREAD_NORMAL_STACK_SIZE 	(200*1024)
#define ANYKA_THREAD_MIN_STACK_SIZE 	(100*1024)

#define ANYKA_THREAD_PRIO_HIGH      40
#define ANYKA_THREAD_PRIO_NORMAL    60
#define ANYKA_THREAD_PRIO_LOW       80

enum ak_mutex_attr {
    AK_MUTEX_ATTR_NORMAL,
    AK_MUTEX_ATTR_RECURSIVE,
};

typedef sem_t                ak_sem_t;

typedef pthread_t            ak_pthread_t;

typedef pthread_attr_t       ak_pthread_attr_t;

typedef pthread_mutex_t      ak_mutex_t;

typedef pthread_mutexattr_t	 ak_mutexattr_t;

typedef pthread_rwlock_t     ak_rwlock_t;

typedef pthread_rwlockattr_t ak_rwlockattr_t;

typedef pthread_cond_t       ak_cond_t;

typedef void* (* thread_func)(void *param);

#ifdef __cplusplus
extern "C" {
#endif

const char* ak_thread_get_version(void);

int ak_thread_create(ak_pthread_t *id, thread_func func, void *arg,
        int stack_size, int priority);

int ak_thread_join(ak_pthread_t id);

int ak_thread_detach(ak_pthread_t id);

int ak_thread_cancel(ak_pthread_t id);

void ak_thread_exit(void);

long int ak_thread_get_tid(void);

int ak_thread_mutex_init(ak_mutex_t *mutex, ak_mutexattr_t *attr);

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

int ak_thread_cond_timedwait(ak_cond_t *cond,
        ak_mutex_t *mutex, const struct timespec *abstime);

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

int ak_thread_rwlockattr_init(ak_rwlockattr_t * rwlockattr);

int ak_thread_rwlockattr_destroy(ak_rwlockattr_t * rwlockattr);

int ak_thread_rwlockattr_getpshared(ak_rwlockattr_t * rwlockattr, int *value);

int ak_thread_rwlockattr_setpshared(ak_rwlockattr_t * rwlockattr, int value);

#ifdef __cplusplus
}
#endif
#endif
