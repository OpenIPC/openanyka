// SPDX-License-Identifier: MIT
/* libplat_osal/osal_loopback.c: reconstructed from the machine code of Anyka's AK3918AV130
 * libplat_osal, which is published without its source.
 */
#include <errno.h>
#include <fcntl.h>
#include <stdio.h>
#include <string.h>
#include <unistd.h>
#include <sys/ioctl.h>
#include <stdint.h>

int osal_loopback_open(unsigned int dev_id, int *loopback_fd);
int osal_loopback_set_param(int fd, void *dev_pars);
int osal_loopback_read(int fd, void *data, int data_len, int *read_len);
int osal_loopback_get_timer(int fd, uint64_t *dev_ts);
int osal_loopback_close(int fd);
int osal_loopback_pause(int fd);

int osal_loopback_open(unsigned int dev_id, int *loopback_fd)
{
    char path[30];
    if (!loopback_fd) {
        printf("loopback_fd is NULL\n");
        return -1;
    }
    *loopback_fd = -1;
    memset(path, 0, sizeof(path));
    if (dev_id == 0)
        strcpy(path, "/dev/pcmC0D0l");
    else if (dev_id == 1)
        strcpy(path, "/dev/pcmC1D0l");
    else {
        printf("dev_id error! dev_id = %u\n", dev_id);
        return -1;
    }
    *loopback_fd = open(path, O_RDWR);
    if (*loopback_fd == -1) {
        printf("open %s failed, error: %s\n", path, strerror(errno));
        return -1;
    }
    if (fcntl(*loopback_fd, F_SETFD, FD_CLOEXEC) < 0) {
        close(*loopback_fd);
        *loopback_fd = -1;
        printf("fcntl %s failed, error: %s\n", path, strerror(errno));
        return -1;
    }
    printf("osal_loopback_open success\n");
    return 0;
}

int osal_loopback_set_param(int fd, void *dev_pars)
{
	if (fd == -1) {
		printf("loopback_fd invalid\n");
		return -1;
	}
	if (ioctl(fd, 0x401c50e0, dev_pars) == 0)
		return 0;
	printf("send IOC_PREPARE failed, error:%s\n", strerror(errno));
	return -1;
}

int osal_loopback_read(int fd, void *data, int data_len, int *read_len)
{
	int result;

	if (fd == -1) {
		printf("loopback_fd invalid\n");
		return -1;
	}
	if (data == NULL) {
		printf("data is NULL\n");
		return -1;
	}
	if (data_len <= 0) {
		printf("data_len invalid, data_len=%d\n", data_len);
		return -1;
	}
	result = (int)read(fd, data, (size_t)data_len);
	if (result < 0) {
		*read_len = 0;
		return -1;
	}
	*read_len = result;
	return 0;
}

int osal_loopback_get_timer(int fd, uint64_t *dev_ts)
{
	uint64_t value = 0;

	if (fd == -1) {
		printf("loopback_fd invalid\n");
		return -1;
	}
	if (dev_ts == NULL) {
		printf("loopback_fd is NULL\n");
		return -1;
	}
	if (ioctl(fd, 0x800850e6, &value) == 0) {
		*dev_ts = value;
		return 0;
	}
	printf("loopback_fd ioctl IOC_GETTIMER failed, error:%s\n", strerror(errno));
	return -1;
}

int osal_loopback_close(int fd)
{
	if (fd == -1) {
		printf("loopback_fd invalid\n");
		return -1;
	}
	if (close(fd) == 0)
		return 0;
	printf("close dac failed, error:%s\n", strerror(errno));
	return -1;
}

int osal_loopback_pause(int fd)
{
	if (fd < 0) {
		printf("loopback_fd invalid\n");
		return -1;
	}
	if (ioctl(fd, 0x50e3) == 0)
		return 0;
	printf("send IOC_RSTBUF failed, errno: %d\n", errno);
	return -1;
}

