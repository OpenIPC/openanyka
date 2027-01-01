// SPDX-License-Identifier: MIT
/* libplat_osal/osal_ai.c: reconstructed from the machine code of Anyka's AK3918AV130
 * libplat_osal, which is published without its source.
 */
#include <errno.h>
#include <fcntl.h>
#include <stdio.h>
#include <string.h>
#include <unistd.h>
#include <sys/ioctl.h>
#include <stdint.h>

int osal_ai_open(int dev_id, int *adc_fd);
int osal_ai_set_source(int fd, int source);
int osal_ai_get_source(int fd, int *source);
int osal_ai_reset_buf(int fd);
int osal_ai_set_gain(int fd, unsigned int gain);
int osal_ai_get_gain(int fd, int *gain);
int osal_ai_set_param(int fd, void *dev_pars);
int osal_ai_set_mute(int fd);
int osal_ai_get_pcm_timer(int fd, uint64_t *dev_ts);
int osal_ai_read(int fd, void *data, int data_len, int *read_len);
int osal_ai_close(int fd);
int osal_ai_capture_resume(int fd);
int osal_ai_get_adc_actual_rate(int fd, int *sample_rate);
int osal_ai_get_mic_info(int fd, int *mic_info);
int osal_ai_get_digital_gain(int ai_fd, int *enable, int *gain);
int osal_ai_set_digital_gain(int ai_fd, int enable, int gain);

int osal_ai_open(int dev_id, int *adc_fd)
{
    char path[30];
    if (!adc_fd) {
        printf("adc_fd is NULL\n");
        return -1;
    }
    memset(path, 0, sizeof(path));
    switch (dev_id) {
    case 0: strcpy(path, "/dev/pcmC0D0c"); break;
    case 1: strcpy(path, "/dev/pcmC2D0c"); break;
    case 2: strcpy(path, "/dev/pcmC1D0c"); break;
    case 3: strcpy(path, "/dev/pcmC1D1c"); break;
    default:
        printf("dev_id error! dev_id = %d\n", dev_id);
        return -1;
    }
    *adc_fd = open(path, O_RDONLY);
    if (*adc_fd == -1) {
        printf("open %s failed, error: %s\n", path, strerror(errno));
        return -1;
    }
    if (fcntl(*adc_fd, F_SETFD, FD_CLOEXEC) < 0) {
        close(*adc_fd);
        *adc_fd = -1;
        printf("fcntl %s failed, error: %s\n", path, strerror(errno));
        return -1;
    }
    return 0;
}

int osal_ai_set_source(int fd, int source)
{
	if (fd == -1) {
		printf("adc_fd invalid\n");
		return -1;
	}
	if (ioctl(fd, 0x40045010, &source) < 0) {
		printf("adc ioctl set sources failed, error:%s\n", strerror(errno));
		return -1;
	}
	return 0;
}

int osal_ai_get_source(int fd, int *source)
{
	int value = 0;

	if (fd == -1) {
		printf("adc_fd invalid\n");
		return -1;
	}
	if (source == NULL) {
		printf("dev_source is NULL\n");
		return -1;
	}
	if (ioctl(fd, 0x80045010, &value) < 0) {
		printf("adc get sources failed, error:%s\n", strerror(errno));
		return -1;
	}
	*source = value;
	return 0;
}

int osal_ai_reset_buf(int fd)
{
	if (fd == -1) {
		printf("adc_fd invalid\n");
		return -1;
	}
	if (ioctl(fd, 0x50e3, -1) == 0)
		return 0;
	printf("set RSTBUF failed, error:%s\n", strerror(errno));
	return -1;
}

int osal_ai_set_gain(int fd, unsigned int gain)
{
    unsigned int device_gain;

    if (fd == -1) {
        printf("adc_fd invalid\n");
        return -1;
    }
    if (gain > 8) {
        printf("gain invalid, gain=%d\n", gain);
        return -1;
    }
    printf("set DEV volume %d\n", gain);
    device_gain = gain ? gain - 1 : 0;
    if (ioctl(fd, 0x40045030, &device_gain) < 0) {
        printf("adc ioctl set gain failed, error:%s\n", strerror(errno));
        return -1;
    }
    return 0;
}

