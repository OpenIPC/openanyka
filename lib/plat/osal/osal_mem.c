// SPDX-License-Identifier: MIT
/* libplat_osal/osal_mem.c: reconstructed from the machine code of Anyka's AK3918AV130
 * libplat_osal, which is published without its source.
 */
#include <pthread.h>
#include "ak_log.h"
#include <unistd.h>
#include <stddef.h>
#include <stdlib.h>
#include <fcntl.h>
#include <stdint.h>
#include <stdio.h>
#include <sys/ioctl.h>
#include <sys/mman.h>
#include <string.h>

struct osal_ion_allocation {
	uint32_t length;
	uint32_t alignment;
	uint32_t heap_mask;
	uint32_t flags;
	uint32_t handle;
	uint32_t physical;
	uint32_t kernel_address;
};
struct osal_dma_block {
	uint32_t *ion_data;
	void *address;
	uint32_t kernel_address;
	uint32_t length;
	void *next;
	void *prev;
};
struct osal_dma_sync_data {
	uint32_t direction;
	uint32_t direction_pad;
	uint32_t address;
	uint32_t length;
};

int osal_mem_init(void);
int osal_mem_exit(void);
void *osal_mem_malloc(size_t size);
void osal_mem_free(void *ptr);
void *osal_dma_mem_alloc(uint32_t length, uint32_t *physical);
int osal_dma_mem_sync_begin(void);
int osal_dma_mem_sync_end(uint32_t address, uint32_t length, int fd);
void *osal_dma_mem_alloc_cache(uint32_t length, uint32_t *physical);
uint32_t osal_dma_mem_get_kaddr(void *vaddr);
int osal_dma_mem_get_share_fd(void *vaddr);
void osal_dma_mem_free(void *vaddr);
unsigned long osal_dma_get_reserved_size(void);
unsigned long osal_mem_get_total_size(void);

extern int osal_open(const char *path, int flags);
extern int g_ion_fd;
extern pthread_mutex_t ion_mux;
extern int ion_open_flag;
extern void *ion_object_list[2];
extern pthread_mutex_t dma_blk_mux;

/* SDK osal_mem.o .bss. The library exports these objects. */
int g_ion_fd;
pthread_mutex_t ion_mux;
int ion_open_flag;
void *ion_object_list[2];
pthread_mutex_t dma_blk_mux;

int osal_mem_init(void)
{
	int fd = osal_open("/dev/ion", 0);

	g_ion_fd = fd;
	if (fd < 0) {
		ak_print(0, 1, "====open ion file error: =========\n");
		return 0x107;
	}
	return 0;
}

int osal_mem_exit(void)
{
	return close(g_ion_fd);
}

void *osal_mem_malloc(size_t size)
{
	return malloc(size);
}

void osal_mem_free(void *ptr)
{
	free(ptr);
}

void *osal_dma_mem_alloc(uint32_t length, uint32_t *physical)
{
	struct osal_dma_block *block;
	struct osal_ion_allocation request;
	void *address;
	void **last;

	pthread_mutex_lock(&ion_mux);
	if (!ion_open_flag) {
		g_ion_fd = osal_open("/dev/ion", 0);
		if (g_ion_fd < 0) {
			perror("open");
			pthread_mutex_unlock(&ion_mux);
			return NULL;
		}
		ion_open_flag = 1;
		ion_object_list[0] = ion_object_list;
		ion_object_list[1] = ion_object_list;
	}
	pthread_mutex_unlock(&ion_mux);
	block = malloc(sizeof(*block));
	block->ion_data = calloc(1, 8);
	if (fcntl(g_ion_fd, F_SETFD, 1) == -1)
		goto fail;
	request.length = length;
	request.alignment = 32;
	request.heap_mask = 255;
	request.flags = 4;
	if (ioctl(g_ion_fd, 0xc01c4900, &request) < 0)
		goto fail;
	block->ion_data[0] = request.handle;
	if (ioctl(g_ion_fd, 0xc0084904, block->ion_data) < 0)
		goto fail;
	address = mmap(NULL, request.length, PROT_READ | PROT_WRITE, MAP_SHARED,
		       block->ion_data[1], 0);
	if (address == MAP_FAILED)
		goto fail;
	*physical = request.physical;
	block->kernel_address = request.kernel_address;
	block->length = length;
	block->address = address;
	pthread_mutex_lock(&dma_blk_mux);
	last = ion_object_list[1];
	block->next = ion_object_list;
	block->prev = last;
	ion_object_list[1] = &block->next;
	last[0] = &block->next;
	pthread_mutex_unlock(&dma_blk_mux);
	return address;
fail:
	free(block->ion_data);
	free(block);
	return NULL;
}

