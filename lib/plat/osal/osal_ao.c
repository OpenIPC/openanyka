// SPDX-License-Identifier: MIT
/* libplat_osal/osal_ao.c: reconstructed from the machine code of Anyka's AK3918AV130
 * libplat_osal, which is published without its source.
 */
#include <errno.h>
#include <fcntl.h>
#include <stdio.h>
#include <string.h>
#include <unistd.h>
#include <sys/ioctl.h>
#include <stdint.h>

int osal_ao_open(unsigned int dev_id, int *dac_fd);
int osal_ao_set_param(int dac_fd, void *dev_pars);
int osal_ao_set_source(int dac_fd, int source);
int osal_ao_clear_dma_buffer(int dac_fd);
int osal_ao_start_playing(int dac_fd);
int osal_ao_set_gain(int dac_fd, unsigned int gain);
int osal_ao_get_gain(int dac_fd, unsigned int *gain);
int osal_ao_enable_speaker(int dac_fd, unsigned int enable);
int osal_ao_get_buf_status(int dac_fd, void *buf_status);
int osal_ao_write_data(int dac_fd, const void *data, int data_len, int *written_len);
int osal_ao_close(int dac_fd);
int osal_ao_get_source(int dac_fd, unsigned int *source);
int osal_ao_get_dac_actual_rate(int dac_fd, unsigned int *sample_rate);
int osal_ao_clear_buffer(int dac_fd);
int osal_ao_get_spk_info(int dac_fd, uint32_t *spk_info);

int osal_ao_open(unsigned int dev_id, int *dac_fd)
{
    char path[30];
    if (!dac_fd) {
        printf("dac_fd is NULL\n");
        return -1;
    }
    *dac_fd = -1;
    memset(path, 0, sizeof(path));
    if (dev_id == 0)
        strcpy(path, "/dev/pcmC0D0p");
    else if (dev_id == 1)
        strcpy(path, "/dev/pcmC1D0p");
    else {
        printf("dev_id error! dev_id = %u\n", dev_id);
        return -1;
    }
    *dac_fd = open(path, O_WRONLY);
    if (*dac_fd == -1) {
        printf("open %s failed, error: %s\n", path, strerror(errno));
        return -1;
    }
    if (fcntl(*dac_fd, F_SETFD, FD_CLOEXEC) < 0) {
        close(*dac_fd);
        *dac_fd = -1;
        printf("fcntl %s failed, error: %s\n", path, strerror(errno));
        return -1;
    }
    return 0;
}

int osal_ao_set_param(int dac_fd, void *dev_pars)
{
    if (dac_fd == -1) {
        printf("dac_fd invalid\n");
        return -1;
    }
    if (dev_pars == NULL) {
        printf("dev_pars is NULL\n");
        return -1;
    }

    if (ioctl(dac_fd, 0x401c50e0UL, dev_pars) == 0)
        return 0;

    printf("send IOC_PREPARE failed, error:%s\n", strerror(errno));
    return -1;
}

int osal_ao_set_source(int dac_fd, int source)
{
    if (dac_fd == -1) {
        printf("dac_fd invalid\n");
        return -1;
    }

    if (ioctl(dac_fd, 0x40045010UL, &source) < 0) {
        printf("dac ioctl set source failed, error:%s\n", strerror(errno));
        return -1;
    }

    printf("-----dac set source\n");
    return 0;
}

int osal_ao_clear_dma_buffer(int dac_fd)
{
    if (dac_fd == -1) {
        printf("dac_fd invalid\n");
        return -1;
    }

    if (ioctl(dac_fd, 0x50e3, 0) < 0) {
        printf("dac ioctl set RSTBUF failed, error:%s\n", strerror(errno));
        return -1;
    }

    return 0;
}

int osal_ao_start_playing(int dac_fd)
{
    if (dac_fd == -1) {
        printf("dac_fd invalid\n");
        return -1;
    }

    if (ioctl(dac_fd, 0x50e1, 0) == 0)
        return 0;

    printf("send IOC_RESUME failed, error:%s\n", strerror(errno));
    return -1;
}

