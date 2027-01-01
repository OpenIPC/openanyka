// SPDX-License-Identifier: MIT
/*
 * The interface of Anyka's AK3918AV130 libraries, as programs built for the
 * SDK expect it: the declarations of the SDK's ak_mem.h without its comments.
 */
#ifndef _AK_MEM_H_
#define _AK_MEM_H_

#include "ak_common.h"

#define LEFT_ALIGN(a,b)  ((a/b)*b)
#define RIGHT_ALIGN(a,b) ((a+b-1)/b*b)

typedef struct _s_used_mem_info {
    int module_id;
    char func[20];
    long int time;
    unsigned int size;
    void *addr;
    struct _s_used_mem_info *next;
}s_used_mem_info;

const char* ak_mem_get_version(void);

void * ak_mem_alloc_(int module_id, unsigned int size, \
    const char *func_name, long time);
#define ak_mem_alloc(module_id, size) \
    ak_mem_alloc_(module_id, size, __FUNCTION__, ak_get_os_timestamp())

int ak_mem_free(void *ptr);

int ak_mem_pool_init_(int *p_pool_id, int module_id, unsigned int nmemb, \
    unsigned int size, const char *func_name, long time);
#define ak_mem_pool_init(p_pool_id, module_id, nmemb, size) \
    ak_mem_pool_init_(p_pool_id, module_id, nmemb, size, __FUNCTION__,\
    ak_get_os_timestamp())

int ak_mem_pool_destroy(int mem_pool_id);

int ak_mem_pool_alloc(void **p_mem_blk, int mem_pool_id);

int ak_mem_pool_free(void *ptr, int mem_pool_id);

int ak_mem_rb_init_(int *p_rb_id, int module_id, unsigned int size, \
    const char *func_name, long time);
#define ak_mem_rb_init(p_rb_id, module_id, size) \
    ak_mem_rb_init_(p_rb_id, module_id, size, __FUNCTION__, \
    ak_get_os_timestamp())

int ak_mem_rb_destroy(int rb_id);

int ak_mem_rb_reset(int rb_id);

int ak_mem_rb_write(int rb_id, unsigned char *from, int write_len);

int ak_mem_rb_read_request(int rb_id, int *readptr_id);

int ak_mem_rb_read_cancel(int rb_id, int readptr_id);

int ak_mem_rb_read(int rb_id, int readptr_id, unsigned char *to, \
    int read_len, int *result);

int ak_mem_rb_get_data_size(int rb_id, int *size);

void * ak_mem_dma_alloc_(int module_id, unsigned int size, \
    const char *func_name, long time);
#define ak_mem_dma_alloc(module_id, size) \
    ak_mem_dma_alloc_(module_id, size, __FUNCTION__, ak_get_os_timestamp())

int ak_mem_dma_free(void *ptr);

int ak_mem_dma_vaddr2paddr(void *ptr, unsigned long *paddr);

int ak_mem_dma_get_used(int module_id, unsigned long *p_total_used);

int ak_mem_get_used_total(int module_id, unsigned long *p_total_used);

int ak_mem_get_used_detail(int module_id, s_used_mem_info **p_mem_used);

int ak_mem_release_used_detail(s_used_mem_info *p_mem_used);

int ak_mem_dma_pool_create(enum module_id mid, unsigned int size);

int ak_mem_dma_pool_activate(void );

int ak_mem_dma_pool_exit(void);

int ak_mem_dma_pool_get_used_mem(enum module_id mid, unsigned long *total);

int ak_mem_dma_pool_get_free_mem(enum module_id mid, unsigned long *total);

int ak_mem_dma_pool_set_threshold(enum module_id mid, unsigned long threshold);

int ak_mem_dma_pool_create_reserved_obj(enum module_id mid, \
    unsigned long size, unsigned long alloc_threshold);

int ak_mem_dma_get_reserved_size(unsigned long *size);

int ak_mem_get_total_size(unsigned long *size);
#endif
