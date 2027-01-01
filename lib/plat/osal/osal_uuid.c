// SPDX-License-Identifier: MIT
/* libplat_osal/osal_uuid.c: reconstructed from the machine code of Anyka's AK3918AV130
 * libplat_osal, which is published without its source.
 */
#include <errno.h>
#include <fcntl.h>
#include <string.h>
#include <unistd.h>
#include "ak_log.h"
#include <stddef.h>
#include <sys/ioctl.h>
#include <stdlib.h>

int osal_uuid_open(const char *path);
int osal_uuid_close(void);
int osal_uuid_get_global_length(int *length);
int osal_uuid_get_global_id(void *buf);
int osal_uuid_get_custom_length(int *length);
int osal_uuid_get_custom_id(void *buf);
int osal_uuid_set_custom_id(const void *buf);

static int efuse_fd;

/* SDK osal_uuid.o .data. */
static int efuse_fd = -1;

int osal_uuid_open(const char *path)
{
    if (efuse_fd != -1) {
        ak_print(32, 1, "[%s:%d] uuid dev had alreadly open,can't open again\n", "osal_uuid_open", 29);
        return -1;
    }
    efuse_fd = open(path, O_RDONLY);
    if (efuse_fd < 0) {
        ak_print(32, 1, "[%s:%d] open %s failed, errno: %d\n", "osal_uuid_open", 35, path, errno);
        return -1;
    }
    if (fcntl(efuse_fd, F_SETFD, FD_CLOEXEC) < 0) {
        close(efuse_fd);
        efuse_fd = -1;
        /* The stock format has an extra %s with no corresponding argument. */
        ak_print(32, 1, "[%s:%d] fcntl %s failed: %s, error: %s\n", "osal_uuid_open", 42, path, strerror(errno));
        return -1;
    }
    return 0;
}

int osal_uuid_close(void)
{
    if (efuse_fd < 0) {
        ak_print(0x20, 1, "[%s:%d] uuid not open\n",
                 "osal_uuid_close", 57);
        return -1;
    }

    if (close(efuse_fd) == 0) {
        efuse_fd = -1;
        return 0;
    }

    ak_print(0x20, 1, "[%s:%d] close uuid failed, errno: %d\n",
             "osal_uuid_close", 63, errno);
    return -1;
}

int osal_uuid_get_global_length(int *length)
{
    int ret;

    if (length == NULL) {
        ak_print(0x20, 1, "[%s:%d] length is NULL\n",
                 "osal_uuid_get_global_length", 80);
        return -1;
    }

    ret = ioctl(efuse_fd, 0x80044701UL, 0);
    if (ret < 0) {
        ak_print(0x20, 1,
                 "[%s:%d] uuid get global length error, errno: %d,ret =%d\n",
                 "osal_uuid_get_global_length", 86, errno, ret);
        return ret;
    }

    *length = ret;
    return 0;
}

int osal_uuid_get_global_id(void *buf)
{
    int fd, length, ret;
    void *data;

    if (!buf) {
        ak_print(32, 1, "[%s:%d] uuid get global id buf is  null\n", "osal_uuid_get_global_id", 105);
        return -1;
    }
    fd = efuse_fd;
    length = ioctl(fd, 0x80044701UL, 0);
    if (length <= 0) {
        ak_print(32, 1, "[%s:%d] uuidget global id length error, errno: %d,ret =%d\n", "osal_uuid_get_global_id", 111, errno, length);
        return length;
    }
    data = malloc(length);
    if (!data) {
        ak_print(32, 1, "[%s:%d] uuid get global id malloc failed\n", "osal_uuid_get_global_id", 117);
        return -1;
    }
    ret = ioctl(fd, 0x80044702UL, data);
    if (ret < 0) {
        ak_print(32, 1, "[%s:%d] uuid get global id error, errno: %d,ret =%d\n", "osal_uuid_get_global_id", 123, errno, ret);
        free(data);
        return ret;
    }
    memcpy(buf, data, length);
    free(data);
    return 0;
}

int osal_uuid_get_custom_length(int *length)
{
    int ret;

    if (length == NULL) {
        ak_print(0x20, 1, "[%s:%d] length is NULL\n",
                 "osal_uuid_get_custom_length", 142);
        return -1;
    }

    ret = ioctl(efuse_fd, 0x80044703UL, 0);
    if (ret < 0) {
        ak_print(0x20, 1,
                 "[%s:%d] uuid get custom length error, errno: %d,ret =%d\n",
                 "osal_uuid_get_custom_length", 150, errno, ret);
        return ret;
    }

    *length = ret;
    return 0;
}

int osal_uuid_get_custom_id(void *buf)
{
    int fd, length, ret;
    void *data;

    if (!buf) {
        ak_print(32, 1, "[%s:%d] uuid get custom id buf is  null\n", "osal_uuid_get_custom_id", 168);
        return -1;
    }
    fd = efuse_fd;
    length = ioctl(fd, 0x80044703UL, 0);
    if (length <= 0) {
        ak_print(32, 1, "[%s:%d] uuid get custom length error, errno: %d,ret =%d\n", "osal_uuid_get_custom_id", 176, errno, length);
        return length;
    }
    data = malloc(length);
    if (!data) {
        ak_print(32, 1, "[%s:%d] uuid get_custom malloc failed\n", "osal_uuid_get_custom_id", 182);
        return -1;
    }
    ret = ioctl(fd, 0x80044704UL, data);
    if (ret < 0) {
        ak_print(32, 1, "[%s:%d] uuid get custom id error, errno: %d,ret =%d\n", "osal_uuid_get_custom_id", 190, errno, ret);
        free(data);
        return ret;
    }
    memcpy(buf, data, length);
    free(data);
    return 0;
}

int osal_uuid_set_custom_id(const void *buf)
{
    int ret;
    int fd;

    if (!buf) {
        ak_print(32, 1, "[%s:%d] set_custom_id buf is NULL\n", "osal_uuid_set_custom_id", 210);
        return -1;
    }
    fd = efuse_fd;
    ret = ioctl(fd, 0x40044705UL, buf);
    if (ret < 0) {
        ak_print(32, 1, "[%s:%d] uuid set custom error, errno: %d,ret =%d\n", "osal_uuid_set_custom_id", 218, errno, ret);
        return ret;
    }
    ret = ioctl(fd, 0x4001470dUL, 0);
    if (ret < 0) {
        ak_print(32, 1, "[%s:%d] uuid lock custom data area error, errno: %d,ret =%d\n", "osal_uuid_set_custom_id", 225, errno, ret);
        return ret;
    }
    return 0;
}

