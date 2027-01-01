// SPDX-License-Identifier: MIT
/* libplat_isp_sdk/ak_isp_sdk_av130.c: reconstructed from the machine code of Anyka's AK3918AV130
 * libplat_isp_sdk, which is published without its source.
 */
#include <stddef.h>
#include <stdio.h>
#include <sys/mman.h>
#include <errno.h>
#include <string.h>
#include <sys/ioctl.h>
#include <linux/videodev2.h>
#include <fcntl.h>
#include <unistd.h>

void *AK_ISP_mmap(int dev, size_t len);
int isp_sdk_ioctl(int index, unsigned int command, void *arg);
int pp_set_osd_ioctl(int index, int arg2, unsigned int command, void *arg);
int AK_ISP_sdk_init(int dev);
int AK_ISP_sdk_exit(unsigned int dev);
int AK_ISP_set_ae_init_info(int index, void *arg);
int AK_ISP_get_sensor_ae_info(int index, void *arg);
int AK_ISP_set_rgb2yuv_attr(int index, void *arg);
int AK_ISP_get_rgb2yuv_attr(int index, void *arg);
int AK_ISP_set_wdr_attr(int index, void *arg);
int AK_ISP_get_wdr_attr(int index, void *arg);
int AK_ISP_set_3d_nr_ref_attr(int index, void *arg);
int AK_ISP_get_3d_nr_ref_attr(int index, void *arg);
int AK_ISP_set_main_chan_mask_area(int index, void *arg);
int AK_ISP_get_main_chan_mask_area(int index, void *arg);
int AK_ISP_set_sub_chan_mask_area(int index, void *arg);
int AK_ISP_get_sub_chan_mask_area(int index, void *arg);
int AK_ISP_set_main_mask_color(int index, void *arg);
int AK_ISP_get_main_mask_color(int index, void *arg);
int AK_ISP_set_sub_mask_color(int index, void *arg);
int AK_ISP_get_sub_mask_color(int index, void *arg);
int AK_ISP_set_main_chan_draw_area(int index, void *arg);
int AK_ISP_get_main_chan_draw_area(int index, void *arg);
int AK_ISP_set_sub_chan_draw_area(int index, void *arg);
int AK_ISP_get_sub_chan_draw_area(int index, void *arg);
int AK_ISP_set_main_chan_draw_info(int index, void *arg);
int AK_ISP_get_main_chan_draw_info(int index, void *arg);
int AK_ISP_set_sub_chan_draw_info(int index, void *arg);
int AK_ISP_get_sub_chan_draw_info(int index, void *arg);
int Ak_ISP_Sensor_Set_Reg(int index, void *arg);
int Ak_ISP_Sensor_Get_Reg(int index, void *arg);
int Ak_ISP_Set_User_Params(int index, void *arg);
int Ak_ISP_Set_OSD_Params(int index, int arg2, void *arg);
int Ak_ISP_Set_Flip_Mirror(int index, void *arg);
int Ak_ISP_Set_Ae_Suspend(int index, int flag);

extern int g_isp_fd[4];
extern const char *AK_ISP_get_version(void);
extern int isp_sdk_ioctl(int index, unsigned int command, void *arg);
extern int pp_set_osd_ioctl(int index, int arg2, unsigned int command, void *arg);

/* SDK ak_isp_sdk_av130.o .data+0x0 (16 bytes): one descriptor per device, -1 when closed. */
int g_isp_fd[4] = { -1, -1, -1, -1 };

/*
 * Maps len bytes of the ISP parameter node of device index dev, read/write
 * and shared, at offset 0. Returns NULL when the node is not open (fd < 0),
 * prints a message and returns NULL when mmap() fails, else the mapping.
 * The device index is not range checked (stock does not check it either).
 */
void *AK_ISP_mmap(int dev, size_t len)
{
	void *addr;
	int fd;

	fd = g_isp_fd[dev];
	if (fd < 0)
		return NULL;

	addr = mmap(NULL, len, PROT_READ | PROT_WRITE, MAP_SHARED, fd, 0);
	if (addr == MAP_FAILED) {
		printf("mmap isp 3dnr buf failed . \n");
		addr = NULL;
	}

	return addr;
}

/*
 * Passes a private command and its argument to the ISP parameter node of the
 * given device through VIDIOC_S_PARM.
 *
 * Returns 0 on success, 1 when arg is NULL (allowed only for
 * AK_ISP_SET_AE_SUSPEND), 2 when the node is not open, else the ioctl() result.
 * The device index is not range checked.
 */
