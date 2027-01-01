// SPDX-License-Identifier: MIT
/* libplat_mem/ak_mem.c: reconstructed from the machine code of Anyka's AK3918AV130
 * libplat_mem, which is published without its source.
 */
#include "ak_thread.h"
#include "ak_log.h"
#include "ak_common.h"
#include "ak_mem.h"
#include <stddef.h>
#include "list.h"
#include <string.h>
#include <stdlib.h>
#include <stdint.h>

int switch_mod_id(enum module_id mid);
int ak_mem_get_total_size(unsigned long *size);
int ak_mem_dma_get_reserved_size(unsigned long *size);
int ak_mem_dma_pool_set_threshold(enum module_id mid, unsigned long threshold);
int ak_mem_dma_pool_create(enum module_id mid, unsigned int size);
int dma_pool_get_used_pool_mem(unsigned char *pool);
int ak_mem_dma_pool_get_used_mem(enum module_id mid, unsigned long *total);
int dma_pool_get_free_pool_mem(unsigned char *pool);
int ak_mem_dma_pool_get_free_mem(enum module_id mid, unsigned long *total);
int dma_pool_vaddr2paddr(void *vaddr, unsigned long *paddr);
int dma_pool_vaddr2kaddr(void *vaddr, unsigned long *kaddr);
int rb_get_oldest_readptr(int rb_id);
int rb_get_left_space(unsigned int rb_id, int *left);
void *alloc_mem(unsigned int module_id, unsigned int size, const char *func_name, long time);
int recovery_mem_pool(unsigned char *pool, unsigned char *used);
int free_mem(void *ptr);
int adjust_free_mem_pool_list(unsigned char *pool);
int release_mem_pool_entry(void *pool, unsigned int addr);
int dma_pool_free_obj(unsigned int addr);
int get_available_pool_entry(unsigned char *pool, unsigned int size, void **entry, int reserve, unsigned int threshold);
int ak_mem_dma_pool_create_reserved_obj(enum module_id mid, unsigned long size, unsigned long alloc_threshold);
void *dma_pool_alloc_obj(int idx, unsigned int size);
int ion_add_extra_addr(void *vaddr, unsigned long paddr);
void *ion_alloc(int module_id, unsigned int size, const char *func_name, long time);
int ion_mem_sync_begin(void);
int ion_mem_sync_end(uint32_t address, uint32_t length, int fd);
void *ion_alloc_cache(int module_id, unsigned int size, const char *func_name, long time);
int ion_free_extra_addr(void *vaddr);
int ion_free(void *vaddr);
int ak_mem_dma_pool_exit(void);
int ak_mem_init(unsigned int mode, int dma_trace);
int ak_mem_exit(void);
void *ak_mem_alloc_(int module_id, unsigned int size, const char *func_name, long time);
int ak_mem_free(void *ptr);
int ak_mem_pool_init_(int *p_pool_id, int module_id, unsigned int nmemb, unsigned int size, const char *func_name, long time);
int ak_mem_pool_destroy(int mem_pool_id);
int ak_mem_pool_alloc(void **p_mem_blk, int mem_pool_id);
int ak_mem_pool_free(void *ptr, int mem_pool_id);
int ak_mem_rb_init_(int *p_rb_id, int module_id, unsigned int size, const char *func_name, long time);
int ak_mem_rb_destroy(int rb_id);
int ak_mem_rb_reset(int rb_id);
int ak_mem_rb_write(int rb_id, unsigned char *from, int write_len);
int ak_mem_rb_read_request(int rb_id, int *readptr_id);
int ak_mem_rb_read_cancel(int rb_id, int readptr_id);
int ak_mem_rb_read(int rb_id, int readptr_id, unsigned char *to, int read_len, int *result);
int ak_mem_rb_get_data_size(int rb_id, int *size);
int ak_mem_dma_add_extra_addr(void *vaddr, unsigned long paddr);
int ak_mem_dma_dec_extra_addr(void *vaddr);
void *ak_mem_dma_alloc_(int module_id, unsigned int size, const char *func_name, long time);
void *ak_mem_dma_alloc_cache_(int module_id, unsigned int size, const char *func_name, long time);
int ak_mem_sync_begin(void);
int ak_mem_sync_end(uint32_t address, uint32_t length, int fd);
int ak_mem_dma_free(void *ptr);
int ak_mem_dma_vaddr2kaddr(void *vaddr, unsigned long *kaddr);
int ak_mem_dma_vaddr2paddr(void *ptr, unsigned long *paddr);
int ak_mem_dma_get_share_fd(void *vaddr, int *fd);
int ak_mem_dma_pool_activate(void);
int ak_mem_dma_get_used(int module_id, unsigned long *p_total_used);
int ak_mem_get_used_total(int module_id, unsigned long *p_total_used);
int ak_mem_get_used_detail(int module_id, s_used_mem_info **p_mem_used);
int ak_mem_release_used_detail(s_used_mem_info *p_mem_used);
const char *ak_mem_get_version(void);

extern unsigned long osal_mem_get_total_size(void);
extern unsigned long osal_dma_get_reserved_size(void);
extern int switch_mod_id(enum module_id mid);
static unsigned char sys_dma_pool[504];
static int dma_pool_activated;
extern int dma_pool_get_used_pool_mem(unsigned char *pool);
extern int dma_pool_get_free_pool_mem(unsigned char *pool);
extern unsigned char mem_rb_info[5888];
extern int rb_get_oldest_readptr(int rb_id);
extern void *osal_mem_malloc(size_t size);
extern int mem_trace_flag;
extern int mem_used_total;
extern ak_mutex_t mem_trace_mux;
extern void *mem_trace_list[2];
extern void *alloc_mem(unsigned int module_id, unsigned int size,
		       const char *func_name, long time);
extern int free_mem(void *ptr);
extern int recovery_mem_pool(unsigned char *pool, unsigned char *used);
extern int adjust_free_mem_pool_list(unsigned char *pool);
extern int release_mem_pool_entry(void *pool, unsigned int addr);
static unsigned char sys_dma_pool[];
extern int get_available_pool_entry(unsigned char *pool, unsigned int size,
				    void **entry, int reserved,
				    unsigned int threshold);
extern int get_available_pool_entry(unsigned char *pool, unsigned int size,
				    void **entry, int reserve,
				    unsigned int threshold);
extern ak_mutex_t mem_dma_mux;
extern void *mem_dma_list[2];
extern void *dma_pool_alloc_obj(int idx, unsigned int size);
extern void *osal_dma_mem_alloc(uint32_t length, uint32_t *physical);
extern uint32_t osal_dma_mem_get_kaddr(void *vaddr);
extern int osal_dma_mem_get_share_fd(void *vaddr);
extern int dma_mem_trace_flag;
extern unsigned long dma_mem_used_total;
extern int osal_dma_mem_sync_begin(void);
extern int osal_dma_mem_sync_end(uint32_t address, uint32_t length, int fd);
extern void *osal_dma_mem_alloc_cache(uint32_t length, uint32_t *physical);
extern int dma_pool_free_obj(unsigned int addr);
extern void osal_dma_mem_free(void *vaddr);
extern int ion_free(void *vaddr);
static int dma_pool_share_fd;
static unsigned long dma_pool_start_vaddr;
static unsigned long dma_pool_start_kaddr;
static unsigned long dma_pool_start_paddr;
static unsigned long sys_dma_total_size;
extern int osal_mem_init(void);
extern ak_mutex_t mem_pool_mux;
extern ak_mutex_t mem_rb_mux;
extern unsigned char mem_pool[320];
extern int osal_mem_exit(void);
extern unsigned char mem_rb_info[];
extern int rb_get_left_space(unsigned int rb_id, int *left);
extern int ion_add_extra_addr(void *vaddr, unsigned long paddr);
extern int ion_free_extra_addr(void *vaddr);
extern void *ion_alloc(int module_id, unsigned int size, const char *func_name,
		       long time);
extern void *ion_alloc_cache(int module_id, unsigned int size,
			     const char *func_name, long time);
extern int dma_pool_vaddr2kaddr(void *vaddr, unsigned long *kaddr);
extern int dma_pool_vaddr2paddr(void *vaddr, unsigned long *paddr);
extern int ak_mem_dma_get_share_fd(void *vaddr, int *share_fd);
extern int ak_mem_dma_vaddr2kaddr(void *vaddr, unsigned long *kaddr);
static const char mem_version[];

/* SDK ak_mem.o .rodata+0x1ec (20 bytes). */
static const char mem_version[20] = "libplat_mem V2.0.01";
/* SDK ak_mem.o .data. */
static int dma_pool_share_fd = -1;
/* Exported, in .bss in stock: the initializers keep them out of common. */
int mem_trace_flag = 0;
int mem_used_total = 0;
int dma_mem_trace_flag = 0;
unsigned long dma_mem_used_total = 0;
/*
 * SDK ak_mem.o .bss. Keep dma_pool_start_paddr and sys_dma_total_size last:
 * ion_free() with an unknown address reads the 24 bytes in front of
 * mem_dma_list as a node, and in both .so files these two are its size and its
 * trace record. sys_dma_pool holds 7 pools of 0x48 bytes.
 */
static unsigned char sys_dma_pool[504] __attribute__((aligned(4)));
static int dma_pool_activated;
static unsigned long dma_pool_start_vaddr;
static unsigned long dma_pool_start_kaddr;
static unsigned long dma_pool_start_paddr;
static unsigned long sys_dma_total_size;
/* Exported common symbols in stock. */
unsigned char mem_rb_info[5888] __attribute__((aligned(4)));
/* 64 entries of 0x5c bytes */
unsigned char mem_pool[320] __attribute__((aligned(4)));
/* 8 entries of 0x28 bytes */
ak_mutex_t mem_trace_mux;
ak_mutex_t mem_dma_mux;
ak_mutex_t mem_pool_mux;
ak_mutex_t mem_rb_mux;
void *mem_trace_list[2];
/* list head: next, prev */
void *mem_dma_list[2];

/* Maps a module id to its DMA pool index (0..6), or -1 if it has none. */
int switch_mod_id(enum module_id mid)
{
	switch (mid) {
	case MODULE_ID_VI:
		return 0;
	case MODULE_ID_VENC:
		return 1;
	case MODULE_ID_VDEC:
		return 2;
	case MODULE_ID_VO:
		return 3;
	case MODULE_ID_APP:
	case MODULE_ID_OSD:
		return 5;
	case MODULE_ID_AKV_CNN:
		return 6;
	default:
		ak_print(0, 6, "[%s:%d] Do not support  module[%d] dma pool!\n",
			 __func__, 0x75, mid);
		return -1;
	}
}

int ak_mem_get_total_size(unsigned long *size)
{
	*size = osal_mem_get_total_size();
	return 0;
}

int ak_mem_dma_get_reserved_size(unsigned long *size)
{
	*size = osal_dma_get_reserved_size();
	return 0;
}

/* 7 pools of 0x48 bytes */
int ak_mem_dma_pool_set_threshold(enum module_id mid, unsigned long threshold)
{
	int idx = switch_mod_id(mid);
	unsigned char *pool;

	if (idx < 0) {
		ak_print(0, 1, "[%s:%d] the module id[%d] is not support DMA pool!\n",
			 __func__, 0xfe, mid);
		return -1;
	}
	pool = sys_dma_pool + idx * 0x48;
	/* Pool +0x2c is the pool length, +0x30 the threshold. */
	if (threshold <= *(unsigned long *)(pool + 0x2c)) {
		*(unsigned long *)(pool + 0x30) = threshold;
		return 0;
	}
	ak_print(0, 1, "[%s:%d] Pool[%d] is length is less then threshold!\n",
		 __func__, 0x105, idx);
	return -1;
}

