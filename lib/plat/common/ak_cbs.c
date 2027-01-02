// SPDX-License-Identifier: MIT
/* libplat_common/ak_cbs.c: reconstructed from the machine code of Anyka's AK3918AV130
 * libplat_common, which is published without its source.
 */
#include "ak_common.h"
#include "ak_mem.h"
#include "ak_thread.h"
#include <stddef.h>
#include <stdint.h>
#include <time.h>
#include <stdbool.h>
#include "ak_log.h"

void *ak_cb_mutex_init(int lock_on_init);
int ak_cb_mutex_destroy(ak_mutex_t *mutex);
unsigned int ak_cb_mutex_lock(ak_mutex_t *mutex);
unsigned int ak_cb_mutex_unlock(ak_mutex_t *mutex);
void *ak_cb_sem_init(unsigned int value);
int ak_cb_sem_destroy(ak_sem_t *sem);
unsigned int ak_cb_sem_wait(ak_sem_t *sem, unsigned int timeout_ms);
int ak_cb_sem_post(ak_sem_t *sem);
void ak_cb_release_frame_buf(void);
void ak_cb_module_clock(void);
void ak_cb_module_reset(void);
void ak_cb_irq_wait(void);
int ak_cb_atomic_increment(int *value);
int ak_cb_atomic_decrement(int *value);
void *ak_cb_event_create(int arg1);
int ak_cb_event_delete(void *ev);
int ak_cb_event_wait(void *event, unsigned int timeout_ms);
bool ak_cb_event_set(void *ev);
void *ak_cache_dma_alloc(int module_id, unsigned int size);
int ak_cache_dma_free(void **cache);
int *ak_cb_dma_alloc(int module_id, unsigned int size);
int ak_cb_dma_free(void **cache);
void *ak_cb_thread_create(thread_func func, void *arg);
int ak_cb_thread_join(ak_pthread_t *id);
int ak_cb_thread_delete(void *ptr);
void ak_cb_flush_dcache(void);

extern void *ak_mem_dma_alloc_cache_(int module_id, unsigned int size,
				     const char *func_name, long time);
extern int ak_mem_dma_get_share_fd(void *vaddr, int *share_fd);
extern void osal_cb_flush_dcache(void);

/* Mutex is recursive (PTHREAD_MUTEX_RECURSIVE == 1); locked at creation when lock_on_init != 0. */
void *ak_cb_mutex_init(int lock_on_init)
{
	ak_mutexattr_t attr;
	void *mux;

	mux = ak_mem_alloc_(3, 0x18, __func__, ak_get_os_timestamp());
	if (mux != NULL) {
		ak_thread_mutexattr_init(&attr);
		ak_thread_mutexattr_settype(&attr, 1);
		ak_thread_mutex_init((ak_mutex_t *)mux, &attr);
		if (lock_on_init != 0)
			ak_thread_mutex_lock((ak_mutex_t *)mux);
	}
	return mux;
}

/*
 * Callback: destroys the mutex, then frees it through ak_mem_free. The
 * destroy result is discarded; the free result is returned (0 for NULL).
 */
int ak_cb_mutex_destroy(ak_mutex_t *mutex)
{
	if (mutex == NULL)
		return 0;

	ak_thread_mutex_destroy(mutex);
	return ak_mem_free(mutex);
}

/*
 * Callback: locks the mutex if it is non-NULL. Stock computes ~ret >> 31,
 * which is 1 when the lock call returns a non-negative value, 0 otherwise.
 */
unsigned int ak_cb_mutex_lock(ak_mutex_t *mutex)
{
	unsigned int ret;

	if (mutex == NULL)
		return 0;

	ret = ak_thread_mutex_lock(mutex);
	return ~ret >> 31;
}

/*
 * Callback: unlocks the mutex if it is non-NULL. Stock computes ~ret >> 31,
 * which is 1 when the unlock call returns a non-negative value, 0 otherwise.
 */
unsigned int ak_cb_mutex_unlock(ak_mutex_t *mutex)
{
	unsigned int ret;

	if (mutex == NULL)
		return 0;

	ret = ak_thread_mutex_unlock(mutex);
	return ~ret >> 31;
}

void *ak_cb_sem_init(unsigned int value)
{
	void *sem;

	sem = ak_mem_alloc_(3, 0x10, __func__, ak_get_os_timestamp());
	if (sem != NULL)
		ak_thread_sem_init((ak_sem_t *)sem, value);
	return sem;
}

/*
 * Callback: destroys the semaphore, then frees it through ak_mem_free. The
 * destroy result is discarded; the free result is returned (0 for NULL).
 */
int ak_cb_sem_destroy(ak_sem_t *sem)
{
	if (sem == NULL)
		return 0;

	ak_thread_sem_destroy(sem);
	return ak_mem_free(sem);
}