int isp_sdk_ioctl(int index, unsigned int command, void *arg)
{
	struct v4l2_streamparm parm;
	int ret;

	memset(&parm, 0, sizeof(parm));

	/* 0x80044984: AK_ISP_SET_AE_SUSPEND */
	if (!arg && command != _IOR('I', 132, int))
		return 1;

	if (g_isp_fd[index] < 0)
		return 2;

	memset(&parm, 0, sizeof(parm));
	parm.type = V4L2_BUF_TYPE_VIDEO_CAPTURE;
	parm.parm.capture.capability = command;
	parm.parm.capture.capturemode = (__u32)arg;

	ret = ioctl(g_isp_fd[index], VIDIOC_S_PARM, &parm);
	if (ret)
		printf("cmd=0x%X, err:%d, estr:%s\n", command, errno,
		       strerror(errno));

	return ret;
}

/*
 * Same body as isp_sdk_ioctl(), with an extra second argument that is not used.
 *
 * Returns 0 on success, 1 when arg is NULL (allowed only for
 * AK_ISP_SET_AE_SUSPEND), 2 when the node is not open, else the ioctl() result.
 * The device index is not range checked.
 */
int pp_set_osd_ioctl(int index, int arg2, unsigned int command, void *arg)
{
	struct v4l2_streamparm parm;
	int ret;

	(void)arg2;

	memset(&parm, 0, sizeof(parm));

	/* 0x80044984: AK_ISP_SET_AE_SUSPEND */
	if (!arg && command != _IOR('I', 132, int))
		return 1;

	if (g_isp_fd[index] < 0)
		return 2;

	memset(&parm, 0, sizeof(parm));
	parm.type = V4L2_BUF_TYPE_VIDEO_CAPTURE;
	parm.parm.capture.capability = command;
	parm.parm.capture.capturemode = (__u32)arg;

	ret = ioctl(g_isp_fd[index], VIDIOC_S_PARM, &parm);
	if (ret)
		printf("cmd=0x%X, err:%d, estr:%s\n", command, errno,
		       strerror(errno));

	return ret;
}

/*
 * Opens the ISP parameter node of device 0..3 into g_isp_fd[] and marks it
 * close-on-exec. Returns 0, or -1 on a bad device number or a failed open.
 */
int AK_ISP_sdk_init(int dev)
{
	char dev_name[100];

	printf("ispsdk_lib version:%s \n", AK_ISP_get_version());

	if (dev < 0 || dev > 3) {
		printf("dev no:%d invalid\n", dev);
		return -1;
	}

	memset(dev_name, 0, sizeof(dev_name));
	if (dev == 0)
		sprintf(dev_name, "%s", "/dev/isp-param-0");
	else if (dev == 1)
		sprintf(dev_name, "%s", "/dev/isp-param-1");
	else if (dev == 2)
		sprintf(dev_name, "%s", "/dev/isp-param-2");
	else
		sprintf(dev_name, "%s", "/dev/isp-param-3");

	printf("open isp dev: %s\n", dev_name);

	g_isp_fd[dev] = open(dev_name, O_RDWR);
	if (g_isp_fd[dev] < 0) {
		printf("open %s fail, err:%d, estr:%s\n", dev_name, errno,
		       strerror(errno));
		return -1;
	}

	fcntl(g_isp_fd[dev], F_SETFD, FD_CLOEXEC);
	printf("--- %s g_isp_fd[%d]=%d ---\n", __func__, dev, g_isp_fd[dev]);

	return 0;
}

/*
 * Closes the ISP parameter node of device dev (0..3) and marks its slot in
 * g_isp_fd[] as closed (-1). Returns 0 when the slot was closed or was
 * already closed, -1 for a bad device number.
 */
int AK_ISP_sdk_exit(unsigned int dev)
{
	if (dev > 3) {
		printf("dev no:%d invalid\n", dev);
		return -1;
	}

	printf("--- %s g_isp_fd[%d]=%d closed ---\n", __func__, dev,
	       g_isp_fd[dev]);

	if (g_isp_fd[dev] == -1)
		return 0;

	close(g_isp_fd[dev]);
	g_isp_fd[dev] = -1;

	return 0;
}

int AK_ISP_set_ae_init_info(int index, void *arg)
{
	return isp_sdk_ioctl(index, 0x40044980, arg);
}

int AK_ISP_get_sensor_ae_info(int index, void *arg)
{
	return isp_sdk_ioctl(index, 0x40044981, arg);
}