/* 7 pools of 0x48 bytes */
int ak_mem_dma_pool_create(enum module_id mid, unsigned int size)
{
	unsigned long reserved;
	int idx;

	if ((unsigned int)mid - 1 > 0xfe) {
		ak_print(0, 1, "[%s:%d] module is[%d] is invalid!\n",
			 __func__, 0x15c, mid);
		return -1;
	}
	if (dma_pool_activated == 1) {
		ak_print(0, 1,
			 "[%s:%d] The dma pool should be create before activated!\n",
			 __func__, 0x164);
		return -1;
	}
	reserved = osal_dma_get_reserved_size();
	if (reserved < size) {
		ak_print(0, 1,
			 "the required dma pool size[%u] is out of the reserved dma size[%lu]!\n",
			 size, reserved);
		return -1;
	}
	idx = switch_mod_id(mid);
	if (idx == -1)
		return -1;
	/* Pool +0x2c is the pool length, rounded up to 32 bytes. */
	*(unsigned long *)(sys_dma_pool + idx * 0x48 + 0x2c) =
		(size + 31) & ~31U;
	return 0;
}

/*
 * Pool entry (0x48 bytes, see sys_dma_pool): +0x04 pool id, +0x08 mutex,
 * +0x38 free list head, +0x40 used list head.
 * Used node: its list link (next, prev) sits at node + 0x1c, so the node
 * base is link - 0x1c. Fields: +0x00 node itself, +0x04 size,
 * +0x08 paddr, +0x0c vaddr, +0x10 kaddr, +0x14 enable (char),
 * +0x15 reserved (byte), +0x18 field printed as "thre".
 */
int dma_pool_get_used_pool_mem(unsigned char *pool)
{
	unsigned char *head = pool + 0x40;
	unsigned char *link;
	int total = 0;

	ak_thread_mutex_lock((ak_mutex_t *)(pool + 8));
	link = *(unsigned char **)head;
	while (link != head) {
		unsigned char *node = link - 0x1c;

		total += *(int *)(node + 0x04);
		ak_print(0, 4,
			 "Pool[%d]:Used entry entry=[0x%lX], paddr=[0x%lX], vaddr=[0x%lX],kaddr[0x%lX], size=[0x%lx],enable[%d],reserved[%d],thre[%lx]\n",
			 *(int *)(pool + 0x04), (unsigned long)node,
			 (unsigned long)*(int *)(node + 0x08),
			 (unsigned long)*(int *)(node + 0x0c),
			 (unsigned long)*(int *)(node + 0x10),
			 (unsigned long)*(int *)(node + 0x04),
			 (char)*(int *)(node + 0x14),
			 *(unsigned char *)(node + 0x15),
			 (unsigned long)*(int *)(node + 0x18));
		link = *(unsigned char **)link;
	}
	ak_thread_mutex_unlock((ak_mutex_t *)(pool + 8));
	ak_print(0, 4, "Pool[%d]: total used dma memory [0x%lx]\n",
		 *(int *)(pool + 0x04), (unsigned long)total);
	return total;
}

/* 7 pools of 0x48 bytes */
int ak_mem_dma_pool_get_used_mem(enum module_id mid, unsigned long *total)
{
	int idx;
	int state;

	if (total == NULL)
		return -1;
	idx = switch_mod_id(mid);
	if (idx < 0) {
		ak_print(0, 1, "[%s:%d] the module id[%d] is not support DMA pool!\n",
			 __func__, 0x11f, mid);
		return -1;
	}
	state = *(int *)(sys_dma_pool + idx * 0x48);
	*total = 0;
	if (state != 1)
		return -1;
	*total = dma_pool_get_used_pool_mem(sys_dma_pool + idx * 0x48);
	return 0;
}

/*
 * Pool entry (0x48 bytes): +0x04 pool id, +0x08 mutex, +0x38 free list head.
 * Free node: its list link (next, prev) sits at node + 0x0c, so the node
 * base is link - 0x0c. Fields: +0x00 length, +0x04 start offset,
 * +0x08 end offset.
 */
int dma_pool_get_free_pool_mem(unsigned char *pool)
{
	unsigned char *head = pool + 0x38;
	unsigned char *link;
	int total = 0;

	ak_thread_mutex_lock((ak_mutex_t *)(pool + 8));
	link = *(unsigned char **)head;
	while (link != head) {
		unsigned char *node = link - 0x0c;
		int length = *(int *)(node + 0x00);

		total += length;
		ak_print(0, 4,
			 "Pool[%d]:Free node node=[0x%lX], start_offset:[0x%lx], end_offset:[0x%lx], length=[0x%lx]\n",
			 *(int *)(pool + 0x04), (unsigned long)node,
			 (unsigned long)*(int *)(node + 0x04),
			 (unsigned long)*(int *)(node + 0x08),
			 (unsigned long)length);
		link = *(unsigned char **)link;
	}
	ak_thread_mutex_unlock((ak_mutex_t *)(pool + 8));
	ak_print(0, 4, "Pool[%d]:total free dma memory [0x%lx]\n",
		 *(int *)(pool + 0x04), (unsigned long)total);
	return total;
}

/* 7 pools of 0x48 bytes */
int ak_mem_dma_pool_get_free_mem(enum module_id mid, unsigned long *total)
{
	int idx;
	int state;

	if (total == NULL)
		return -1;
	idx = switch_mod_id(mid);
	if (idx < 0) {
		ak_print(0, 1, "[%s:%d] the module id[%d] is not support DMA pool!\n",
			 __func__, 0x140, mid);
		return -1;
	}
	state = *(int *)(sys_dma_pool + idx * 0x48);
	*total = 0;
	if (state != 1)
		return -1;
	*total = dma_pool_get_free_pool_mem(sys_dma_pool + idx * 0x48);
	return 0;
}

/* 7 pools of 0x48 bytes */
/*
 * Pool entry: +0x00 state, +0x08 mutex, +0x24 base vaddr, +0x2c length,
 * +0x40 used list head. Used node: list link at node + 0x1c, +0x08 paddr,
 * +0x0c vaddr.
 */
int dma_pool_vaddr2paddr(void *vaddr, unsigned long *paddr)
{
	unsigned int addr = (unsigned int)vaddr;
	unsigned char *pool;
	unsigned char *head;
	unsigned char *link;
	unsigned char *next;
	unsigned char *node;
	unsigned int base;
	unsigned int size;
	int i;

	for (i = 0; i < 7; i++) {
		pool = sys_dma_pool + i * 0x48;

		ak_thread_mutex_lock((ak_mutex_t *)(pool + 8));
		size = *(unsigned int *)(pool + 0x2c);
		if (size != 0 && *(int *)pool == 1) {
			base = *(unsigned int *)(pool + 0x24);
			if (base <= addr && addr < base + size) {
				head = pool + 0x40;
				link = *(unsigned char **)head;
				next = *(unsigned char **)link;
				while (link != head) {
					node = (unsigned char *)((unsigned long)link - 0x1c);
					if (node != NULL &&
					    addr == *(unsigned int *)(node + 0x0c)) {
						*paddr = *(unsigned long *)(node + 0x08);
						ak_thread_mutex_unlock((ak_mutex_t *)(pool + 8));
						return 0;
					}
					link = next;
					next = *(unsigned char **)next;
				}
			}
		}
		ak_thread_mutex_unlock((ak_mutex_t *)(pool + 8));
	}

	return -1;
}

/*
 * Pool entry: +0x00 state, +0x08 mutex, +0x24 start vaddr, +0x2c size,
 * +0x40 used list head.
 * Used node: list link at node + 0x1c, +0x0c vaddr, +0x10 kaddr.
 */
int dma_pool_vaddr2kaddr(void *vaddr, unsigned long *kaddr)
{
	unsigned int addr = (unsigned int)vaddr;
	unsigned char *entry;
	unsigned char *node;
	struct list_head *head;
	struct list_head *link;
	struct list_head *next;
	unsigned int base;
	unsigned int size;
	int i;

	for (i = 0; i < 7; i++) {
		entry = sys_dma_pool + i * 0x48;

		ak_thread_mutex_lock((ak_mutex_t *)(entry + 8));
		size = *(unsigned int *)(entry + 0x2c);
		if (size != 0 && *(int *)entry == 1) {
			base = *(unsigned int *)(entry + 0x24);
			if (base <= addr && addr < base + size) {
				head = (struct list_head *)(entry + 0x40);
				for (link = head->next, next = link->next;
				     link != head;
				     link = next, next = next->next) {
					node = (unsigned char *)((unsigned long)link - 0x1c);
					if (node != NULL &&
					    addr == *(unsigned int *)(node + 0x0c)) {
						*kaddr = *(unsigned long *)(node + 0x10);
						ak_thread_mutex_unlock((ak_mutex_t *)(entry + 8));
						return 0;
					}
				}
			}
		}
		ak_thread_mutex_unlock((ak_mutex_t *)(entry + 8));
	}

	return -1;
}

int rb_get_oldest_readptr(int rb_id)
{
	unsigned char *entry = mem_rb_info + rb_id * 0x5c;
	int oldest = -1;
	int readptr;
	int i;

	/* Entry +0x0c is compared against the read offsets; entry +0x08 == 1
	 * returns it directly. */
	if (*(int *)(entry + 0x08) == 1)
		return *(int *)(entry + 0x0c);

	/* Lowest active read offset above +0x0c. */
	for (i = 0; i < 6; i++) {
		if (*(int *)(entry + 0x14 + i * 8) == 0)
			continue;
		readptr = *(int *)(entry + 0x18 + i * 8);
		if (readptr > *(int *)(entry + 0x0c) &&
		    (oldest == -1 || readptr < oldest))
			oldest = readptr;
	}
	if (oldest != -1)
		return oldest;

	/* None above: lowest active read offset below +0x0c. */
	for (i = 0; i < 6; i++) {
		if (*(int *)(entry + 0x14 + i * 8) == 0)
			continue;
		readptr = *(int *)(entry + 0x18 + i * 8);
		if (readptr < *(int *)(entry + 0x0c) &&
		    (oldest == -1 || readptr < oldest))
			oldest = readptr;
	}
	if (oldest != -1)
		return oldest;

	return *(int *)(entry + 0x0c);
}

/* 64 entries of 0x5c bytes */
/*
 * Ring-buffer entry: +0x00 used, +0x04 size, +0x08 flag (when 1 no space is
 * left, presumably "full"), +0x0c write position.
 */
int rb_get_left_space(unsigned int rb_id, int *left)
{
	unsigned char *entry;
	int readptr;
	int writeptr;

	if (rb_id > 0x3f) {
		ak_print(0, 1,
			 "Get ring buffer left space failed, rb_id(%d) invalid!\n",
			 rb_id);
		return 0x101;
	}
	entry = mem_rb_info + rb_id * 0x5c;
	if (*(int *)entry == 0) {
		ak_print(0, 1,
			 "Get ring buffer left space failed, rb_id(%d) not used!\n",
			 rb_id);
		return 0x101;
	}
	if (*(int *)(entry + 0x08) == 1) {
		*left = 0;
		return 0;
	}
	readptr = rb_get_oldest_readptr(rb_id);
	writeptr = *(int *)(entry + 0x0c);
	if (readptr == writeptr)
		*left = *(int *)(entry + 0x04);
	else if (readptr > writeptr)
		*left = readptr - writeptr;
	else
		*left = readptr + *(int *)(entry + 0x04) - writeptr;
	return 0;
}

/* list head: next, prev */
/*
 * With tracing on, a 0x30 byte header precedes the user data: +0x04 module id,
 * +0x08 function name, +0x1c time, +0x20 size, +0x24 user address,
 * +0x28 list link (next, prev).
 */