/*
 * Callback: waits on the semaphore. timeout_ms == 0 calls trywait,
 * 0xffffffff calls an unbounded wait, and any other value calls
 * ak_thread_sem_timedwait with sec = ms / 1000 and nsec = (ms % 1000) * 1000000.
 * The timespec is built from the 32-bit vendor values and converted to the
 * native struct timespec at the call. Stock passes this relative value where the
 * SDK declares an absolute time; kept as is. Returns 1 when the call returns a
 * non-negative value, 0 otherwise. A NULL semaphore returns 0.
 */
unsigned int ak_cb_sem_wait(ak_sem_t *sem, unsigned int timeout_ms)
{
	uint32_t sec;
	uint32_t nsec;
	struct timespec ts;
	unsigned int ret;

	if (sem == NULL)
		return 0;

	if (timeout_ms == 0) {
		ret = ak_thread_sem_trywait(sem);
		return ~ret >> 31;
	}
	if (timeout_ms == 0xffffffff) {
		ret = ak_thread_sem_wait(sem);
		return ~ret >> 31;
	}

	sec = timeout_ms / 1000;
	nsec = (timeout_ms - sec * 1000) * 1000000;
	ts.tv_sec = sec;
	ts.tv_nsec = nsec;
	ret = ak_thread_sem_timedwait(sem, &ts);
	return ~ret >> 31;
}

/* Callback: posts the semaphore if it is non-NULL. Returns 1 when posted, 0 for NULL. */
int ak_cb_sem_post(ak_sem_t *sem)
{
	if (sem == NULL)
		return 0;

	ak_thread_sem_post(sem);
	return 1;
}

void ak_cb_release_frame_buf(void)
{
}

void ak_cb_module_clock(void)
{
}

void ak_cb_module_reset(void)
{
}

void ak_cb_irq_wait(void)
{
}

int ak_cb_atomic_increment(int *value)
{
	/* Tail-passes the result of __sync_add_and_fetch_4 in r0. */
	return __sync_add_and_fetch(value, 1);
}

int ak_cb_atomic_decrement(int *value)
{
	/* Tail-passes the result of __sync_sub_and_fetch_4 in r0. */
	return __sync_sub_and_fetch(value, 1);
}

/*
 * Event layout: mutex at +0x00, condition variable at +0x18, flag at +0x48.
 * arg1 is stored unchanged at +0x48; ak_cb_event_set() writes 1 there.
 */
void *ak_cb_event_create(int arg1)
{
	void *ev;

	ev = ak_mem_alloc_(3, 0x50, __func__, ak_get_os_timestamp());
	if (ev != NULL) {
		ak_thread_mutex_init((ak_mutex_t *)ev, NULL);
		ak_thread_cond_init((ak_cond_t *)((unsigned char *)ev + 0x18));
		*(int *)((unsigned char *)ev + 0x48) = arg1;
	}
	return ev;
}

/*
 * Stock returns 0 for a NULL event; otherwise the result of the final
 * ak_mem_free() tail call (r0 carries it through).
 */
int ak_cb_event_delete(void *ev)
{
	if (ev == NULL)
		return 0;
	ak_thread_cond_destroy((ak_cond_t *)((unsigned char *)ev + 0x18));
	ak_thread_mutex_destroy((ak_mutex_t *)ev);
	return ak_mem_free(ev);
}

/*
 * Callback: waits until the event is set, then clears it.
 * Event layout: +0x00 mutex, +0x18 condition variable, +0x48 set flag.
 * A timeout of 0xffffffff waits forever. Returns 1 when the event was
 * consumed, 0 for a NULL event or when the wait call fails.
 */
int ak_cb_event_wait(void *event, unsigned int timeout_ms)
{
	ak_mutex_t *mutex = (ak_mutex_t *)event;
	ak_cond_t *cond;
	int *flag;

	if (event == NULL)
		return 0;

	ak_thread_mutex_lock(mutex);
	cond = (ak_cond_t *)((char *)event + 0x18);
	flag = (int *)((char *)event + 0x48);

	if (timeout_ms == 0xffffffff) {
		while (*flag == 0) {
			if (ak_thread_cond_wait(cond, mutex) != 0) {
				ak_thread_mutex_unlock(mutex);
				return 0;
			}
		}
	} else {
		struct timespec ts;

		/*
		 * Vendor bug: the relative timeout is passed where an absolute
		 * time is expected.
		 */
		ts.tv_sec = timeout_ms / 1000;
		ts.tv_nsec = (timeout_ms % 1000) * 1000000;
		while (*flag == 0) {
			if (ak_thread_cond_timedwait(cond, mutex, &ts) != 0) {
				ak_thread_mutex_unlock(mutex);
				return 0;
			}
		}
	}

	*flag = 0;
	ak_thread_mutex_unlock(mutex);
	return 1;
}