int AK_ISP_set_rgb2yuv_attr(int index, void *arg)
{
	return isp_sdk_ioctl(index, 0x4004493f, arg);
}

int AK_ISP_get_rgb2yuv_attr(int index, void *arg)
{
	return isp_sdk_ioctl(index, 0x80044940, arg);
}

int AK_ISP_set_wdr_attr(int index, void *arg)
{
	return isp_sdk_ioctl(index, 0x4004491b, arg);
}

int AK_ISP_get_wdr_attr(int index, void *arg)
{
	return isp_sdk_ioctl(index, 0x8004491c, arg);
}

int AK_ISP_set_3d_nr_ref_attr(int index, void *arg)
{
	return isp_sdk_ioctl(index, 0x40044967, arg);
}

int AK_ISP_get_3d_nr_ref_attr(int index, void *arg)
{
	return isp_sdk_ioctl(index, 0x80044968, arg);
}

int AK_ISP_set_main_chan_mask_area(int index, void *arg)
{
	return isp_sdk_ioctl(index, 0x4004495a, arg);
}

int AK_ISP_get_main_chan_mask_area(int index, void *arg)
{
	return isp_sdk_ioctl(index, 0x8004495b, arg);
}

int AK_ISP_set_sub_chan_mask_area(int index, void *arg)
{
	return isp_sdk_ioctl(index, 0x40044965, arg);
}

int AK_ISP_get_sub_chan_mask_area(int index, void *arg)
{
	return isp_sdk_ioctl(index, 0x80044966, arg);
}

int AK_ISP_set_main_mask_color(int index, void *arg)
{
	return isp_sdk_ioctl(index, 0x80044992, arg);
}

int AK_ISP_get_main_mask_color(int index, void *arg)
{
	return isp_sdk_ioctl(index, 0x80044993, arg);
}

int AK_ISP_set_sub_mask_color(int index, void *arg)
{
	return isp_sdk_ioctl(index, 0x80044994, arg);
}

int AK_ISP_get_sub_mask_color(int index, void *arg)
{
	return isp_sdk_ioctl(index, 0x80044995, arg);
}

int AK_ISP_set_main_chan_draw_area(int index, void *arg)
{
	return isp_sdk_ioctl(index, 0x80044996, arg);
}

int AK_ISP_get_main_chan_draw_area(int index, void *arg)
{
	return isp_sdk_ioctl(index, 0x80044997, arg);
}

int AK_ISP_set_sub_chan_draw_area(int index, void *arg)
{
	return isp_sdk_ioctl(index, 0x80044998, arg);
}

int AK_ISP_get_sub_chan_draw_area(int index, void *arg)
{
	return isp_sdk_ioctl(index, 0x80044999, arg);
}

int AK_ISP_set_main_chan_draw_info(int index, void *arg)
{
	return isp_sdk_ioctl(index, 0x8004499a, arg);
}

int AK_ISP_get_main_chan_draw_info(int index, void *arg)
{
	return isp_sdk_ioctl(index, 0x8004499b, arg);
}

int AK_ISP_set_sub_chan_draw_info(int index, void *arg)
{
	return isp_sdk_ioctl(index, 0x8004499c, arg);
}

int AK_ISP_get_sub_chan_draw_info(int index, void *arg)
{
	return isp_sdk_ioctl(index, 0x8004499d, arg);
}

int Ak_ISP_Sensor_Set_Reg(int index, void *arg)
{
	return isp_sdk_ioctl(index, 0x4004496b, arg);
}

int Ak_ISP_Sensor_Get_Reg(int index, void *arg)
{
	return isp_sdk_ioctl(index, 0x8004496c, arg);
}

int Ak_ISP_Set_User_Params(int index, void *arg)
{
	return isp_sdk_ioctl(index, 0x4004496d, arg);
}

/* Tail call: the third argument (r2) is moved to r3 as the ioctl argument,
 * and the command 0x4004496d is loaded into r2. */
int Ak_ISP_Set_OSD_Params(int index, int arg2, void *arg)
{
	return pp_set_osd_ioctl(index, arg2, 0x4004496d, arg);
}

int Ak_ISP_Set_Flip_Mirror(int index, void *arg)
{
	return isp_sdk_ioctl(index, 0x40044979, arg);
}

/* The flag (0 or 1) is passed by value in place of the argument pointer, which
 * is why isp_sdk_ioctl() accepts NULL for this command only. */
int Ak_ISP_Set_Ae_Suspend(int index, int flag)
{
	return isp_sdk_ioctl(index, 0x80044984, (void *)flag);
}