void *alloc_mem(unsigned int module_id, unsigned int size, const char *func_name,
		long time)
{
	unsigned char *node;
	void **link;
	void **old_prev;

	if (module_id > 0xff) {
		ak_print(0, 1,
			 "Get memory used detail, but module_id(%d) invalid!\n",
			 module_id);
		return NULL;
	}
	if (size == 0) {
		ak_print(0, 1, "Memory alloc 0 byte!\n");
		return NULL;
	}
	node = osal_mem_malloc(mem_trace_flag == 1 ? size + 0x30 : size);
	if (node == NULL) {
		ak_print(0, 1, "ak_mem_alloc failed! size = %d\n", size);
		return NULL;
	}
	/*
	 * The header is added above only when the flag is 1 but used here for
	 * any non-zero value; ak_mem_init() accepts only 0 and 1.
	 */
	if (mem_trace_flag == 0)
		return node;

	memset(node, 0, 0x30);
	*(void **)(node + 0x24) = node + 0x30;
	memcpy(node + 0x08, func_name, 0x13);
	*(unsigned int *)(node + 0x20) = size;
	*(long *)(node + 0x1c) = time;
	*(unsigned int *)(node + 0x04) = module_id;

	link = (void **)(node + 0x28);
	ak_thread_mutex_lock(&mem_trace_mux);
	old_prev = mem_trace_list[1];
	link[0] = mem_trace_list;
	mem_trace_list[1] = link;
	link[1] = old_prev;
	old_prev[0] = link;
	mem_used_total += size;
	ak_thread_mutex_unlock(&mem_trace_mux);
	return *(void **)(node + 0x24);
}

/*
 * Return a used DMA node's range to the pool's free list.
 * Pool: +0x20 base physical address, +0x38 free list head (next, prev).
 * Used node: +0x04 size, +0x08 physical address.
 * Free node, 0x14 bytes: +0x00 size, +0x04 start offset, +0x08 end offset,
 * +0x0c list link (next, prev).
 */
int recovery_mem_pool(unsigned char *pool, unsigned char *used)
{
	void **head;
	void **link;
	void **next;
	unsigned char *node;
	unsigned int start;
	unsigned int size;
	void **old_prev;

	if (used == NULL)
		return -1;

	head = (void **)(pool + 0x38);
	start = *(unsigned int *)(used + 0x08) -
		*(unsigned int *)(pool + 0x20);

	for (link = (void **)head[0], next = (void **)link[0]; link != head;
	     link = next, next = (void **)next[0]) {
		node = (unsigned char *)((unsigned long)link - 0x0c);
		if (node == NULL)
			continue;
		size = *(unsigned int *)(used + 0x04);
		if (start + size == *(unsigned int *)(node + 0x04)) {
			*(unsigned int *)(node + 0x04) = start;
			*(unsigned int *)(node + 0x00) += size;
			return 0;
		}
		if (start == *(unsigned int *)(node + 0x08)) {
			*(unsigned int *)(node + 0x08) = start + size;
			*(unsigned int *)(node + 0x00) += size;
			return 0;
		}
	}

	/* No adjacent free range: append a new node to the free list. */
	node = alloc_mem(0, 0x14, __FUNCTION__, ak_get_os_timestamp());
	if (node == NULL) {
		ak_print(0, 1,
			 "[%s:%d] Can't alloc memory for free node, dma memory in free entry will be lost!\n",
			 __func__, 0x2fb);
		return -1;
	}
	size = *(unsigned int *)(used + 0x04);
	*(unsigned int *)(node + 0x08) = start + size;
	*(unsigned int *)(node + 0x04) = start;
	*(unsigned int *)(node + 0x00) = size;

	link = (void **)(node + 0x0c);
	old_prev = (void **)head[1];
	head[1] = link;
	link[1] = old_prev;
	link[0] = head;
	old_prev[0] = link;
	return 0;
}

/* list head: next, prev */
/*
 * With tracing on, ptr follows a 0x30-byte header. Header: +0x20 size,
 * +0x28 list link.
 */
int free_mem(void *ptr)
{
	struct list_head *head;
	struct list_head *link;
	unsigned char *node;

	if (mem_trace_flag == 0) {
		free(ptr);
		return 0;
	}

	ak_thread_mutex_lock(&mem_trace_mux);
	head = (struct list_head *)mem_trace_list;
	for (link = head->next; link != head; link = link->next) {
		node = (unsigned char *)link - 0x28;
		if ((unsigned char *)ptr - 0x30 != node)
			continue;
		mem_used_total -= *(int *)(node + 0x20);
		list_del(link);
		free(node);
		ak_thread_mutex_unlock(&mem_trace_mux);
		return 0;
	}
	ak_thread_mutex_unlock(&mem_trace_mux);
	ak_print(0, 1, "Memory free failed, not a valid blk! ptr = %p\n", ptr);
	return 0x101;
}

/*
 * Coalesce adjacent ranges on a DMA pool's free list.
 * Pool: +0x38 free list head (next, prev).
 * Free node: +0x00 size, +0x04 start offset, +0x08 end offset,
 * +0x0c list link (next, prev).
 */
int adjust_free_mem_pool_list(unsigned char *pool)
{
	void **head;
	void **link;
	void **next;
	void **other_link;
	void **other_next;
	void **prev;
	void **succ;
	unsigned char *node;
	unsigned char *other;
	unsigned int start;
	unsigned int size;

	if (pool == NULL) {
		ak_print(0, 1, "[%s:%d] the pool is NULL!\n", __func__, 0x260);
		return -1;
	}

	head = (void **)(pool + 0x38);
	for (link = (void **)head[0], next = (void **)link[0]; link != head;
	     link = next, next = (void **)next[0]) {
		node = (unsigned char *)((unsigned long)link - 0x0c);
		if (node == NULL)
			continue;

		for (other_link = (void **)head[0],
		     other_next = (void **)other_link[0];
		     other_link != head;
		     other_link = other_next,
		     other_next = (void **)other_next[0]) {
			other = (unsigned char *)((unsigned long)other_link - 0x0c);
			if (other == NULL || node == other)
				continue;

			start = *(unsigned int *)(node + 0x04);
			size = *(unsigned int *)(node + 0x00);
			if (start + size == *(unsigned int *)(other + 0x04))
				*(unsigned int *)(other + 0x04) = start;
			else if (start == *(unsigned int *)(other + 0x08))
				*(unsigned int *)(other + 0x08) = start + size;
			else
				continue;
			*(unsigned int *)(other + 0x00) += size;

			/* node was merged into other: unlink and free it. */
			succ = (void **)link[0];
			prev = (void **)link[1];
			succ[1] = prev;
			prev[0] = succ;
			link[0] = link;
			link[1] = link;
			free_mem(node);
			break;
		}
	}
	return 0;
}

/*
 * Pool: +0x40 used list head.
 * Used node: +0x0c vaddr, +0x14 enable (byte), +0x15 reserved (byte),
 * +0x1c list link.
 */
int release_mem_pool_entry(void *pool, unsigned int addr)
{
	struct list_head *head;
	struct list_head *link;
	struct list_head *next;
	unsigned char *node;

	head = (struct list_head *)((unsigned char *)pool + 0x40);
	for (link = head->next, next = link->next; link != head;
	     link = next, next = next->next) {
		node = (unsigned char *)((unsigned long)link - 0x1c);
		if (node == NULL || *(unsigned int *)(node + 0x0c) != addr)
			continue;

		/* A reserved entry stays on the list and is only marked idle. */
		if (node[0x15] != 0) {
			node[0x14] = 0;
			return 0;
		}
		list_del_init(link);
		recovery_mem_pool(pool, node);
		adjust_free_mem_pool_list(pool);
		free_mem(node);
		return 0;
	}

	ak_print(0, 1, "[%s:%d] Can't find vaddr[%p] entry in the mem pool!\n",
		 __func__, 0x329, (void *)addr);
	return -1;
}

int dma_pool_free_obj(unsigned int addr)
{
	unsigned char *entry;
	unsigned int base;
	unsigned int size;
	int ret;
	int i;

	for (i = 0; i < 7; i++) {
		entry = sys_dma_pool + i * 0x48;

		ak_thread_mutex_lock((ak_mutex_t *)(entry + 8));
		size = *(unsigned int *)(entry + 0x2c);
		if (size != 0 && *(int *)entry == 1) {
			base = *(unsigned int *)(entry + 0x24);
			if (base <= addr && addr < base + size) {
				ret = release_mem_pool_entry(entry, addr);
				ak_thread_mutex_unlock((ak_mutex_t *)(entry + 8));
				return ret;
			}
		}
		ak_thread_mutex_unlock((ak_mutex_t *)(entry + 8));
	}

	return -1;
}

/*
 * Pool: +0x20 base physical address, +0x24 base virtual address,
 * +0x28 base kernel address, +0x34 set to 1 once a reserved entry exists,
 * +0x38 free list head, +0x40 used list head.
 * Used node, 0x24 bytes: +0x04 size, +0x08 paddr, +0x0c vaddr, +0x10 kaddr,
 * +0x14 enable (byte), +0x15 reserved (byte), +0x18 threshold,
 * +0x1c list link.
 * Free node: +0x00 size, +0x04 start offset, +0x0c list link.
 */
int get_available_pool_entry(unsigned char *pool, unsigned int size,
			     void **entry, int reserve,
			     unsigned int threshold)
{
	struct list_head *head;
	struct list_head *link;
	struct list_head *next;
	unsigned char *node;
	unsigned char *used;
	unsigned char *best;
	unsigned int length;
	unsigned int start;

	/* An ordinary request first tries to reuse an idle reserved entry. */
	if (reserve == 0 && *(int *)(pool + 0x34) == 1) {
		head = (struct list_head *)(pool + 0x40);
		best = NULL;
		for (link = head->next, next = link->next; link != head;
		     link = next, next = next->next) {
			used = (unsigned char *)((unsigned long)link - 0x1c);
			if (used == NULL || used[0x14] != 0 || used[0x15] == 0)
				continue;
			length = *(unsigned int *)(used + 0x04);
			if (length == size) {
				used[0x14] = 1;
				*entry = used;
				return 0;
			}
			/* Only the first larger entry is considered. */
			if (best == NULL && length > size)
				best = size >= *(unsigned int *)(used + 0x18) ?
					used : NULL;
		}
		if (best != NULL) {
			best[0x14] = 1;
			*entry = best;
			return 0;
		}
	}

	node = alloc_mem(0, 0x24, __FUNCTION__, ak_get_os_timestamp());
	if (node == NULL) {
		ak_print(0, 1, "[%s:%d] Alloc entry failed!", __func__, 0x37d);
		return -1;
	}

	head = (struct list_head *)(pool + 0x38);
	for (link = head->next, next = link->next; link != head;
	     link = next, next = next->next) {
		unsigned char *range = (unsigned char *)((unsigned long)link - 0x0c);

		if (range == NULL)
			continue;
		length = *(unsigned int *)(range + 0x00);
		if (size > length)
			continue;

		start = *(unsigned int *)(range + 0x04);
		*(unsigned int *)(node + 0x04) = size;
		*(unsigned int *)(node + 0x08) =
			*(unsigned int *)(pool + 0x20) + start;
		*(unsigned int *)(node + 0x0c) =
			*(unsigned int *)(pool + 0x24) + start;
		*(unsigned int *)(node + 0x10) =
			*(unsigned int *)(pool + 0x28) + start;
		if (reserve == 1) {
			node[0x14] = 0;
			*(unsigned int *)(node + 0x18) = threshold;
			node[0x15] = 1;
		} else {
			node[0x15] = 0;
			*(unsigned int *)(node + 0x18) = 0;
			node[0x14] = 1;
		}
		list_add_tail((struct list_head *)(node + 0x1c),
			      (struct list_head *)(pool + 0x40));

		*(unsigned int *)(range + 0x00) = length - size;
		*(unsigned int *)(range + 0x04) = start + size;
		if (length - size == 0) {
			list_del_init(link);
			free_mem(range);
		}
		*entry = node;
		return 0;
	}

	/* Vendor bug: node is leaked on this path. */
	ak_print(0, 1,
		 "[%s:%d] No enough space in the pool for [%u] requirement!\n",
		 __func__, 0x3b3, size);
	return -1;
}

