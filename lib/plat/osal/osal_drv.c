// SPDX-License-Identifier: MIT
/* libplat_osal/osal_drv.c: reconstructed from the machine code of Anyka's AK3918AV130
 * libplat_osal, which is published without its source.
 */
#include <pthread.h>
#include <stdint.h>
#include <stddef.h>
#include <stdlib.h>
#include <sys/mman.h>
#include <unistd.h>
#include "ak_log.h"
#include <errno.h>
#include <fcntl.h>
#include <stdio.h>
#include <string.h>
#include "ak_common.h"
#include <sys/select.h>

static void release_uio_resource(void *resource, int length);
int osal_drv_uio_init(void);
void *osal_drv_uio_map_regs(uint32_t address, uint32_t length);
void osal_drv_uio_unmap_regs(void *address, int length);
int osal_drv_uio_wait_irq(int *irq);
int osal_drv_uio_find_node(const char *name, uint32_t *index);

static pthread_mutex_t uio_mux;
static int init_flag_7002;
static uintptr_t uio1_list_head[2];
static uintptr_t uio0_list_head[2];
static void release_uio_resource(void *resource, int length);

/* SDK osal_drv.o .bss. List heads are initialized by osal_drv_uio_init. */
static pthread_mutex_t uio_mux;
static int init_flag_7002;
static uintptr_t uio1_list_head[2];
static uintptr_t uio0_list_head[2];

static void release_uio_resource(void *resource, int length)
{
    unsigned char *bytes = resource;
    void *mapping = *(void **)(bytes + 0x10);

    if (munmap(mapping, (size_t)length) == -1)
        ak_print(11, 1,
                 "##CALL munmap FAILED3,uio->vaddr[%p]size[%d]\n",
                 mapping, length);

    close(*(int *)(bytes + 8));
    if (length == *(int *)(bytes + 0x18)) {
        void **prev = *(void ***)(bytes + 0x1c);
        void **next = *(void ***)(bytes + 0x20);

        prev[1] = next;
        next[0] = prev;
        *(void **)(bytes + 0x1c) = bytes + 0x1c;
        *(void **)(bytes + 0x20) = bytes + 0x1c;
        free(resource);
        return;
    }

    ak_print(11, 2, "unmap partial register region\n");
    *(void **)(bytes + 0x10) = (unsigned char *)mapping + length;
    *(int *)(bytes + 0x18) -= length;
}

int osal_drv_uio_init(void)
{
	pthread_mutex_lock(&uio_mux);
	if (init_flag_7002 != 1) {
		uio1_list_head[0] = (uintptr_t)&uio1_list_head[0];
		uio1_list_head[1] = (uintptr_t)&uio1_list_head[0];
		uio0_list_head[0] = (uintptr_t)&uio0_list_head[0];
		uio0_list_head[1] = (uintptr_t)&uio0_list_head[0];
		init_flag_7002 = 1;
	}
	return pthread_mutex_unlock(&uio_mux);
}

