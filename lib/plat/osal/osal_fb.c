// SPDX-License-Identifier: MIT
/* libplat_osal/osal_fb.c: reconstructed from the machine code of Anyka's AK3918AV130
 * libplat_osal, which is published without its source.
 */
#include <stddef.h>
#include <sys/mman.h>

void *osal_fb_mmap_viraddr(size_t length, int fd);
int osal_fb_munmap_viraddr(void *addr, size_t length);

/* Stock leaves the mmap() result in r0, so MAP_FAILED reaches the caller. */
void *osal_fb_mmap_viraddr(size_t length, int fd)
{
	return mmap(NULL, length, PROT_READ | PROT_WRITE, MAP_SHARED, fd, 0);
}

int osal_fb_munmap_viraddr(void *addr, size_t length)
{
	return munmap(addr, length);
}