/* 7 pools of 0x48 bytes */
/*
 * Pool: +0x00 state, +0x08 mutex, +0x2c length, +0x34 set once a reserved
 * object has been created.
 */
int ak_mem_dma_pool_create_reserved_obj(enum module_id mid, unsigned long size,
					unsigned long alloc_threshold)
{
	unsigned long reserved;
	unsigned long length;
	unsigned char *pool;
	void *node;
	int idx;

	idx = switch_mod_id(mid);
	if (idx < 0) {
		ak_print(0, 1, "[%s:%d] the module id[%d] is not support DMA pool!\n",
			 __func__, 0xa3, mid);
		return -1;
	}
	reserved = osal_dma_get_reserved_size();
	size = (size + 31) & ~31UL;
	alloc_threshold = (alloc_threshold + 31) & ~31UL;
	if (size > reserved) {
		ak_print(0, 1,
			 "size[%lu] is out of the reserved dma size[%lu]!\n",
			 size, reserved);
		return -1;
	}
	if (size < alloc_threshold) {
		ak_print(0, 4,
			 "[%s:%d] the reserved obj size[%lu] should large then alloc threshold[%lu]\n",
			 __func__, 0xb9, size, alloc_threshold);
		return -1;
	}
	pool = sys_dma_pool + idx * 0x48;
	length = *(unsigned long *)(pool + 0x2c);
	if (size > length || alloc_threshold > length) {
		ak_print(0, 1,
			 "[%s:%d] Pool[%d] is length[%lu] is less then alloc size[%lu]or alloc threshold[%lu]!\n",
			 __func__, 0xc4, idx, length, size, alloc_threshold);
		return -1;
	}
	if (dma_pool_activated != 1) {
		ak_print(0, 1,
			 "[%s:%d] dma pool is not activate, should be activate first!\n",
			 __func__, 0xcb);
		return -1;
	}
	if (*(int *)pool != 1) {
		ak_print(0, 1, "[%s:%d] the dma pool [%d] is not initial!\n",
			 __func__, 0xd3, idx);
		return -1;
	}

	node = NULL;
	ak_thread_mutex_lock((ak_mutex_t *)(pool + 8));
	if (get_available_pool_entry(pool, size, &node, 1, alloc_threshold) != 0) {
		ak_thread_mutex_unlock((ak_mutex_t *)(pool + 8));
		dma_pool_get_used_pool_mem(pool);
		dma_pool_get_free_pool_mem(pool);
		return -1;
	}
	*(int *)(pool + 0x34) = 1;
	ak_thread_mutex_unlock((ak_mutex_t *)(pool + 8));
	return 0;
}

/* 7 pools of 0x48 bytes */
/*
 * Pool: +0x00 state, +0x08 mutex.
 * Used node: +0x0c vaddr, which is the value returned.
 */
void *dma_pool_alloc_obj(int idx, unsigned int size)
{
	unsigned char *pool;
	void *entry;

	if ((unsigned int)idx > 6) {
		ak_print(0, 1, "[%s:%d] the dma pool id [%d] is incorrect!\n",
			 __func__, 0x3fa, idx);
		return NULL;
	}
	pool = sys_dma_pool + idx * 0x48;
	if (*(int *)pool != 1) {
		ak_print(0, 1, "[%s:%d] the dma pool [%d] is not initial!\n",
			 __func__, 0x401, idx);
		return NULL;
	}

	entry = NULL;
	ak_thread_mutex_lock((ak_mutex_t *)(pool + 8));
	if (get_available_pool_entry(pool, (size + 31) / 32 * 32, &entry, 0,
				     0) != 0) {
		ak_thread_mutex_unlock((ak_mutex_t *)(pool + 8));
		/* Both calls are made for their log output only. */
		dma_pool_get_used_pool_mem(pool);
		dma_pool_get_free_pool_mem(pool);
		return NULL;
	}
	ak_thread_mutex_unlock((ak_mutex_t *)(pool + 8));
	return *(void **)((unsigned char *)entry + 0x0c);
}

/* list head: next, prev */
/*
 * Extra-address node, 0x20 bytes, linked into mem_dma_list through its
 * link at node + 0x18 (next) and node + 0x1c (prev). Field +0x00 holds the
 * first argument and +0x0c the second; the lookups in
 * ak_mem_dma_vaddr2paddr read +0x00 as the key and +0x0c as the result.
 */
int ion_add_extra_addr(void *vaddr, unsigned long paddr)
{
	unsigned char *node;
	unsigned char *link;
	void **head;
	void **old_prev;

	if (paddr == 0 || vaddr == NULL) {
		ak_print(0, 1, "Invalid parameter .\n");
		return 0x101;
	}
	node = osal_mem_malloc(0x20);
	if (node == NULL) {
		ak_print(0, 1, "Alloc DMA memory, not enough system memory!\n");
		return 0x102;
	}
	memset(node, 0, 0x20);
	*(void **)(node + 0x00) = vaddr;
	*(unsigned long *)(node + 0x0c) = paddr;

	link = node + 0x18;
	ak_thread_mutex_lock(&mem_dma_mux);
	head = mem_dma_list;
	old_prev = head[1];
	*(void **)(node + 0x18) = head;		/* node->next = head */
	head[1] = link;				/* head->prev = &node->next */
	*(void **)(node + 0x1c) = old_prev;	/* node->prev = old prev */
	old_prev[0] = link;			/* old prev->next = &node->next */
	ak_thread_mutex_unlock(&mem_dma_mux);
	return 0;
}

/*
 * Pool: +0x2c length, +0x30 smallest request size served from the pool.
 * DMA node, 0x20 bytes: +0x00 vaddr, +0x04 kaddr, +0x08 share fd, +0x0c paddr,
 * +0x10 size, +0x14 trace record, +0x18 list link (next, prev).
 * Trace record, 0x1c bytes: +0x00 module id, +0x04 function name (20 bytes),
 * +0x18 time.
 *
 * Vendor bugs, kept: the two error paths after a successful
 * osal_dma_mem_alloc() free the node but not the DMA buffer, and the node is
 * not cleared, so +0x14 stays uninitialised while tracing is off.
 */
void *ion_alloc(int module_id, unsigned int size, const char *func_name,
		long time)
{
	unsigned char *pool;
	unsigned char *node;
	unsigned char *info;
	void **link;
	void **old_prev;
	int idx;

	if ((unsigned int)module_id > 0xff) {
		ak_print(0, 1, "Alloc DMA memory, but module_id(%d) invalid!\n",
			 module_id);
		return NULL;
	}

	idx = switch_mod_id(module_id);
	if (idx != -1) {
		pool = sys_dma_pool + idx * 0x48;
		if (*(unsigned int *)(pool + 0x2c) != 0 &&
		    *(unsigned int *)(pool + 0x30) <= size)
			return dma_pool_alloc_obj(idx, size);
	}

	node = osal_mem_malloc(0x20);
	if (node == NULL) {
		ak_print(0, 1, "Alloc DMA memory, not enough system memory!\n");
		return NULL;
	}
	*(void **)(node + 0x00) =
		osal_dma_mem_alloc(size, (uint32_t *)(node + 0x0c));
	if (*(void **)(node + 0x00) == NULL) {
		ak_print(0, 1,
			 "Alloc DMA memory, not enough system memory size:%lu!\n",
			 (unsigned long)size);
		free(node);
		return NULL;
	}
	*(uint32_t *)(node + 0x04) =
		osal_dma_mem_get_kaddr(*(void **)(node + 0x00));
	if (*(uint32_t *)(node + 0x04) == 0) {
		ak_print(0, 1, "Alloc DMA memory, no kernel virtual address!\n");
		free(node);
		return NULL;
	}
	*(int *)(node + 0x08) =
		osal_dma_mem_get_share_fd(*(void **)(node + 0x00));
	if (*(int *)(node + 0x08) < 0) {
		ak_print(0, 1, "Get share fd fail, no kernel virtual address!\n");
		free(node);
		return NULL;
	}
	*(unsigned int *)(node + 0x10) = size;

	if (dma_mem_trace_flag == 1) {
		info = calloc(1, 0x1c);
		*(void **)(node + 0x14) = info;
		if (info == NULL) {
			/* Not fatal: the buffer is still linked and returned. */
			ak_print(0, 1,
				 "Alloc DMA memory, not enough system memory for dma trace!\n");
		} else {
			strncpy((char *)info + 0x04, func_name, 0x13);
			if (strlen(func_name) > 0x13)
				info[0x17] = '\0';
			*(int *)(info + 0x00) = module_id;
			*(long *)(info + 0x18) = time;
		}
	}

	link = (void **)(node + 0x18);
	ak_thread_mutex_lock(&mem_dma_mux);
	old_prev = mem_dma_list[1];
	mem_dma_list[1] = link;
	link[0] = mem_dma_list;
	link[1] = old_prev;
	old_prev[0] = link;
	dma_mem_used_total += size;
	ak_thread_mutex_unlock(&mem_dma_mux);
	return *(void **)(node + 0x00);
}

/* Tail call through a pointer: the callee's r0 is the return value. */
int ion_mem_sync_begin(void)
{
	return osal_dma_mem_sync_begin();
}

/* Tail call: the wrapper sets up no arguments, so the caller's r0-r2 pass
 * straight through to osal_dma_mem_sync_end(). The callee's r0 is returned. */
int ion_mem_sync_end(uint32_t address, uint32_t length, int fd)
{
	return osal_dma_mem_sync_end(address, length, fd);
}

/*
 * Pool: +0x2c length, +0x30 threshold.
 * DMA node, 0x20 bytes: +0x00 vaddr, +0x04 kaddr, +0x08 share fd, +0x0c paddr,
 * +0x10 size, +0x14 trace record, +0x18 list link (next, prev).
 * Trace record, 0x1c bytes: +0x00 module id, +0x04 function name (20 bytes),
 * +0x18 time.
 *
 * The node is not cleared, so +0x14 stays uninitialised when tracing is off.
 */