int osal_dma_mem_sync_begin(void)
{
	return 0;
}

int osal_dma_mem_sync_end(uint32_t address, uint32_t length, int fd)
{
	struct osal_dma_sync_data data = {
		.direction = 15,
		.direction_pad = 0,
		.address = address,
		.length = length,
	};
	int result = ioctl(fd, 0x40106200, &data);

	if (result != 0)
		printf("## sync end failed %d\n", result);
	return result;
}

void *osal_dma_mem_alloc_cache(uint32_t length, uint32_t *physical)
{
	struct osal_dma_block *block;
	struct osal_ion_allocation request;
	void *address;
	void **last;

	pthread_mutex_lock(&ion_mux);
	if (!ion_open_flag) {
		g_ion_fd = osal_open("/dev/ion", 0);
		if (g_ion_fd < 0) {
			perror("open");
			pthread_mutex_unlock(&ion_mux);
			return NULL;
		}
		ion_open_flag = 1;
		ion_object_list[0] = ion_object_list;
		ion_object_list[1] = ion_object_list;
	}
	pthread_mutex_unlock(&ion_mux);
	block = malloc(sizeof(*block));
	block->ion_data = calloc(1, 8);
	if (fcntl(g_ion_fd, F_SETFD, 1) == -1)
		goto fail;
	request.length = length;
	request.alignment = 32;
	request.heap_mask = 255;
	request.flags = 3;
	if (ioctl(g_ion_fd, 0xc01c4900, &request) < 0)
		goto fail;
	block->ion_data[0] = request.handle;
	if (ioctl(g_ion_fd, 0xc0084904, block->ion_data) < 0)
		goto fail;
	address = mmap(NULL, request.length, PROT_READ | PROT_WRITE, MAP_SHARED,
		       block->ion_data[1], 0);
	if (address == MAP_FAILED)
		goto fail;
	*physical = request.physical;
	block->kernel_address = request.kernel_address;
	block->length = length;
	block->address = address;
	pthread_mutex_lock(&dma_blk_mux);
	last = ion_object_list[1];
	block->next = ion_object_list;
	block->prev = last;
	ion_object_list[1] = &block->next;
	last[0] = &block->next;
	pthread_mutex_unlock(&dma_blk_mux);
	return address;
fail:
	free(block->ion_data);
	free(block);
	return NULL;
}

uint32_t osal_dma_mem_get_kaddr(void *vaddr)
{
	void **head = ion_object_list;
	void **node;
	char *block;

	if (!vaddr) {
		printf("osal_dma_mem_free, but vaddr NULL!\n");
		return 0;
	}
	pthread_mutex_lock(&dma_blk_mux);
	node = *head;
	for (;;) {
		block = (char *)node - 16;
		if (node == head)
			break;
		if (*(void **)(block + 4) == vaddr)
			break;
		node = *node;
	}
	/* The stock sentinel test checks the container, not the list node. */
	if (!block) {
		printf("Can't find dma memory blk, virtaddr = %p\n", vaddr);
		pthread_mutex_unlock(&dma_blk_mux);
		return 0;
	}
	pthread_mutex_unlock(&dma_blk_mux);
	return *(uint32_t *)(block + 8);
}

int osal_dma_mem_get_share_fd(void *vaddr)
{
	void **head = ion_object_list;
	void **node;
	char *block;

	if (!vaddr) {
		printf("osal_dma_mem_free, but vaddr NULL!\n");
		return -1;
	}
	pthread_mutex_lock(&dma_blk_mux);
	node = *head;
	for (;;) {
		block = (char *)node - 16;
		if (node == head)
			break;
		if (*(void **)(block + 4) == vaddr)
			break;
		node = *node;
	}
	/* The stock sentinel test checks the container, not the list node. */
	if (!block) {
		printf("Can't find dma memory blk, virtaddr = %p\n", vaddr);
		pthread_mutex_unlock(&dma_blk_mux);
		return -1;
	}
	pthread_mutex_unlock(&dma_blk_mux);
	return *(int *)(*(char **)block + 4);
}

