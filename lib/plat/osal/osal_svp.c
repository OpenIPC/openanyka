// SPDX-License-Identifier: MIT
/* libplat_osal/osal_svp.c: reconstructed from the machine code of Anyka's AK3918AV130
 * libplat_osal, which is published without its source.
 */
#include <stdint.h>
#include <fcntl.h>
#include <unistd.h>
#include <sys/mman.h>
#include <ak_log.h>
#include <ak_common.h>

static int osal_set_svp_int_reg(uint32_t value);
int osal_svp_reset_hw(void);

static int osal_set_svp_int_reg(uint32_t value);

static int osal_set_svp_int_reg(uint32_t value)
{
    int fd = open("/dev/mem", 0x1002, 0666);
    int page_size;
    uint32_t base, offset;
    void *mapping;

    if (fd < 0) {
        ak_print(29, 1, "[%s:%d] open /dev/mem failed!\n", "osal_set_svp_int_reg", 79);
        return -1;
    }
    if (fcntl(fd, F_SETFD, FD_CLOEXEC) < 0) {
        close(fd);
        return -1;
    }
    page_size = getpagesize();
    base = 0x0800011cU & -(uint32_t)page_size;
    offset = 0x0800011cU & (page_size - 1);
    mapping = mmap(NULL, page_size, PROT_READ | PROT_WRITE, MAP_SHARED, fd, base);
    if (mapping == MAP_FAILED) {
        ak_print(29, 1, "[%s:%d] SVP mmap /dev/mem reg 0x[%x]failed!\n", "osal_set_svp_int_reg", 102, base);
        close(fd);
        return -1;
    }
    *(volatile uint32_t *)((char *)mapping + offset) = value;
    munmap(mapping, page_size);
    close(fd);
    return 0;
}

int osal_svp_reset_hw(void)
{
    int fd = open("/dev/mem", 0x1000, 0666);
    int page_size;
    uint32_t base, offset, value;
    void *mapping;

    if (fd < 0) {
        ak_print(29, 1, "[%s:%d] open /dev/mem failed!\n", "osal_get_svp_int_reg", 32);
        goto read_failed;
    }
    if (fcntl(fd, F_SETFD, FD_CLOEXEC) < 0) {
        close(fd);
        goto read_failed;
    }

    page_size = getpagesize();
    base = 0x0800011cU & -(uint32_t)page_size;
    offset = 0x0800011cU & (page_size - 1);
    mapping = mmap(NULL, page_size, PROT_READ, MAP_SHARED, fd, base);
    if (mapping == MAP_FAILED) {
        ak_print(29, 1, "[%s:%d] SVP mmap /dev/mem reg 0x[%x]failed!\n",
                 "osal_get_svp_int_reg", 53, base);
        close(fd);
        goto read_failed;
    }

    value = *(volatile uint32_t *)((char *)mapping + offset);
    munmap(mapping, page_size);
    close(fd);

    ak_print(29, 3, "[%s:%d] NNE reg value :0x[%x]\n", "osal_svp_reset_hw", 127, value);
    ak_print(29, 3, "[%s:%d] Set NNE reg value :0x[%x]\n",
             "osal_svp_reset_hw", 130, value | 0x8000U);
    osal_set_svp_int_reg(value | 0x8000U);
    ak_sleep_ms(10);

    value &= ~0x8000U;
    ak_print(29, 3, "[%s:%d] Set NNE reg value :0x[%x]\n", "osal_svp_reset_hw", 137, value);
    return osal_set_svp_int_reg(value);

read_failed:
    ak_print(29, 1, "[%s:%d] Get NNE reg failed!\n", "osal_svp_reset_hw", 142);
    return -1;
}