void *ion_alloc_cache(int module_id, unsigned int size, const char *func_name,
		      long time)
{
	unsigned char *pool;
	unsigned char *node;
	unsigned char *trace;
	void **link;
	void **old_prev;
	void *vaddr;
	uint32_t kaddr;
	int share_fd;
	int idx;

	if ((unsigned int)module_id > 0xff) {
		ak_print(0, 1, "Alloc DMA memory, but module_id(%d) invalid!\n",
			 module_id);
		return NULL;
	}

	/* Requests of at least the threshold come from the module's pool. */
	idx = switch_mod_id(module_id);
	if (idx != -1) {
		pool = sys_dma_pool + idx * 0x48;
		if (*(unsigned long *)(pool + 0x2c) != 0 &&
		    *(unsigned long *)(pool + 0x30) <= size)
			return dma_pool_alloc_obj(idx, size);
	}

	node = osal_mem_malloc(0x20);
	if (node == NULL) {
		ak_print(0, 1, "Alloc DMA memory, not enough system memory!\n");
		return NULL;
	}

	vaddr = osal_dma_mem_alloc_cache(size, (uint32_t *)(node + 0x0c));
	*(void **)(node + 0x00) = vaddr;
	if (vaddr == NULL) {
		ak_print(0, 1,
			 "Alloc DMA memory, not enough system memory size:%lu!\n",
			 (unsigned long)size);
		free(node);
		return NULL;
	}

	/* Vendor bug: the next two error paths do not release the DMA memory. */
	kaddr = osal_dma_mem_get_kaddr(vaddr);
	*(uint32_t *)(node + 0x04) = kaddr;
	if (kaddr == 0) {
		ak_print(0, 1, "Alloc DMA memory, no kernel virtual address!\n");
		free(node);
		return NULL;
	}

	share_fd = osal_dma_mem_get_share_fd(*(void **)(node + 0x00));
	*(int *)(node + 0x08) = share_fd;
	if (share_fd < 0) {
		ak_print(0, 1, "Get share fd fail, no kernel virtual address!\n");
		free(node);
		return NULL;
	}

	*(unsigned int *)(node + 0x10) = size;
	if (dma_mem_trace_flag == 1) {
		trace = calloc(1, 0x1c);
		*(void **)(node + 0x14) = trace;
		if (trace == NULL) {
			/* Not fatal: the block is still linked and returned. */
			ak_print(0, 1,
				 "Alloc DMA memory, not enough system memory for dma trace!\n");
		} else {
			strncpy((char *)trace + 0x04, func_name, 0x13);
			if (strlen(func_name) > 0x13)
				trace[0x17] = '\0';
			*(int *)(trace + 0x00) = module_id;
			*(long *)(trace + 0x18) = time;
		}
	}

	link = (void **)(node + 0x18);
	ak_thread_mutex_lock(&mem_dma_mux);
	old_prev = mem_dma_list[1];
	mem_dma_list[1] = link;
	link[0] = mem_dma_list;
	link[1] = old_prev;
	old_prev[0] = link;
	dma_mem_used_total += size;
	ak_thread_mutex_unlock(&mem_dma_mux);
	return *(void **)(node + 0x00);
}

/* list head: next, prev */
/* Extra-address node: +0x00 vaddr, list link at node + 0x18. */
int ion_free_extra_addr(void *vaddr)
{
	struct list_head *head;
	struct list_head *link;
	unsigned long node;

	if (vaddr == NULL) {
		ak_print(0, 1, "d ion_free, but vaddr NULL!\n");
		return 0x101;
	}

	ak_thread_mutex_lock(&mem_dma_mux);
	head = (struct list_head *)mem_dma_list;
	link = head->next;
	node = (unsigned long)link - 0x18;
	while (link != head) {
		if (vaddr == *(void **)node)
			break;
		link = *(struct list_head **)(node + 0x18);
		node = (unsigned long)link - 0x18;
	}
	/*
	 * Vendor bug: after an unsuccessful walk node is the list head minus
	 * 0x18, never 0. So this branch is unreachable in practice, and an
	 * unknown vaddr unlinks the list head itself and passes that bogus
	 * node to free().
	 */
	if (node == 0) {
		ak_print(0, 3, "ion_free, can't find memory blk, vaddr = %p\n",
			 vaddr);
		ak_thread_mutex_unlock(&mem_dma_mux);
		return 0x101;
	}
	list_del((struct list_head *)(node + 0x18));
	ak_thread_mutex_unlock(&mem_dma_mux);
	free((void *)node);
	return 0;
}

/*
 * DMA node: +0x00 vaddr, +0x10 size, +0x14 trace record, list link at
 * node + 0x18.
 */
int ion_free(void *vaddr)
{
	struct list_head *head;
	struct list_head *link;
	unsigned long node;

	if (vaddr == NULL) {
		ak_print(0, 1, "ion_free, but vaddr NULL!\n");
		return 0x101;
	}

	/* Zero means the address belonged to a DMA pool and was released. */
	if (dma_pool_free_obj((unsigned int)vaddr) == 0)
		return 0;

	ak_thread_mutex_lock(&mem_dma_mux);
	head = (struct list_head *)mem_dma_list;
	link = head->next;
	node = (unsigned long)link - 0x18;
	while (link != head) {
		if (vaddr == *(void **)node)
			break;
		link = *(struct list_head **)(node + 0x18);
		node = (unsigned long)link - 0x18;
	}
	/*
	 * Vendor bug: after an unsuccessful walk node is the list head minus
	 * 0x18, never 0. So this branch is unreachable in practice, and an
	 * unknown vaddr is released, the list head is unlinked and that bogus
	 * node is passed to free().
	 */
	if (node == 0) {
		ak_print(0, 3, "ion_free, can't find memory blk, vaddr = %p\n",
			 vaddr);
		ak_thread_mutex_unlock(&mem_dma_mux);
		return 0x101;
	}
	osal_dma_mem_free(vaddr);
	if (dma_mem_trace_flag == 1)
		free(*(void **)(node + 0x14));
	dma_mem_used_total -= *(unsigned long *)(node + 0x10);
	list_del((struct list_head *)(node + 0x18));
	ak_thread_mutex_unlock(&mem_dma_mux);
	free((void *)node);
	return 0;
}

/* 7 pools of 0x48 bytes */
/*
 * Pool: +0x00 state, +0x08 mutex, +0x38 free list head, +0x40 used list head.
 * A used node's list link is at node + 0x1c, a free node's at node + 0x0c.
 * The nodes are freed without being unlinked.
 */
int ak_mem_dma_pool_exit(void)
{
	unsigned char *pool;
	void **head;
	void **link;
	void **next;
	int i;

	for (i = 0; i < 7; i++) {
		pool = sys_dma_pool + i * 0x48;
		if (*(int *)pool != 1)
			continue;
		ak_thread_mutex_lock((ak_mutex_t *)(pool + 8));

		head = (void **)(pool + 0x40);
		for (link = (void **)head[0], next = (void **)link[0];
		     link != head;
		     link = next, next = (void **)next[0]) {
			unsigned char *node = (unsigned char *)((unsigned long)link - 0x1c);

			if (node != NULL)
				free_mem(node);
		}

		head = (void **)(pool + 0x38);
		for (link = (void **)head[0], next = (void **)link[0];
		     link != head;
		     link = next, next = (void **)next[0]) {
			unsigned char *node = (unsigned char *)((unsigned long)link - 0x0c);

			if (node != NULL)
				free_mem(node);
		}

		*(int *)pool = 0;
		ak_thread_mutex_unlock((ak_mutex_t *)(pool + 8));
	}

	ak_print(0, 4, "[%s:%d] DMA_POOL exit, free dma return [%x]!\n",
		 __func__, 0x24d, ion_free((void *)dma_pool_start_vaddr));
	dma_pool_start_vaddr = 0;
	dma_pool_start_kaddr = 0;
	dma_pool_start_paddr = 0;
	sys_dma_total_size = 0;
	dma_pool_activated = 0;
	dma_pool_share_fd = -1;
	return 0;
}

/* 7 pools of 0x48 bytes */
/* mode: 0 normal, 1 debug (memory tracing). */
int ak_mem_init(unsigned int mode, int dma_trace)
{
	unsigned char *entry;
	int i;

	if (mode > 1) {
		ak_print(0, 1,
			 "Memory manager module init failed, parameter(%d) error! 0 : normal mode, 1 : debug mode\n",
			 mode);
		return 0x101;
	}

	dma_mem_trace_flag = dma_trace;
	mem_trace_list[0] = mem_trace_list;
	mem_trace_list[1] = mem_trace_list;
	mem_trace_flag = mode;
	ak_thread_mutex_init(&mem_trace_mux, NULL);
	mem_dma_list[0] = mem_dma_list;
	mem_dma_list[1] = mem_dma_list;
	ak_thread_mutex_init(&mem_dma_mux, NULL);
	ak_thread_mutex_init(&mem_pool_mux, NULL);
	ak_thread_mutex_init(&mem_rb_mux, NULL);

	/* Memory pool entry: +0x08 mutex, +0x20 list head (next, prev). */
	for (i = 0; i < 8; i++) {
		entry = mem_pool + i * 0x28;
		ak_thread_mutex_init((ak_mutex_t *)(entry + 0x08), NULL);
		*(void **)(entry + 0x20) = entry + 0x20;
		*(void **)(entry + 0x24) = entry + 0x20;
	}

	/*
	 * Ring-buffer entry: +0x44 mutex, +0x00 used flag, +0x14 flag of
	 * read pointer slot 0, set here so that the slot is never handed out.
	 */
	for (i = 0; i < 64; i++) {
		entry = mem_rb_info + i * 0x5c;
		ak_thread_mutex_init((ak_mutex_t *)(entry + 0x44), NULL);
		*(int *)(entry + 0x00) = 0;
		*(int *)(entry + 0x14) = 1;
	}

	osal_mem_init();
	sys_dma_total_size = 0;
	dma_pool_start_vaddr = 0;

	/* DMA pool: +0x00 state, +0x04 pool id, +0x08 mutex. */
	for (i = 0; i < 7; i++) {
		entry = sys_dma_pool + i * 0x48;
		memset(entry, 0, 0x48);
		*(int *)(entry + 0x04) = i;
		*(int *)(entry + 0x00) = 0;
		ak_thread_mutex_init((ak_mutex_t *)(entry + 0x08), NULL);
	}

	return 0;
}

/* 7 pools of 0x48 bytes, mutex at +0x08 */
int ak_mem_exit(void)
{
	int i;

	ak_thread_mutex_destroy(&mem_trace_mux);
	ak_thread_mutex_destroy(&mem_dma_mux);
	ak_thread_mutex_destroy(&mem_pool_mux);
	ak_thread_mutex_destroy(&mem_rb_mux);
	for (i = 0; i < 8; i++)
		ak_thread_mutex_destroy((ak_mutex_t *)(mem_pool + i * 0x28 + 0x08));
	for (i = 0; i < 64; i++)
		ak_thread_mutex_destroy((ak_mutex_t *)(mem_rb_info + i * 0x5c + 0x44));
	for (i = 0; i < 7; i++)
		ak_thread_mutex_destroy((ak_mutex_t *)(sys_dma_pool + i * 0x48 + 0x08));
	/* Tail call: the callee's r0 is the return value. */
	return osal_mem_exit();
}

void *ak_mem_alloc_(int module_id, unsigned int size, const char *func_name,
		    long time)
{
	return alloc_mem(module_id, size, func_name, time);
}

int ak_mem_free(void *ptr)
{
	if (ptr == NULL)
		return AK_FAILED;
	return free_mem(ptr);
}

/* 8 pools of 0x28 bytes */
/*
 * Pool entry: +0x00 state, +0x04 block size, +0x08 mutex, +0x20 block list
 * head.
 * Block node, 0x28 bytes: +0x00 used flag, +0x04 data, +0x08 mutex,
 * +0x20 list link.
 */