void osal_dma_mem_free(void *vaddr)
{
	void **head = ion_object_list;
	void **node;
	char *block;
	void **next, **prev;
	int result;

	if (!vaddr) {
		printf("osal_dma_mem_free, but vaddr NULL!\n");
		return;
	}
	pthread_mutex_lock(&dma_blk_mux);
	node = *head;
	for (;;) {
		block = (char *)node - 16;
		if (node == head)
			break;
		if (*(void **)(block + 4) == vaddr)
			break;
		node = *node;
	}
	/* The stock sentinel test checks the container, not the list node. */
	if (!block) {
		printf("Can't find dma memory blk, virtaddr = %p\n", vaddr);
		pthread_mutex_unlock(&dma_blk_mux);
		return;
	}
	if (munmap(*(void **)(block + 4), *(uint32_t *)(block + 12)) == -1)
		fprintf(stderr, "##CALL munmap FAILED2, vaddr[%p], length[%u]",
			*(void **)(block + 4), *(uint32_t *)(block + 12));
	result = ioctl(g_ion_fd, 0xc0044901, *(void **)block);
	if (result < 0)
		fprintf(stderr, "ION: free (ifd.fd=%d) for process %d failed, err=%d,fd=%d\n",
			*(int *)(*(char **)block + 4), getpid(), result, g_ion_fd);
	close(*(int *)(*(char **)block + 4));
	next = *(void ***)(block + 16);
	prev = *(void ***)(block + 20);
	next[1] = prev;
	prev[0] = next;
	*(uintptr_t *)(block + 16) = 0x00100100;
	*(uintptr_t *)(block + 20) = 0x00200200;
	pthread_mutex_unlock(&dma_blk_mux);
	free(*(void **)block);
	free(block);
}

unsigned long osal_dma_get_reserved_size(void)
{
	const char *command = "cat /proc/ion | grep size";
	char output[128] = {0};
	char prefix[16] = {0};
	char size[16] = {0};
	FILE *pipe = popen(command, "r");
	size_t count;

	if (!pipe)
		return 0x1a00000;
	memset(output, 0, sizeof(output));
	count = fread(output, 1, sizeof(output), pipe);
	pclose(pipe);
	if ((int)count <= 0) {
		ak_print(29, 1, "[%s:%d] Can't get the reserved info from [%s]\n",
			 "osal_dma_get_reserved_size", 422, command);
		return 0x1a00000;
	}
	sscanf(output, "%[^x]x%[^\n]\n]", prefix, size);
	return strtoul(size, NULL, 16);
}

unsigned long osal_mem_get_total_size(void)
{
    char buffer[128] = {0};
    char offset[16] = {0};
    char byte0[8] = {0}, byte1[8] = {0}, byte2[8] = {0}, byte3[8] = {0};
    char byte4[8] = {0}, byte5[8] = {0}, byte6[8] = {0}, byte7[8] = {0};
    FILE *stream;
    size_t count;

    stream = popen("hexdump -C /proc/device-tree/memory/reg", "r");
    if (!stream)
        return 0x4000000;
    memset(buffer, 0, sizeof(buffer));
    count = fread(buffer, 1, sizeof(buffer), stream);
    pclose(stream);
    if (!count)
        return 0x4000000;
    /* The vendor code checks the byte after the data, even at full capacity. */
    if (buffer[count] == '\n')
        buffer[count] = '\0';
    sscanf(buffer, "%[^ ] %[^ ] %[^ ] %[^ ] %[^ ] %[^ ] %[^ ] %[^ ] %[^ ] ",
           offset, byte0, byte1, byte2, byte3, byte4, byte5, byte6, byte7);
    memset(buffer, 0, sizeof(buffer));
    strcpy(buffer, byte4);
    strcat(buffer, byte5);
    strcat(buffer, byte6);
    strcat(buffer, byte7);
    return strtoul(buffer, NULL, 16);
}