int osal_ai_get_gain(int fd, int *gain)
{
	unsigned int value = 0;

	if (fd == -1) {
		printf("adc_fd invalid\n");
		return -1;
	}
	*gain = -1;
	if (ioctl(fd, 0x80045030, &value) < 0) {
		printf("adc get gain failed, error:%s\n", strerror(errno));
		return -1;
	}
	if (value > 7) {
		printf("adc get gain invalid, gain:%d\n", value);
		return -1;
	}
	printf("adc get gain: %x\n", value);
	*gain = value + 1;
	return 0;
}

int osal_ai_set_param(int fd, void *dev_pars)
{
	if (fd == -1) {
		printf("adc_fd invalid\n");
		return -1;
	}
	if (dev_pars == NULL) {
		printf("dev_pars is NULL\n");
		return -1;
	}
	if (ioctl(fd, 0x401c50e0, dev_pars) < 0) {
		printf("send IOC_PREPARE failed, error:%s\n", strerror(errno));
		return -1;
	}
	return 0;
}

int osal_ai_set_mute(int fd)
{
	int mute = 0;
	if (fd == -1) {
		printf("adc_fd invalid\n");
		return -1;
	}
	if (ioctl(fd, 0x40045010, &mute) == 0)
		return 0;
	printf("ADC ioctl set MUTE failed, error:%s\n", strerror(errno));
	return -1;
}

int osal_ai_get_pcm_timer(int fd, uint64_t *dev_ts)
{
	uint64_t value = 0;

	if (fd == -1) {
		printf("adc_fd invalid\n");
		return -1;
	}
	if (dev_ts == NULL) {
		printf("dev_ts is NULL\n");
		return -1;
	}
	if (ioctl(fd, 0x800850e6, &value) != 0) {
		printf("adc ioctl IOC_GETTIMER failed, error:%s\n", strerror(errno));
		return -1;
	}
	*dev_ts = value;
	return 0;
}

int osal_ai_read(int fd, void *data, int data_len, int *read_len)
{
	int result;

	if (fd == -1) {
		printf("adc_fd invalid\n");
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
	result = (int)read(fd, data, (size_t)data_len);
	if (result <= 0)
		return -1;
	*read_len = result;
	return 0;
}

int osal_ai_close(int fd)
{
	if (fd == -1) {
		printf("adc_fd invalid\n");
		return -1;
	}
	if (close(fd) == 0)
		return 0;
	printf("close adc failed, error:%s\n", strerror(errno));
	return -1;
}

int osal_ai_capture_resume(int fd)
{
	if (fd == -1) {
		printf("adc_fd invalid\n");
		return -1;
	}
	if (ioctl(fd, 0x50e1, 0) >= 0)
		return 0;
	printf("send IOC_RESUME failed, error:%s\n", strerror(errno));
	return -1;
}

int osal_ai_get_adc_actual_rate(int fd, int *sample_rate)
{
	if (fd < 0) {
		printf("adc_fd invalid\n");
		return -1;
	}
	if (sample_rate == NULL) {
		printf("error, sr is NULL.\n");
		return -1;
	}
	if (ioctl(fd, 0x800450ea, sample_rate) < 0) {
		printf("send IOC_GET_ACT_RATE failed, errno:%s\n", strerror(errno));
		return -1;
	}
	return 0;
}

int osal_ai_get_mic_info(int fd, int *mic_info)
{
	(void)fd;
	*mic_info = 1;
	return 0;
}

/* Stub in stock; callers pass these three arguments. */
int osal_ai_get_digital_gain(int ai_fd, int *enable, int *gain)
{
	return 0;
}

/* Stub in stock; callers pass these three arguments. */
int osal_ai_set_digital_gain(int ai_fd, int enable, int gain)
{
	return 0;
}