int ak_mem_pool_init_(int *p_pool_id, int module_id, unsigned int nmemb,
		      unsigned int size, const char *func_name, long time)
{
	unsigned char *pool;
	unsigned char *node;
	unsigned int i;
	int j;

	if ((unsigned int)module_id > 0xff) {
		ak_print(0, 1,
			 "Get memory used detail, but module_id(%d) invalid!\n",
			 module_id);
		return 0x101;
	}
	if (p_pool_id == NULL) {
		ak_print(0, 1,
			 "Init memory pool, but pool_id output point is NULL!\n");
		return 0x100;
	}
	if (size == 0 || nmemb == 0) {
		ak_print(0, 3,
			 "ak_mem_pool_init, but nmemb = 0 or size = 0!\n");
		return 0x101;
	}
	if (nmemb > 0x10000) {
		ak_print(0, 3, "ak_mem_pool_init, nmemb > 65536!\n");
		return 0x101;
	}

	*p_pool_id = -1;
	ak_thread_mutex_lock(&mem_pool_mux);
	for (j = 0; j < 8; j++) {
		if (*(int *)(mem_pool + j * 0x28) == 0) {
			*p_pool_id = j;
			*(int *)(mem_pool + j * 0x28) = 1;
			break;
		}
	}
	if (*p_pool_id == -1) {
		ak_thread_mutex_unlock(&mem_pool_mux);
		return 0x11a;
	}

	/* Vendor hazard: up to 64K pointers are placed on the stack. */
	void *data[nmemb];

	for (i = 0; i < nmemb; i++) {
		data[i] = alloc_mem(0, size, __FUNCTION__,
				    ak_get_os_timestamp());
		if (data[i] == NULL) {
			for (j = 0; j < (int)i; j++) {
				if (data[j] != NULL)
					free_mem(data[j]);
			}
			*(int *)(mem_pool + *p_pool_id * 0x28) = 0;
			ak_thread_mutex_unlock(&mem_pool_mux);
			return 0x102;
		}
	}

	for (i = 0; i < nmemb; i++) {
		/* Vendor bug: the result is not checked. */
		node = osal_mem_malloc(0x28);
		*(void **)(node + 0x04) = data[i];
		*(int *)node = 0;
		ak_thread_mutex_init((ak_mutex_t *)(node + 8), NULL);
		pool = mem_pool + *p_pool_id * 0x28;
		list_add_tail((struct list_head *)(node + 0x20),
			      (struct list_head *)(pool + 0x20));
		*(unsigned int *)(pool + 0x04) = size;
	}
	ak_thread_mutex_unlock(&mem_pool_mux);
	return 0;
}

/* 8 entries of 0x28 bytes, mutex at +0x08 */
/*
 * Pool entry: +0x00 used, +0x08 mutex, +0x20 block list head (next, prev).
 * Block node, 0x28 bytes: +0x04 buffer, +0x08 mutex, +0x20 list link.
 */
int ak_mem_pool_destroy(int mem_pool_id)
{
	unsigned char *entry;
	unsigned char *node;
	void **head;
	void **link;
	void **next;
	void **prev;

	/* Vendor bug: negative ids are not rejected. */
	if (mem_pool_id > 7)
		return 0x101;
	entry = mem_pool + mem_pool_id * 0x28;
	if (*(int *)entry == 0)
		return 0x101;

	ak_thread_mutex_lock(&mem_pool_mux);
	ak_thread_mutex_lock((ak_mutex_t *)(entry + 0x08));

	head = (void **)(entry + 0x20);
	for (link = (void **)head[0], next = (void **)link[0]; link != head;
	     link = next, next = (void **)next[0]) {
		node = (unsigned char *)link - 0x20;
		prev = (void **)link[1];
		next[1] = prev;
		prev[0] = next;
		link[1] = (void *)0x00200200;
		link[0] = (void *)0x00100100;
		free_mem(*(void **)(node + 0x04));
		ak_thread_mutex_destroy((ak_mutex_t *)(node + 0x08));
		free(node);
	}

	ak_thread_mutex_unlock((ak_mutex_t *)(entry + 0x08));
	*(int *)entry = 0;
	ak_thread_mutex_unlock(&mem_pool_mux);
	return 0;
}

/* 8 pools of 0x28 bytes */
/*
 * Pool entry: +0x00 state, +0x04 block size, +0x08 mutex, +0x20 block list
 * head.
 * Block node: +0x00 used flag, +0x04 data, +0x08 mutex, +0x20 list link.
 */
int ak_mem_pool_alloc(void **p_mem_blk, int mem_pool_id)
{
	unsigned char *pool;
	unsigned char *node;
	struct list_head *head;
	struct list_head *link;
	unsigned int size;

	/* Vendor bug: signed test, so a negative id is not rejected. */
	if (mem_pool_id > 7)
		return 0x101;
	pool = mem_pool + mem_pool_id * 0x28;
	if (*(int *)pool != 1)
		return 0x101;
	if (p_mem_blk == NULL) {
		ak_print(0, 1, "p_mem_blk is NULL !\n");
		return 0x101;
	}

	ak_thread_mutex_lock((ak_mutex_t *)(pool + 8));
	head = (struct list_head *)(pool + 0x20);
	for (link = head->next; link != head; link = link->next) {
		node = (unsigned char *)link - 0x20;
		if (*(int *)node != 0)
			continue;
		ak_thread_mutex_lock((ak_mutex_t *)(node + 8));
		*(int *)node = 1;
		ak_thread_mutex_unlock((ak_mutex_t *)(node + 8));
		size = *(unsigned int *)(pool + 0x04);
		*p_mem_blk = *(void **)(node + 0x04);
		memset(*(void **)(node + 0x04), 0, size);
		ak_thread_mutex_unlock((ak_mutex_t *)(pool + 8));
		return 0;
	}
	ak_thread_mutex_unlock((ak_mutex_t *)(pool + 8));
	return 0x11a;
}

/* 8 pools of 0x28 bytes */
/*
 * Pool entry: +0x00 state, +0x08 mutex, +0x20 block list head.
 * Block node: +0x00 used flag, +0x04 data, +0x08 mutex, +0x20 list link.
 */
int ak_mem_pool_free(void *ptr, int mem_pool_id)
{
	unsigned char *pool;
	unsigned char *node;
	struct list_head *head;
	struct list_head *link;

	if (ptr == NULL)
		return 0x100;
	if ((unsigned int)mem_pool_id > 7 ||
	    *(int *)(mem_pool + mem_pool_id * 0x28) != 1) {
		ak_print(0, 1,
			 "Memory pool free blk failed! mem_pool_id(%d) invalid!\n",
			 mem_pool_id);
		return 0x101;
	}
	pool = mem_pool + mem_pool_id * 0x28;

	ak_thread_mutex_lock((ak_mutex_t *)(pool + 8));
	head = (struct list_head *)(pool + 0x20);
	for (link = head->next; link != head; link = link->next) {
		node = (unsigned char *)link - 0x20;
		if (ptr != *(void **)(node + 0x04))
			continue;
		if (*(int *)node == 0) {
			ak_print(0, 1,
				 "Memory pool blk is already free, ptr = %p\n",
				 ptr);
			ak_thread_mutex_unlock((ak_mutex_t *)(pool + 8));
			return 0x101;
		}
		ak_thread_mutex_lock((ak_mutex_t *)(node + 8));
		*(int *)node = 0;
		ak_thread_mutex_unlock((ak_mutex_t *)(node + 8));
		ak_thread_mutex_unlock((ak_mutex_t *)(pool + 8));
		return 0;
	}
	ak_thread_mutex_unlock((ak_mutex_t *)(pool + 8));
	return 0x101;
}

/* 64 entries of 0x5c bytes */
/*
 * Ring-buffer entry: +0x00 used, +0x04 size, +0x08 flag, +0x0c write
 * position, +0x10 buffer, then six 8-byte read-pointer slots: in-use flag at
 * +0x14 + 8 * n, position at +0x18 + 8 * n.
 */
int ak_mem_rb_init_(int *p_rb_id, int module_id, unsigned int size,
		    const char *func_name, long time)
{
	void *buf;
	int id;
	int i;

	if ((unsigned int)module_id > 0xff) {
		ak_print(0, 1,
			 "Get memory used detail, but module_id(%d) invalid!\n",
			 module_id);
		return 0x101;
	}
	if (p_rb_id == NULL) {
		ak_print(0, 1,
			 "Init ring buffer, but parameter error, rb_id ptr is NULL!\n");
		return 0x101;
	}
	*p_rb_id = -1;
	if (size == 0) {
		ak_print(0, 1,
			 "Init ring buffer, but parameter error, size = 0\n");
		return 0x101;
	}

	ak_thread_mutex_lock(&mem_rb_mux);
	for (id = 0; id < 64; id++) {
		if (*(int *)(mem_rb_info + id * 0x5c) != 1) {
			*p_rb_id = id;
			break;
		}
	}
	if (id == 64) {
		id = *p_rb_id;
		if (id == -1) {
			ak_thread_mutex_unlock(&mem_rb_mux);
			ak_print(0, 1,
				 "Init ring buffer, but no empty resource!\n");
			return 0x11a;
		}
	}

	buf = alloc_mem(module_id, size, func_name, time);
	*(void **)(mem_rb_info + id * 0x5c + 0x10) = buf;
	if (*(void **)(mem_rb_info + *p_rb_id * 0x5c + 0x10) == NULL) {
		/* Vendor behaviour: *p_rb_id keeps the slot number. */
		ak_thread_mutex_unlock(&mem_rb_mux);
		return 0x102;
	}

	*(int *)(mem_rb_info + *p_rb_id * 0x5c) = 1;
	*(unsigned int *)(mem_rb_info + *p_rb_id * 0x5c + 0x04) = size;
	*(int *)(mem_rb_info + *p_rb_id * 0x5c + 0x0c) = 0;
	for (i = 0; i < 6; i++) {
		*(int *)(mem_rb_info + *p_rb_id * 0x5c + (i + 2) * 8 + 4) = 0;
		*(int *)(mem_rb_info + *p_rb_id * 0x5c + (i + 2) * 8 + 8) = 0;
	}
	/* Read-pointer slot 0 starts out in use. */
	*(int *)(mem_rb_info + *p_rb_id * 0x5c + 0x14) = 1;
	ak_thread_mutex_unlock(&mem_rb_mux);
	return 0;
}

/* 64 entries of 0x5c bytes */
int ak_mem_rb_destroy(int rb_id)
{
	unsigned char *entry;
	void *buf;

	if ((unsigned int)rb_id > 0x3f) {
		ak_print(0, 1, "Destroy ring buffer, but rb_id(%d) is not valid!\n",
			 rb_id);
		return 0x101;
	}
	ak_thread_mutex_lock(&mem_rb_mux);
	entry = mem_rb_info + rb_id * 0x5c;
	if (*(int *)entry == 0) {
		ak_thread_mutex_unlock(&mem_rb_mux);
		ak_print(0, 1,
			 "Destroy ring buffer, but paramter error, ring buffer(%d) not used!\n",
			 rb_id);
		return 0x101;
	}
	buf = *(void **)(entry + 0x10);
	*(int *)entry = 0;
	if (buf != NULL)
		free_mem(buf);
	ak_thread_mutex_unlock(&mem_rb_mux);
	return 0;
}

int ak_mem_rb_reset(int rb_id)
{
	unsigned char *entry;
	ak_mutex_t *mutex;

	if ((unsigned int)rb_id >= 0x40)
		return 0x101;
	entry = mem_rb_info + rb_id * 0x5c;
	mutex = (ak_mutex_t *)(entry + 0x44);
	ak_thread_mutex_lock(mutex);
	*(int *)(entry + 0x0c) = 0;
	*(int *)(entry + 0x18) = 0;
	*(int *)(entry + 0x20) = 0;
	*(int *)(entry + 0x28) = 0;
	*(int *)(entry + 0x30) = 0;
	*(int *)(entry + 0x38) = 0;
	*(int *)(entry + 0x40) = 0;
	*(int *)(entry + 0x08) = 0;
	ak_thread_mutex_unlock(mutex);
	return 0;
}

/* 64 entries of 0x5c bytes */
/*
 * Ring-buffer entry: +0x04 size, +0x08 flag (1 when no space is left),
 * +0x0c write position, +0x10 buffer.
 */