int osal_ao_set_gain(int dac_fd, unsigned int gain)
{
    uint32_t value;
    if (dac_fd == -1) {
        printf("dac_fd invalid\n");
        return -1;
    }
    if (gain > 6) {
        printf("gain is invalid, gain =%d\n", gain);
        return -1;
    }
    value = gain ? gain - 1 : 0;
    if (ioctl(dac_fd, 0x40045030, &value) < 0) {
        printf("dac ioctl set gain failed, error:%s\n", strerror(errno));
        return -1;
    }
    return 0;
}

int osal_ao_get_gain(int dac_fd, unsigned int *gain)
{
    uint32_t value = 0;

    if (dac_fd == -1) {
        printf("dac_fd invalid\n");
        return -1;
    }
    if (!gain) {
        printf("gain is NULL\n");
        return -1;
    }
    if (ioctl(dac_fd, 0x80045030, &value) < 0) {
        printf("dac get gain failed, error:%s\n", strerror(errno));
        return -1;
    }
    if (value > 5) {
        printf("dac get gain invalid\n");
        return -1;
    }
    *gain = value + 1;
    printf("dac get gain: %x\n", value);
    return 0;
}

int osal_ao_enable_speaker(int dac_fd, unsigned int enable)
{
    if (dac_fd == -1) {
        printf("dac_fd invalid\n");
        return -1;
    }

    if (enable > 1) {
        printf("enable invalid, enable=%d\n", enable);
        return -1;
    }

    if (ioctl(dac_fd, 0x40045081UL, &enable) == 0)
        return 0;

    printf("dac ioctl IOC_SET_SPEAKER failed, error:%s\n", strerror(errno));
    return -1;
}

int osal_ao_get_buf_status(int dac_fd, void *buf_status)
{
    if (dac_fd == -1) {
        printf("dac_fd invalid\n");
        return -1;
    }
    if (buf_status == NULL) {
        printf("buf_status is NULL\n");
        return -1;
    }

    if (ioctl(dac_fd, 0x801050e7UL, buf_status) < 0) {
        printf("dac ioctl IOC_GET_BUF_STATUS failed, error:%s\n",
               strerror(errno));
        return -1;
    }

    return 0;
}

int osal_ao_write_data(int dac_fd, const void *data, int data_len,
                       int *written_len)
{
    ssize_t written;

    if (dac_fd == -1) {
        printf("dac_fd invalid\n");
        return -1;
    }
    if (data == NULL) {
        printf("data is NULL\n");
        return -1;
    }
    if (data_len < 0) {
        printf("data_len invalid, data_len=%d\n", data_len);
        return -1;
    }

    written = write(dac_fd, data, (size_t)data_len);
    *written_len = (int)written;
    return written < 0 ? -1 : 0;
}

int osal_ao_close(int dac_fd)
{
    if (dac_fd == -1) {
        printf("dac_fd invalid\n");
        return -1;
    }

    if (close(dac_fd) == 0)
        return 0;

    printf("close dac failed, error:%s\n", strerror(errno));
    return -1;
}

int osal_ao_get_source(int dac_fd, unsigned int *source)
{
    int ret;
    unsigned int value;

    if (dac_fd == -1) {
        printf("dac_fd invalid\n");
        return -1;
    }

    ret = ioctl(dac_fd, 0x80045010UL, &value);
    if (ret < 0) {
        printf("dac ioctl set source failed, error:%s\n", strerror(errno));
        return -1;
    }

    *source = value;
    return 0;
}

int osal_ao_get_dac_actual_rate(int dac_fd, unsigned int *sample_rate)
{
    if (dac_fd < 0) {
        printf("dac_fd invalid\n");
        return -1;
    }
    if (sample_rate == NULL) {
        printf("error, sr is NULL.\n");
        return -1;
    }

    if (ioctl(dac_fd, 0x800450eaUL, sample_rate) < 0) {
        printf("send IOC_GET_ACT_RATE failed, errno:%s\n", strerror(errno));
        return -1;
    }

    return 0;
}

int osal_ao_clear_buffer(int dac_fd)
{
    if (dac_fd == -1) {
        printf("s32DacFd invalid\n");
        return -1;
    }

    if (ioctl(dac_fd, 0x50e3, 0) < 0) {
        printf("dac ioctl set RSTBUF failed, error:%s\n", strerror(errno));
        return -1;
    }

    return 0;
}

int osal_ao_get_spk_info(int dac_fd, uint32_t *spk_info)
{
    if (dac_fd < 0) {
        printf("s32DacFd invalid\n");
        return -1;
    }

    *spk_info = 1;
    return 0;
}