/* Event layout: mutex at +0x00, condition variable at +0x18, flag at +0x48. */
bool ak_cb_event_set(void *ev)
{
	int ret;

	ak_thread_mutex_lock((ak_mutex_t *)ev);
	*(int *)((unsigned char *)ev + 0x48) = 1;
	ret = ak_thread_cond_signal((ak_cond_t *)((unsigned char *)ev + 0x18));
	ak_thread_mutex_unlock((ak_mutex_t *)ev);
	return ret == 0;
}

/*
 * Allocates a cached DMA buffer and returns its 0x10-byte descriptor:
 * +0x00 virtual address, +0x04 physical address, +0x08 size, +0x0c share fd.
 */
void *ak_cache_dma_alloc(int module_id, unsigned int size)
{
	char *buf;

	buf = ak_mem_alloc(MODULE_ID_COMMON, 0x10);
	/* Vendor bug: the descriptor allocation is not checked for NULL. */
	*(unsigned int *)(buf + 0x08) = size;
	*(void **)buf = ak_mem_dma_alloc_cache_(module_id, size, __FUNCTION__,
						ak_get_os_timestamp());

	/*
	 * The later error paths free only the descriptor, so a DMA buffer
	 * that was already allocated is leaked (vendor bug).
	 */
	if (ak_mem_dma_vaddr2paddr(*(void **)buf,
				   (unsigned long *)(buf + 0x04)) != 0) {
		ak_print(MODULE_ID_COMMON, LOG_LEVEL_ERROR,
			 "[%s:%d] dma physical address failed\n",
			 __func__, 0x136);
		ak_mem_free(buf);
		return NULL;
	}

	if (*(void **)buf == NULL) {
		ak_print(MODULE_ID_COMMON, LOG_LEVEL_ERROR,
			 "[%s:%d] alloc dma for %lu failed\n",
			 __func__, 0x13f, (unsigned long)size);
		ak_mem_free(buf);
		return NULL;
	}

	if (ak_mem_dma_get_share_fd(*(void **)buf, (int *)(buf + 0x0c)) != 0) {
		ak_print(MODULE_ID_COMMON, LOG_LEVEL_ERROR,
			 "[%s:%d] get dma buf fd failed\n",
			 __func__, 0x146);
		ak_mem_free(buf);
		return NULL;
	}

	return buf;
}

int ak_cache_dma_free(void **cache)
{
	if (cache == NULL)
		return 0;
	ak_mem_dma_free(*cache);
	ak_mem_free(cache);
	return 1;
}

/*
 * Callback: allocates a 16-byte control block, then a DMA buffer of size bytes.
 * The block holds [0] the DMA virtual address, [1] the physical address and
 * [2] the requested size. If the physical lookup fails, or the virtual address
 * is 0, it logs, frees the control block and returns NULL. As in stock, the DMA
 * buffer is not freed on these failure paths.
 */
int *ak_cb_dma_alloc(int module_id, unsigned int size)
{
	int *blk;
	void *vaddr;
	int ret;

	blk = ak_mem_alloc_(3, 16, __FUNCTION__, ak_get_os_timestamp());
	blk[2] = size;
	vaddr = ak_mem_dma_alloc_(module_id, size, __FUNCTION__, ak_get_os_timestamp());
	blk[0] = (int)vaddr;
	ret = ak_mem_dma_vaddr2paddr(vaddr, (unsigned long *)(blk + 1));
	if (ret != 0) {
		ak_print(3, 1, "[%s:%d] dma physical address failed\n", __func__, 0x167);
		ak_mem_free(blk);
		return NULL;
	}
	if (blk[0] == 0) {
		ak_print(3, 1, "[%s:%d] alloc dma for %lu failed\n", __func__, 0x170,
			 (unsigned long)size);
		ak_mem_free(blk);
		return NULL;
	}
	return blk;
}

int ak_cb_dma_free(void **cache)
{
	if (cache == NULL)
		return 0;
	ak_mem_dma_free(*cache);
	ak_mem_free(cache);
	return 1;
}

/*
 * Callback: allocates a 4-byte handle block with ak_mem_alloc_ and creates a
 * thread into it with a 0x19000-byte stack and priority -1. The handle is
 * returned even when the create fails (stock does not free it). Logs success
 * at level 3 and failure at level 1, both on module 3.
 */
void *ak_cb_thread_create(thread_func func, void *arg)
{
	void *handle;
	int ret;

	handle = ak_mem_alloc_(3, 4, __FUNCTION__, ak_get_os_timestamp());
	ret = ak_thread_create(handle, func, arg, 0x19000, -1);
	if (ret == 0)
		ak_print(3, 3, "Callback create thread success\n");
	else
		ak_print(3, 1, "Callback create thread failed!\n");
	return handle;
}

int ak_cb_thread_join(ak_pthread_t *id)
{
	return ak_thread_join(*id);
}

int ak_cb_thread_delete(void *ptr)
{
	/* r0 is not modified: the caller's argument is passed straight to ak_mem_free. */
	return ak_mem_free(ptr);
}

void ak_cb_flush_dcache(void)
{
	osal_cb_flush_dcache();
}