int ak_mem_rb_write(int rb_id, unsigned char *from, int write_len)
{
	unsigned char *entry;
	int left = 0;
	int writeptr;
	int first;
	int ret;

	/* Also rejects an rb_id that is out of range or not in use. */
	ret = rb_get_left_space(rb_id, &left);
	if (ret != 0) {
		ak_print(0, 1, "Get ring buffer left space failed!\n");
		return ret;
	}
	if (left < write_len || write_len < 0) {
		ak_print(0, 3,
			 "Threre is no enough left space or write len smaller then zero!\n");
		return 0x11b;
	}

	entry = mem_rb_info + rb_id * 0x5c;
	if (left == write_len)
		*(int *)(entry + 0x08) = 1;

	writeptr = *(int *)(entry + 0x0c);
	if (writeptr + write_len > *(int *)(entry + 0x04)) {
		/* Wraps: fill up to the end, then continue from the start. */
		first = *(int *)(entry + 0x04) - writeptr;
		memcpy(*(unsigned char **)(entry + 0x10) + writeptr, from,
		       first);
		memcpy(*(unsigned char **)(entry + 0x10), from + first,
		       write_len - first);
		*(int *)(entry + 0x0c) = write_len - first;
		return 0;
	}
	memcpy(*(unsigned char **)(entry + 0x10) + writeptr, from, write_len);
	*(int *)(entry + 0x0c) = (*(int *)(entry + 0x0c) + write_len) %
				 *(int *)(entry + 0x04);
	return 0;
}

int ak_mem_rb_read_request(int rb_id, int *readptr_id)
{
	unsigned char *entry;
	int *slot;
	ak_mutex_t *mutex;
	int i;

	if ((unsigned int)rb_id > 0x3f) {
		ak_print(0, 1,
			 "Ring buffer read request, rb id error! rb_id = %d\n",
			 rb_id);
		return 0x101;
	}
	if (readptr_id == NULL) {
		ak_print(0, 1,
			 "Ring buffer read request, readptr_id is NULL!\n");
		return 0x100;
	}
	entry = mem_rb_info + rb_id * 0x5c;
	mutex = (ak_mutex_t *)(entry + 0x44);
	ak_thread_mutex_lock(mutex);
	for (i = 0; i < 6; i++) {
		slot = (int *)(entry + (i + 2) * 8);
		if (slot[1] == 0) {
			int readptr = rb_get_oldest_readptr(rb_id);

			slot[1] = 1;
			slot[2] = readptr;
			ak_thread_mutex_unlock(mutex);
			*readptr_id = i;
			return 0;
		}
	}
	ak_thread_mutex_unlock(mutex);
	return 0x11a;
}

int ak_mem_rb_read_cancel(int rb_id, int readptr_id)
{
	unsigned char *entry;
	int *slot;
	ak_mutex_t *mutex;

	if ((unsigned int)rb_id >= 0x40)
		return 0x101;
	entry = mem_rb_info + rb_id * 0x5c;
	if (*(int *)entry == 0 || (unsigned int)readptr_id >= 6)
		return 0x101;
	slot = (int *)(entry + (readptr_id + 2) * 8);
	if (slot[1] == 0)
		return 0x101;
	mutex = (ak_mutex_t *)(entry + 0x44);
	ak_thread_mutex_lock(mutex);
	slot[1] = 0;
	ak_thread_mutex_unlock(mutex);
	return 0;
}

/* 64 entries of 0x5c bytes */
/*
 * Ring-buffer entry: +0x00 used, +0x04 buffer size, +0x08 full flag (equal
 * read and write offsets then mean full, not empty), +0x0c write offset,
 * +0x10 buffer. The slot of read pointer n is at +0x10 + n * 8: slot +4 is its
 * in-use flag, slot +8 its read offset.
 *
 * The entry mutex (+0x44) is not taken here, as in the binary.
 */
int ak_mem_rb_read(int rb_id, int readptr_id, unsigned char *to,
		   int read_len, int *result)
{
	unsigned char *entry;
	unsigned char *buf;
	int *slot;
	int read_pos;
	int write_pos;
	int first;
	int rest;

	if ((unsigned int)rb_id > 0x3f)
		return 0x101;
	entry = mem_rb_info + rb_id * 0x5c;
	if (*(int *)entry == 0 || (unsigned int)readptr_id > 5)
		return 0x101;
	if (to == NULL || result == NULL || read_len < 0)
		return 0x101;
	slot = (int *)(entry + (readptr_id + 2) * 8);
	if (slot[1] == 0)
		return 0x101;

	read_pos = slot[2];
	write_pos = *(int *)(entry + 0x0c);
	if (read_pos == write_pos && *(int *)(entry + 0x08) != 1) {
		*result = 0;
		return 0;
	}

	buf = *(unsigned char **)(entry + 0x10);
	if (read_pos < write_pos) {
		first = write_pos - read_pos;
		if (read_len > first) {
			memcpy(to, buf + read_pos, first);
			slot[2] = write_pos;
			*result = first;
		} else {
			memcpy(to, buf + read_pos, read_len);
			slot[2] += read_len;
			*result = read_len;
		}
	} else {
		/* The data runs to the end of the buffer and wraps around. */
		first = *(int *)(entry + 0x04) - read_pos;
		if (read_len > first) {
			rest = read_len - first;
			if (rest >= write_pos)
				rest = write_pos;
			memcpy(to, buf + read_pos, first);
			memcpy(to + first, *(unsigned char **)(entry + 0x10),
			       rest);
			slot[2] = rest;
			*result = first + rest;
		} else {
			memcpy(to, buf + read_pos, read_len);
			slot[2] = (read_len + read_pos) %
				  *(int *)(entry + 0x04);
			*result = read_len;
		}
	}

	if (*result > 0 && *(int *)(entry + 0x08) == 1)
		*(int *)(entry + 0x08) = 0;
	return 0;
}

/* 64 entries of 0x5c bytes */
int ak_mem_rb_get_data_size(int rb_id, int *size)
{
	int left = 0;
	int ret;

	ret = rb_get_left_space(rb_id, &left);
	if (ret == 0)
		*size = *(int *)(mem_rb_info + rb_id * 0x5c + 0x04) - left;
	return ret;
}

/*
 * The whole function is one tail branch: r0 and r1 pass through unchanged and
 * the callee's r0 is the return value. No SDK header declares this symbol, so
 * the prototype is the callee's.
 */
int ak_mem_dma_add_extra_addr(void *vaddr, unsigned long paddr)
{
	return ion_add_extra_addr(vaddr, paddr);
}

/*
 * The whole function is one tail branch: r0 passes through unchanged and the
 * callee's r0 is the return value. No SDK header declares this symbol, so the
 * prototype is the callee's.
 */
int ak_mem_dma_dec_extra_addr(void *vaddr)
{
	return ion_free_extra_addr(vaddr);
}

void *ak_mem_dma_alloc_(int module_id, unsigned int size, const char *func_name,
			long time)
{
	return ion_alloc(module_id, size, func_name, time);
}

/*
 * The whole function is one tail branch: r0-r3 pass through unchanged and the
 * callee's r0 (the buffer address or NULL) is the return value.
 *
 * Uncertain: no SDK header declares this symbol. The prototype is that of its
 * public sibling ak_mem_dma_alloc_(); ion_alloc_cache() uses the four
 * registers the same way (id checked against 0xff, size, string copied into
 * the trace record, 32-bit word stored after it).
 */
void *ak_mem_dma_alloc_cache_(int module_id, unsigned int size,
			      const char *func_name, long time)
{
	return ion_alloc_cache(module_id, size, func_name, time);
}

/* Tail call through a pointer: the callee's r0 is the return value. */
int ak_mem_sync_begin(void)
{
	return osal_dma_mem_sync_begin();
}

/* Tail call: the wrapper sets up no arguments, so the caller's r0-r2 pass
 * straight through to osal_dma_mem_sync_end(). The callee's r0 is returned. */
int ak_mem_sync_end(uint32_t address, uint32_t length, int fd)
{
	return osal_dma_mem_sync_end(address, length, fd);
}

/*
 * The whole function is one tail branch: r0 passes through unchanged and the
 * callee's r0 is the return value.
 */
int ak_mem_dma_free(void *ptr)
{
	return ion_free(ptr);
}

/* list head: next, prev */
int ak_mem_dma_vaddr2kaddr(void *vaddr, unsigned long *kaddr)
{
	unsigned long node;
	void *link;

	if (kaddr == NULL || vaddr == NULL) {
		ak_print(0, 1, "Get dma memory physic address, but input parameter NULL!\n");
		return 0x100;
	}
	if (dma_pool_vaddr2kaddr(vaddr, kaddr) == 0)
		return 0;

	ak_thread_mutex_lock(&mem_dma_mux);
	link = mem_dma_list[0];
	node = (unsigned long)link - 0x18;
	while (link != (void *)mem_dma_list) {
		if (vaddr == *(void **)node) {
			/* Node +0x04 holds the kernel address. */
			*kaddr = *(unsigned long *)(node + 0x04);
			ak_thread_mutex_unlock(&mem_dma_mux);
			return 0;
		}
		link = *(void **)link;
		node = (unsigned long)link - 0x18;
	}
	ak_thread_mutex_unlock(&mem_dma_mux);
	/*
	 * Stock tests the node left over from the walk, which is the list head
	 * minus 0x18 once the walk finishes. That address is never 0, so this
	 * branch is unreachable in practice; kept as in the binary.
	 */
	if (node == 0) {
		ak_print(0, 1, "Get dma memroy kernel address, but virtual invalid!\n");
		return 0x101;
	}
	return 0;
}

/* list head: next, prev */
int ak_mem_dma_vaddr2paddr(void *ptr, unsigned long *paddr)
{
	unsigned long node;
	void *link;

	if (paddr == NULL || ptr == NULL) {
		ak_print(0, 1, "Get dma memory physic address, but input parameter NULL!\n");
		return 0x100;
	}
	if (dma_pool_vaddr2paddr(ptr, paddr) == 0)
		return 0;

	ak_thread_mutex_lock(&mem_dma_mux);
	link = mem_dma_list[0];
	while (link != (void *)mem_dma_list) {
		node = (unsigned long)link - 0x18;
		if (ptr == *(void **)node) {
			/* Node +0x0c holds the physical address. */
			*paddr = *(unsigned long *)(node + 0x0c);
			ak_thread_mutex_unlock(&mem_dma_mux);
			return 0;
		}
		link = *(void **)link;
	}
	ak_thread_mutex_unlock(&mem_dma_mux);
	ak_print(0, 1, "Not found dma address!\n");
	return 0x101;
}

/*
 * DMA node, linked into mem_dma_list through its link at node + 0x18.
 * +0x00 vaddr, +0x08 share fd.
 */
