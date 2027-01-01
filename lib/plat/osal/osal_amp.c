// SPDX-License-Identifier: MIT
/* libplat_osal/osal_amp.c: reconstructed from the machine code of Anyka's AK3918AV130
 * libplat_osal, which is published without its source.
 */
#include <fcntl.h>
#include <stdio.h>
#include <unistd.h>
#include <errno.h>
#include <string.h>
#include <sys/ioctl.h>

int OsalAmpOpen(void);
int OsalAmpClose(void);
int OsalAmpCreateCh(int *channel_fd, int channel_id);
int OsalAmpDestroyCh(int channel_fd);
int OsalAmpRead(int channel_fd, void *data, int *data_len);
int OsalAmpWrite(int channel_fd, const void *data, unsigned int data_len);

static int g_RpmsgFd;
static int g_RpmsgChCount;
static int g_RpmsgChFd[3];

/* SDK osal_amp.o .data and .bss. */
static int g_RpmsgFd = -1;
static int g_RpmsgChFd[3] = { -1, -1, -1 };
static int g_RpmsgChCount;

int OsalAmpOpen(void)
{
    if (g_RpmsgFd != -1)
        return 0;

    g_RpmsgFd = open("/dev/rpmsg_ctrl0", O_RDWR);
    if (g_RpmsgFd < 0) {
        printf("RpmsgFd open failed\n");
        return -1;
    }

    return 0;
}

int OsalAmpClose(void)
{
    if (g_RpmsgFd == -1)
        return -1;

    if (g_RpmsgChCount > 0) {
        printf("[%s] ERROR: Has channel not close, g_RpmsgChCount = %d\n",
               "OsalAmpClose", g_RpmsgChCount);
        return -1;
    }

    if (close(g_RpmsgFd) == 0) {
        g_RpmsgFd = -1;
        return 0;
    }

    printf("[%s] ERROR: close RpmsgFd failed, error:%s\n",
           "OsalAmpClose", strerror(errno));
    return -1;
}

int OsalAmpCreateCh(int *channel_fd, int channel_id)
{
    char device[32];
    /* The ioctl encodes a 40-byte payload; stock leaves its final word unset. */
    struct { char name[32]; int index; unsigned int unused; } endpoint;
    int fd;

    memset(device, 0, sizeof(device));
    if (g_RpmsgFd == -1) {
        printf("[%s] ERROR: g_RpmsgFd invalid!\n", "OsalAmpCreateCh");
        return -1;
    }
    /* The vendor only checks the upper bound. */
    if (channel_id > 2) {
        printf("ERROR: channel_id must in[0, %d]\n", 2);
        return -1;
    }
    if (g_RpmsgChFd[channel_id] != -1) {
        printf("ERROR: channel_id %d already open\n", channel_id);
        return -1;
    }
    snprintf(device, sizeof(device), "/dev/rpmsg%d", channel_id);
    if (access(device, F_OK) == 0) {
        printf("Device node %s already exists. Skipping creation.g_RpmsgChFd =%d\n", device, g_RpmsgChFd[channel_id]);
    } else {
        snprintf(endpoint.name, sizeof(endpoint.name), "anyka,rpmsg_client%d", channel_id);
        endpoint.index = channel_id;
        if (ioctl(g_RpmsgFd, 0x4028b501, &endpoint) < 0) {
            printf("[%s] Create ept error, errno=%d\n", "OsalAmpCreateCh", errno);
            *channel_fd = -1;
            return -1;
        }
    }
    fd = open(device, O_RDWR);
    g_RpmsgChFd[channel_id] = fd;
    if (fd < 0) {
        perror(device);
        printf("[%s] ERROR: create %s error!\n", "OsalAmpCreateCh", device);
        *channel_fd = -1;
        return -1;
    }
    *channel_fd = fd;
    printf("dev_name =%s, g_RpmsgChFd =%d\n", device, fd);
    ++g_RpmsgChCount;
    return 0;
}

int OsalAmpDestroyCh(int channel_fd)
{
    struct { char name[32]; int index; } endpoint;
    int index;

    /* The vendor decrements the count even when the operation fails. */
    --g_RpmsgChCount;
    if (g_RpmsgFd == -1)
        return -1;
    if (channel_fd == -1) {
        printf("[%s] ERROR: RpmsgChFd invalid\n", "OsalAmpDestroyCh");
        return -1;
    }
    for (index = 0; index < 3; ++index)
        if (g_RpmsgChFd[index] == channel_fd)
            break;
    if (index == 3) {
        printf("[%s] ERROR: Can not find RpmsgChFd = %d \n", "OsalAmpDestroyCh", channel_fd);
        return -1;
    }
    if (close(channel_fd) != 0) {
        printf("[%s] ERROR: close RpmsgChFd failed, error:%s\n", "OsalAmpDestroyCh", strerror(errno));
        return -1;
    }
    g_RpmsgChFd[index] = -1;
    snprintf(endpoint.name, sizeof(endpoint.name), "anyka,rpmsg_client%d", index);
    endpoint.index = index;
    if (ioctl(g_RpmsgFd, 0xb502, &endpoint) < 0)
        printf("[%s] ERROR: Destroy ept err\n", "OsalAmpDestroyCh");
    return 0;
}

int OsalAmpRead(int channel_fd, void *data, int *data_len)
{
    ssize_t len;

    if (g_RpmsgFd == -1) {
        printf("[%s] ERROR: g_RpmsgFd invalid!\n", "OsalAmpRead");
        return -1;
    }
    if (channel_fd == -1) {
        printf("[%s] ERROR: RpmsgChFd invalid\n", "OsalAmpRead");
        return -1;
    }
    if (!data) {
        printf("ERROR: Data is NULL\n");
        return -1;
    }
    if (!data_len) {
        printf("ERROR: DataLen is NULL\n");
        return -1;
    }
    len = read(channel_fd, data, 512);
    if (len <= 0)
        return -1;
    *data_len = len;
    return 0;
}

int OsalAmpWrite(int channel_fd, const void *data, unsigned int data_len)
{
    ssize_t written;

    if (g_RpmsgFd == -1) {
        printf("[%s] ERROR: g_RpmsgFd invalid!\n", "OsalAmpWrite");
        return -1;
    }
    if (channel_fd == -1) {
        printf("[%s] ERROR: RpmsgChFd invalid\n", "OsalAmpWrite");
        return -1;
    }
    if (!data) {
        printf("ERROR: Data is NULL\n");
        return -1;
    }
    if (!data_len) {
        printf("ERROR: DataLen invalid, data_len=%u\n", data_len);
        return -1;
    }
    written = write(channel_fd, data, data_len);
    if ((unsigned int)written != data_len) {
        printf("[%s] ERROR: write data errror, WriteLen=%d\n", "OsalAmpWrite", (int)written);
        return -1;
    }
    return 0;
}