void *osal_drv_uio_map_regs(uint32_t address, uint32_t length)
{
    char path[1024];
    uint32_t found = 0, offset = 0;
    int uio, map, fd;
    FILE *file;
    unsigned char *resource;
    void *mapping;
    uintptr_t *head, *node, *previous;

    memset(path, 0, sizeof(path));
    if (!address || !length) {
        ak_print(11, 1, "ak_drv_uio_map_regs failed, parameter error!\n");
        return NULL;
    }
    for (uio = 0; uio != 2; ++uio) {
        for (map = 0; map != 256; ++map) {
            sprintf(path, "/sys/class/uio/uio%d/maps/map%d/addr", uio, map);
            file = fopen(path, "r");
            if (!file)
                break;
            fscanf(file, "0x%x", &found);
            fclose(file);
            if (address == found)
                goto found_mapping;
        }
        ak_print(11, 3, "########### Can't found uio%d mapping for 0x%08x\n", uio, address);
    }
    ak_print(11, 1, "Can't found uio0 uio1 mapping for 0x%08x\n", address);
    return NULL;

found_mapping:
    ak_print(11, 3, "Found uio%d mapping for 0x%08x\n", uio, address);
    sprintf(path, "/sys/class/uio/uio%d/maps/map%d/offset", uio, map);
    file = fopen(path, "r");
    if (file) {
        fscanf(file, "0x%x", &offset);
        fclose(file);
    } else {
        offset = 0;
    }
    sprintf(path, "/dev/uio%d", uio);
    fd = ak_open(path, O_RDWR);
    if (fd < 0) {
        ak_print(11, 1, "uio%d device open failed: %s\n", uio, strerror(errno));
        return NULL;
    }
    resource = malloc(0x24);
    if (!resource) {
        ak_print(11, 1, "Alloc uio struct error: %s", strerror(errno));
        return NULL;
    }
    *(int *)(resource + 0) = uio;
    *(int *)(resource + 4) = map;
    *(int *)(resource + 8) = fd;
    *(uint32_t *)(resource + 12) = address;
    mapping = mmap(NULL, length, PROT_READ | PROT_WRITE, MAP_SHARED, fd, getpagesize() * map);
    *(void **)(resource + 16) = mapping;
    *(uint32_t *)(resource + 20) = offset;
    *(uint32_t *)(resource + 24) = length;
    if (fcntl(fd, F_SETFD, FD_CLOEXEC) == -1)
        fprintf(stderr, "[%s;%s]error:%s\n", "osal_drv.c", "osal_drv_uio_map_regs", strerror(errno));
    if (mapping == MAP_FAILED) {
        ak_print(11, 1, "mmap() failed: %s\n", strerror(errno));
        free(resource);
        return NULL;
    }
    head = uio == 0 ? uio0_list_head : uio1_list_head;
    node = (uintptr_t *)(resource + 28);
    previous = (uintptr_t *)head[1];
    node[0] = (uintptr_t)head;
    node[1] = (uintptr_t)previous;
    head[1] = (uintptr_t)node;
    previous[0] = (uintptr_t)node;
    return (unsigned char *)mapping + offset;
}

void osal_drv_uio_unmap_regs(void *address, int length)
{
    uintptr_t *head, *node, *next;
    unsigned char *resource;

    head = uio0_list_head;
    node = (uintptr_t *)head[0];
    next = (uintptr_t *)node[0];
    while (node != head) {
        resource = (unsigned char *)node - 0x1c;
        if (resource && address == (unsigned char *)*(void **)(resource + 0x10) + *(uint32_t *)(resource + 0x14)) {
            release_uio_resource(resource, length);
            return;
        }
        node = next;
        next = (uintptr_t *)next[0];
    }
    ak_print(11, 2, "WARNING: %s can't find uio mapping for %p\n", "osal_drv_uio_unmap_regs", address);
    head = uio1_list_head;
    node = (uintptr_t *)head[0];
    next = (uintptr_t *)node[0];
    while (node != head) {
        resource = (unsigned char *)node - 0x1c;
        if (resource && address == (unsigned char *)*(void **)(resource + 0x10) + *(uint32_t *)(resource + 0x14)) {
            release_uio_resource(resource, length);
            return;
        }
        node = next;
        next = (uintptr_t *)next[0];
    }
    ak_print(11, 2, "WARNING: %s can't find ui1 mapping for %p\n", "osal_drv_uio_unmap_regs", address);
}

int osal_drv_uio_wait_irq(int *irq)
{
    fd_set readfds;
    int fd, result;

    FD_ZERO(&readfds);
    fd = ak_open("/dev/uio1", O_RDWR);
    if (fd < 0)
        return printf("/dev/uio1 open failed: %s\n", strerror(errno));
    FD_SET(fd, &readfds);
    result = select(fd + 1, &readfds, NULL, NULL, NULL);
    if (result == -1)
        printf("select error");
    else if (result > 0 && FD_ISSET(fd, &readfds)) {
        printf("irq hanppen");
        *irq = 23;
    }
    return close(fd);
}

int osal_drv_uio_find_node(const char *name, uint32_t *index)
{
    char path[1024], found[256];
    FILE *file;
    int i, result;

    if (!name || !index)
        return ak_print(11, 1, "ak_drv_uio_find_node failed, parameter error!\n");
    memset(path, 0, sizeof(path));
    memset(found, 0, sizeof(found));
    for (i = 0; i != 2; ++i) {
        sprintf(path, "/sys/class/uio/uio%d/name", i);
        file = fopen(path, "r");
        if (file) {
            memset(found, 0, sizeof(found));
            fscanf(file, "%s", found);
            fclose(file);
            if (strcmp(found, name) == 0) {
                result = ak_print(11, 4, "find name %s uio index %d\n", name, i);
                *index = i;
                return result;
            }
        }
    }
    return ak_print(11, 1, "########### Can't found uio name %s\n", name);
}