int ak_mem_dma_get_share_fd(void *vaddr, int *fd)
{
	unsigned long paddr;
	unsigned long node;
	void *link;

	if (fd == NULL || vaddr == NULL) {
		ak_print(0, 1,
			 "Get dma memory share fd, but input parameter NULL!\n");
		return 0x100;
	}

	paddr = 0;
	/* Vendor bug: vaddr2paddr errors are positive, so none is caught. */
	if (ak_mem_dma_vaddr2paddr(vaddr, &paddr) < 0) {
		ak_print(0, 1,
			 "[%s:%d] dma pool can't resolve the vaddr to paddr\n",
			 __func__, 0x9e8);
		return -1;
	}

	/*
	 * Vendor bug: a pool hit does not return, so the list search below
	 * still runs and the function reports success even if it finds nothing.
	 */
	if (dma_pool_share_fd > 0 && sys_dma_total_size != 0 &&
	    dma_pool_start_paddr != 0 && dma_pool_start_paddr <= paddr &&
	    paddr < dma_pool_start_paddr + sys_dma_total_size)
		*fd = dma_pool_share_fd;

	ak_thread_mutex_lock(&mem_dma_mux);
	link = mem_dma_list[0];
	node = (unsigned long)link - 0x18;
	while (link != (void *)mem_dma_list) {
		if (vaddr == *(void **)node) {
			*fd = *(int *)(node + 0x08);
			ak_thread_mutex_unlock(&mem_dma_mux);
			return 0;
		}
		link = *(void **)(node + 0x18);
		node = (unsigned long)link - 0x18;
	}
	ak_thread_mutex_unlock(&mem_dma_mux);
	/*
	 * Stock tests the node left over from the walk, which is the list head
	 * minus 0x18 once the walk finishes. That address is never 0, so this
	 * branch is unreachable in practice; kept as in the binary.
	 */
	if (node == 0) {
		ak_print(0, 1,
			 "Get dma memory share fd, but virtual invalid!\n");
		return 0x101;
	}
	return 0;
}

/* 7 pools of 0x48 bytes */
/*
 * Pool: +0x00 state, +0x08 mutex, +0x20 paddr, +0x24 vaddr, +0x28 kaddr,
 * +0x2c length, +0x38 free list head, +0x40 used list head.
 * Free node, 0x14 bytes: +0x00 size, +0x04 start offset, +0x08 end offset,
 * +0x0c list link (next, prev).
 */
int ak_mem_dma_pool_activate(void)
{
	unsigned long reserved;
	unsigned long offset;
	unsigned long length;
	unsigned char *pool;
	unsigned char *node;
	void **head;
	void **link;
	void **old_prev;
	int i;

	if (dma_pool_activated == 1) {
		ak_print(0, 4, "[%s:%d] DMA pool is already being activated!\n",
			 __func__, 0x192);
		return 0;
	}

	/* Added to the previous total, which ak_mem_dma_pool_exit() zeroes. */
	for (i = 0; i < 7; i++) {
		length = *(unsigned long *)(sys_dma_pool + i * 0x48 + 0x2c);
		if (length != 0)
			sys_dma_total_size += length;
	}
	if (sys_dma_total_size == 0)
		goto done;

	reserved = osal_dma_get_reserved_size();
	ak_print(0, 4, "[%s:%d] Get sys reserved memory [0x%lx] bytes!\n",
		 __func__, 0x1a8, reserved);
	if (reserved < sys_dma_total_size) {
		ak_print(0, 1,
			 "the required dma pool total size[%lu] is out of the reserved dma size[%lu]!\n",
			 sys_dma_total_size, reserved);
		return -1;
	}
	if (dma_pool_start_vaddr != 0)
		goto done;

	dma_pool_start_vaddr = (unsigned long)ion_alloc(0, sys_dma_total_size,
							__FUNCTION__,
							ak_get_os_timestamp());
	if (dma_pool_start_vaddr == 0) {
		ak_print(0, 1, "[%s:%d] DMA Pool alloc dma buffer failed!\n",
			 __func__, 0x1bf);
		return -1;
	}
	if (ak_mem_dma_vaddr2paddr((void *)dma_pool_start_vaddr,
				   &dma_pool_start_paddr) != 0) {
		ak_print(0, 1,
			 "[%s:%d] dma pool can't resolve the vaddr to paddr\n",
			 __func__, 0x1c9);
		ion_free((void *)dma_pool_start_vaddr);
		dma_pool_start_vaddr = 0;
		return -1;
	}
	if (ak_mem_dma_vaddr2kaddr((void *)dma_pool_start_vaddr,
				   &dma_pool_start_kaddr) != 0) {
		ak_print(0, 1,
			 "[%s:%d] dma pool can't resolve the vaddr to kaddr\n",
			 __func__, 0x1d4);
		ion_free((void *)dma_pool_start_vaddr);
		dma_pool_start_vaddr = 0;
		dma_pool_start_paddr = 0;
		return -1;
	}
	if (ak_mem_dma_get_share_fd((void *)dma_pool_start_vaddr,
				    &dma_pool_share_fd) != 0) {
		ak_print(0, 1,
			 "[%s:%d] dma pool can't resolve the vaddr to shared fd\n",
			 __func__, 0x1df);
		ion_free((void *)dma_pool_start_vaddr);
		dma_pool_start_vaddr = 0;
		dma_pool_start_paddr = 0;
		dma_pool_start_kaddr = 0;
		return -1;
	}

	/* Carve the buffer into the pools that have a length, in order. */
	offset = 0;
	for (i = 0; i < 7; i++) {
		pool = sys_dma_pool + i * 0x48;
		if (*(unsigned long *)(pool + 0x2c) == 0)
			continue;
		ak_thread_mutex_lock((ak_mutex_t *)(pool + 8));
		*(unsigned long *)(pool + 0x20) = dma_pool_start_paddr + offset;
		*(unsigned long *)(pool + 0x24) = dma_pool_start_vaddr + offset;
		*(unsigned long *)(pool + 0x28) = dma_pool_start_kaddr + offset;
		head = (void **)(pool + 0x38);
		head[0] = head;
		head[1] = head;
		*(void **)(pool + 0x40) = pool + 0x40;
		*(void **)(pool + 0x44) = pool + 0x40;

		node = alloc_mem(0, 0x14, __FUNCTION__, ak_get_os_timestamp());
		if (node != NULL) {
			*(unsigned long *)(node + 0x04) = 0;
			*(unsigned long *)(node + 0x08) =
				*(unsigned long *)(pool + 0x2c);
			*(unsigned long *)(node + 0x00) =
				*(unsigned long *)(pool + 0x2c);
			link = (void **)(node + 0x0c);
			old_prev = (void **)head[1];
			head[1] = link;
			link[1] = old_prev;
			link[0] = head;
			old_prev[0] = link;
			*(int *)pool = 1;
		}
		ak_thread_mutex_unlock((ak_mutex_t *)(pool + 8));
		offset += *(unsigned long *)(pool + 0x2c);
	}

done:
	dma_pool_activated = 1;
	return 0;
}

/*
 * DMA node, linked into mem_dma_list through its link at node + 0x18.
 * Field +0x10 is the size, +0x14 points to the trace record whose first
 * word is the module id (NULL if there is none).
 */
int ak_mem_dma_get_used(int module_id, unsigned long *p_total_used)
{
	unsigned char *node;
	void *link;
	int *info;

	if ((unsigned int)module_id > 0xff) {
		ak_print(0, 1, "Get memory used detail, but module_id(%d) invalid!\n",
			 module_id);
		return 0x101;
	}
	if (dma_mem_trace_flag == 0) {
		ak_print(0, 1, "Get DMA memory used, but trace off!\n");
		return 0x104;
	}
	if (p_total_used == NULL) {
		ak_print(0, 1, "Get DMA memory used, but result output is NULL!\n");
		return 0x100;
	}
	if (module_id == 0xff) {
		*p_total_used = dma_mem_used_total;
		return 0;
	}
	*p_total_used = 0;

	ak_thread_mutex_lock(&mem_dma_mux);
	link = mem_dma_list[0];
	while (link != (void *)mem_dma_list) {
		node = (unsigned char *)link - 0x18;
		info = *(int **)(node + 0x14);
		if (info != NULL && module_id == *info)
			*p_total_used += *(unsigned long *)(node + 0x10);
		link = *(void **)link;
	}
	ak_thread_mutex_unlock(&mem_dma_mux);
	return 0;
}

/* list head: next, prev */
/*
 * Trace node: +0x04 module id, +0x20 size, +0x28 list link (next, prev).
 *
 * Suspected vendor bug, kept: the trace list is walked under mem_dma_mux,
 * while alloc_mem() modifies it under mem_trace_mux.
 */
int ak_mem_get_used_total(int module_id, unsigned long *p_total_used)
{
	unsigned char *node;
	void **link;

	if ((unsigned int)module_id > 0xff) {
		ak_print(0, 1,
			 "Get memory used detail, but module_id(%d) invalid!\n",
			 module_id);
		return 0x101;
	}
	if (mem_trace_flag == 0) {
		ak_print(0, 1, "Get total memory used, but trace off!\n");
		return 0x104;
	}
	if (p_total_used == NULL) {
		ak_print(0, 1,
			 "Get total memory used, but output parameter NULL pointer!\n");
		return 0x100;
	}
	if (module_id == 0xff) {
		*p_total_used = mem_used_total;
		return 0;
	}
	*p_total_used = 0;

	ak_thread_mutex_lock(&mem_dma_mux);
	for (link = mem_trace_list[0]; link != mem_trace_list;
	     link = (void **)link[0]) {
		node = (unsigned char *)link - 0x28;
		if (module_id == *(int *)(node + 0x04))
			*p_total_used += *(unsigned int *)(node + 0x20);
	}
	ak_thread_mutex_unlock(&mem_dma_mux);
	return 0;
}

/* list head: next, prev */
/*
 * Trace node: +0x04 module id, +0x08 function name, +0x1c time, +0x20 size,
 * +0x24 user address, +0x28 list link (next, prev).
 */
int ak_mem_get_used_detail(int module_id, s_used_mem_info **p_mem_used)
{
	unsigned char *node;
	void **link;
	s_used_mem_info *info;

	if ((unsigned int)module_id > 0xff) {
		ak_print(0, 1,
			 "Get memory used detail, but module_id(%d) invalid!\n",
			 module_id);
		return 0x101;
	}
	if (mem_trace_flag == 0) {
		ak_print(0, 1, "Get memory used detail info, but trace off!\n");
		return 0x104;
	}

	/* The trace list is walked without mem_trace_mux, as in the binary. */
	for (link = mem_trace_list[0]; link != mem_trace_list;
	     link = (void **)link[0]) {
		node = (unsigned char *)link - 0x28;
		if (module_id != 0xff && module_id != *(int *)(node + 0x04))
			continue;
		if (*p_mem_used != NULL) {
			ak_print(0, 1,
				 "Query memory used detail info failed! release must be execute before query again!\n");
			return 0x101;
		}
		/* 0x30 bytes, more than the public structure; not checked. */
		*p_mem_used = calloc(1, 0x30);
		(*p_mem_used)->addr = *(void **)(node + 0x24);
		strncpy((*p_mem_used)->func, (const char *)(node + 0x08),
			sizeof((*p_mem_used)->func));
		info = *p_mem_used;
		info->module_id = *(int *)(node + 0x04);
		info->size = *(unsigned int *)(node + 0x20);
		info->time = *(long *)(node + 0x1c);
		ak_print(0, 3,
			 "addr = %p, func = %s, module_id = %d, size = %d, time = %ld\n",
			 info->addr, info->func, info->module_id, info->size,
			 info->time);
		ak_print(0, 3, "current = %p, current->next = %p\n",
			 *p_mem_used, (*p_mem_used)->next);
		p_mem_used = &(*p_mem_used)->next;
	}
	return 0;
}

/* Frees the whole s_used_mem_info chain depth-first. The recursive result
 * is ignored, as in the binary. */
int ak_mem_release_used_detail(s_used_mem_info *p_mem_used)
{
	if (p_mem_used == NULL) {
		ak_print(0, 1, "[%s:%d] p_mem_used is NULL\n",
			 __func__, 0xada);
		return 0x100;
	}
	if (p_mem_used->next != NULL)
		ak_mem_release_used_detail(p_mem_used->next);
	free(p_mem_used);
	return 0;
}

const char *ak_mem_get_version(void)
{
	return mem_version;
}

