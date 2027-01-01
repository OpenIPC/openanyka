// SPDX-License-Identifier: MIT
/* libplat_vi/vi_dev.c: reconstructed from the machine code of Anyka's AK3918AV130
 * libplat_vi, which is published without its source.
 */
#include <stddef.h>
#include <stdint.h>
#include "ak_common.h"
#include "ak_thread.h"
#include "list.h"
#include <errno.h>
#include <sys/ioctl.h>
#include "ak_mem.h"
#include "ak_log.h"
#include <fcntl.h>
#include <string.h>
#include <sys/stat.h>
#include <unistd.h>
#include <stdio.h>
#include <linux/videodev2.h>
#include <sys/mman.h>
#include <sys/select.h>
#include "ak_vi.h"

/* __func__ of the two queueing helpers that stock inlined here. */
#define QBUF_FUNC "set_v4l2_qbuf"
#define TD_QBUF_FUNC "set_td_v4l2_qbuf"
/* __func__ of the helpers that stock inlined here. */
#define SET_DATA_FUNC "set_data_buffer"
#define SET_SIZE_FUNC "set_buffer_size"
#define MALLOC_FUNC "malloc_capture_buffers"
/* __func__ of the release helper that stock inlined here. */
#define RELEASE_FUNC "release_data_buf"

/* One mmap()ed capture buffer. */
struct buffer {
	void *start;
	size_t length;
};
struct frame_entry {
	void *frame;
	struct list_head list;
};
/* The extra word at +0xc is set to 1 when the entry is queued. */
struct queued_frame_entry {
	struct frame_entry entry;
	int queued;
};
/* The private 0x28-byte result consumed by ak_vi_get_frame_ex. */
struct vi_dev_frame {
	void *v4l2;
	uint32_t field_04;
	unsigned long long ts;
	void *data;
	long seq_no;
	struct ak_timeval os_time;
	uint32_t sequence;
	uint32_t bytesused;
};

static int xioctl(int fd, unsigned long request, void *arg);
static int free_frame_buf(void **frame_buf);
int vi_dev_get_sensor_crop(int dev_id, int *width, int *height);
int vi_dev_open_td_chn(int chn);
void vi_dev_close_td_chn(int chn);
int vi_dev_open(int dev);
void vi_dev_close(int dev);
int vi_dev_set_crop_attr(int dev_id, int left, int top, int width, int height);
int vi_dev_set_interface_mode(int dev_id, int mode);
int vi_dev_set_frame_rate(int dev_id, int frame_rate);
int vi_dev_set_chn_buf_size(int chn_id, int buf_size);
int vi_dev_set_chn_stitch_mode(int chn_id, int stitch_mode, int stitch_index, int stitch_num, int stitch_id);
int vi_dev_release_chn_buffer(int chn_id);
int vi_dev_set_chn_mode(int chn_id, int mode, int slice_num, int frame_depth);
int vi_dev_reset_chn_crop(int chn, int left, int top, int width, int height, int step);
int vi_dev_set_chn_crop(int chn, int left, int top, int width, int height);
int vi_dev_set_chn_enable(int chn_id);
int vi_dev_set_chn_res(int chn_id, int width, int height, int format);
int vi_dev_get_chn_res(int chn, int *res);
int vi_dev_get_raw_data(int chn_id);
int vi_dev_get_raw_flag(void);
int vi_dev_td_chn_capture_on(int dev_id, int chn_id, int arg3, int buf_size, int buf_count);
int vi_dev_td_chn_capture_off(int dev_id, int chn_id, int op, int count);
int vi_dev_set_chn_status(int dev_id, int chn_id, int status, int buf_count);
int vi_dev_capture_on(int dev_id, int chn, int op, int size, int count);
int vi_dev_capture_off(int dev_id, int chn_id, int op, int count);
int vi_dev_release_frame_by_ispframe(int dev_id, int chn_id, void *isp_frame);
int vi_dev_release_frame(int dev, int chn, void *frame);
int vi_dev_get_frame(int dev_id, int chn_id, void *frame_ptr);
int isp_sensor_ioctl(int dev, unsigned int cmd, void *arg);
int vi_dev_get_sensor_id(unsigned int dev, unsigned int *sensor_id);
int vi_dev_load_sensor_conf(int dev, void *arg);
int vi_dev_get_exptime_for_fps(int fps, int *exptime);
int vi_dev_get_y_data(int dev_id, int chn, struct crop_info *rect, unsigned char *buf, unsigned int buf_len);
static void raw_data_save(const void *buf, int len);

static int raw_ready_flag;
static ak_mutex_t td_isp_frame_list_lock[4];
static ak_mutex_t isp_frame_list_lock[8];
static struct buffer *td_buffers[4];
static uint32_t td_v4l2_buf[4][17];
static struct buffer *buffers[8];
static uint32_t v4l2_buf[8][0x44 / 4];
static struct ak_timeval frame_tv_start;
static uint32_t frame_ptr_seq_no[12];
static int drop_isp_frame;
static struct ak_timeval frame_tv_end;
extern int video_fd[8];
static int xioctl(int fd, unsigned long request, void *arg);
static const char *const dev_name[8];
extern int g_sensor_fd[4];
extern struct list_head td_v4l2_frame_list[4];
static int free_frame_buf(void **frame_buf);
extern int vi_dev_release_chn_buffer(int chn_id);
extern int vi_dev_td_chn_capture_on(int dev_id, int chn, int op, int size,
				    int count);
extern struct list_head v4l2_frame_list[8];
extern int vi_dev_td_chn_capture_off(int dev_id, int chn_id, int op, int count);
extern int ak_mem_dma_dec_extra_addr(void *vaddr);
extern int ak_mem_dma_add_extra_addr(void *vaddr, unsigned long paddr);
extern int vi_dev_release_frame(int dev, int chn, void *frame);
extern int vi_get_3dnr_buf(int dev_id);
static void raw_data_save(const void *buf, int len);
extern int isp_sensor_ioctl(int dev, unsigned int cmd, void *arg);
extern int isp_sensor_ioctl(int index, unsigned int command, void *arg2);

/* SDK vi_dev.o .rodata+0x38: two video nodes per device. */
static const char *const dev_name[8] = {
	"/dev/video-0-0", "/dev/video-0-1",
	"/dev/video-1-0", "/dev/video-1-1",
	"/dev/video-2-0", "/dev/video-2-1",
	"/dev/video-3-0", "/dev/video-3-1",
};
/*
 * SDK vi_dev.o .data. The order matters: video_fd is read with channel numbers up
 * to 19 and g_sensor_fd with device 4, and both then end in td_v4l2_frame_list.
 * Two things keep it. td_video_fd is a structure, so that the merger leaves no
 * earlier declaration of it, which would move it to the front. The section
 * attribute keeps the lists, which hold pointers, out of .data.rel.
 */
int video_fd[8] = { -1, -1, -1, -1, -1, -1, -1, -1 };
static struct {
	int fd[4];
} td_video_fd = { { -1, -1, -1, -1 } };
int g_sensor_fd[4] = { -1, -1, -1, -1 };
__attribute__((section(".data"))) struct list_head td_v4l2_frame_list[4] = {
	LIST_HEAD_INIT(td_v4l2_frame_list[0]),
	LIST_HEAD_INIT(td_v4l2_frame_list[1]),
	LIST_HEAD_INIT(td_v4l2_frame_list[2]),
	LIST_HEAD_INIT(td_v4l2_frame_list[3]),
};
__attribute__((section(".data"))) struct list_head v4l2_frame_list[8] = {
	LIST_HEAD_INIT(v4l2_frame_list[0]), LIST_HEAD_INIT(v4l2_frame_list[1]),
	LIST_HEAD_INIT(v4l2_frame_list[2]), LIST_HEAD_INIT(v4l2_frame_list[3]),
	LIST_HEAD_INIT(v4l2_frame_list[4]), LIST_HEAD_INIT(v4l2_frame_list[5]),
	LIST_HEAD_INIT(v4l2_frame_list[6]), LIST_HEAD_INIT(v4l2_frame_list[7]),
};
static int raw_ready_flag;
static ak_mutex_t td_isp_frame_list_lock[4];
static ak_mutex_t isp_frame_list_lock[8];
static struct buffer *td_buffers[4];
static uint32_t td_v4l2_buf[4][17];
/* vendor v4l2_buffer, 0x44 bytes each */
static struct buffer *buffers[8];
static uint32_t v4l2_buf[8][0x44 / 4];
static struct ak_timeval frame_tv_start;
static uint32_t frame_ptr_seq_no[12];
/* channels 0..7, then 16..19 */
static int drop_isp_frame;
static struct ak_timeval frame_tv_end;

/*
 * ioctl wrapper that restarts the call while it fails with EINTR.
 * Stock loop: call ioctl(); if it returned -1 and errno == EINTR (4),
 * retry; any other result (or other errno) returns -1 from the loop.
 */
static int xioctl(int fd, unsigned long request, void *arg)
{
	int ret;

	do {
		ret = ioctl(fd, request, arg);
		if (ret != -1)
			return ret;
	} while (errno == EINTR);

	return -1;
}

/* Frees *frame_buf if set, clears it, then frees the frame_buf pointer itself. */
static int free_frame_buf(void **frame_buf)
{
	if (frame_buf == NULL)
		return 0;
	if (*frame_buf != NULL) {
		ak_mem_free(*frame_buf);
		*frame_buf = NULL;
	}
	/* stock tail-calls ak_mem_free(frame_buf); its result is r0 */
	return ak_mem_free(frame_buf);
}

int vi_dev_get_sensor_crop(int dev_id, int *width, int *height)
{
	/*
	 * struct v4l2_cropcap, 44 bytes: type @0, bounds.left @4,
	 * bounds.top @8, bounds.width @12, bounds.height @16.
	 */
	uint32_t cropcap[11];
	int ret;

	cropcap[0] = 1;		/* V4L2_BUF_TYPE_VIDEO_CAPTURE */
	/* video_fd entries are read with a stride of 8 bytes. */
	ret = xioctl(video_fd[dev_id * 2], 0xc02c563a, cropcap);
	if (ret == 0 && cropcap[4] != 0) {
		*width = cropcap[3];
		*height = cropcap[4];
		ret = 0;
	} else {
		ret = -1;
	}
	ak_print(7, 4, "%s %d, ret:%d, w:%d, h:%d\n",
		 __func__, 0xa6, ret, *width, *height);
	return ret;
}

int vi_dev_open_td_chn(int chn)
{
	struct stat st;
	const char *dev_path;
	int idx;
	int fd;

	ak_print(7, 3, "[%s:%d] vi third chn device open CHN%d!\n",
		 __func__, 0xb2, chn);

	if (chn == 0x11) {
		idx = 1;
		dev_path = "/dev/video-1-2";
	} else if (chn == 0x12) {
		idx = 2;
		dev_path = "/dev/video-2-2";
	} else if (chn == 0x13) {
		idx = 3;
		dev_path = "/dev/video-3-2";
	} else {
		idx = 0;
		dev_path = "/dev/video-0-2";
	}

	if (stat(dev_path, &st) == -1) {
		ak_print(7, 1, "[%s:%d] Cannot identify '%s': %s\n",
			 __func__, 0xbe, dev_path, strerror(errno));
		return -1;
	}
	if (!S_ISCHR(st.st_mode)) {
		ak_print(7, 3, "[%s:%d] %s is no device\n",
			 __func__, 0xc3, dev_path);
		return -1;
	}

	fd = open(dev_path, O_RDWR | O_NONBLOCK, 0);
	td_video_fd.fd[idx] = fd;
	if (fd == -1) {
		ak_print(7, 1, "[%s:%d] Cannot open '%s': %s\n",
			 __func__, 0xca, dev_path, strerror(errno));
		return -1;
	}
	if (fcntl(fd, F_SETFD, FD_CLOEXEC) == -1) {
		/* The fd is left open in td_video_fd on this path. */
		ak_print(7, 3, "[%s:%d] fcntl: %s\n",
			 __func__, 0xd0, strerror(errno));
		return -1;
	}

	ak_thread_mutex_init(&td_isp_frame_list_lock[idx], NULL);
	return 0;
}

void vi_dev_close_td_chn(int chn)
{
	int idx;

	if (chn == 0x11)
		idx = 1;
	else if (chn == 0x12)
		idx = 2;
	else if (chn == 0x13)
		idx = 3;
	else
		idx = 0;

	if (td_video_fd.fd[idx] != -1) {
		close(td_video_fd.fd[idx]);
		td_video_fd.fd[idx] = -1;
	}
	ak_thread_mutex_destroy(&td_isp_frame_list_lock[idx]);
}

int vi_dev_open(int dev)
{
	char sensor_name[100];
	struct stat st;
	const char *name;
	int fd;
	int i;

	ak_print(7, 3, "[%s:%d] vi device open DEV%d!\n", __func__, 0xf8, dev);
	memset(sensor_name, 0, 100);

	if (dev == 0)
		sprintf(sensor_name, "%s", "/dev/v4l-subdev0");
	else if (dev == 1)
		sprintf(sensor_name, "%s", "/dev/v4l-subdev1");
	else
		sprintf(sensor_name, "%s", dev == 2 ? "/dev/v4l-subdev2"
						    : "/dev/v4l-subdev3");

	ak_print(7, 3, "[%s:%d] open sensor dev: %s\n",
		 __func__, 0x10d, sensor_name);

	fd = ak_open(sensor_name, O_RDWR);
	g_sensor_fd[dev] = fd;
	if (fd < 0) {
		int err = errno;

		ak_print(7, 1, "[%s:%d] open %s fail, err:%d, estr:%s\n",
			 __func__, 0x113, sensor_name, err, strerror(err));
		return -1;
	}
	ak_print(7, 3, "[%s:%d] --- %s g_sensor_fd[%d]=%d ---\n",
		 __func__, 0x117, __func__, dev, fd);

	for (i = 0; i < 2; i++) {
		name = dev_name[dev * 2 + i];

		if (stat(name, &st) == -1) {
			ak_print(7, 1, "[%s:%d] Cannot identify '%s': %s\n",
				 __func__, 0x120, name, strerror(errno));
			goto fail;
		}
		if (!S_ISCHR(st.st_mode)) {
			ak_print(7, 3, "[%s:%d] %s is no device\n",
				 __func__, 0x125, name);
			goto fail;
		}
		fd = open(name, O_RDWR | O_NONBLOCK, 0);
		video_fd[dev * 2 + i] = fd;
		if (fd == -1) {
			ak_print(7, 1, "[%s:%d] Cannot open '%s': %s\n",
				 __func__, 0x12c, name, strerror(errno));
			goto fail;
		}
		if (fcntl(fd, F_SETFD, FD_CLOEXEC) == -1) {
			ak_print(7, 3, "[%s:%d] fcntl: %s\n",
				 __func__, 0x132, strerror(errno));
			goto fail;
		}
	}

	ak_thread_mutex_init(&isp_frame_list_lock[dev * 2], NULL);
	ak_thread_mutex_init(&isp_frame_list_lock[dev * 2 + 1], NULL);
	return 0;

fail:
	if (video_fd[dev * 2] != -1) {
		close(video_fd[dev * 2]);
		video_fd[dev * 2] = -1;
	}
	if (video_fd[dev * 2 + 1] != -1) {
		close(video_fd[dev * 2 + 1]);
		video_fd[dev * 2 + 1] = -1;
	}
	ak_print(7, 3, "[%s:%d] --- %s g_sensor_fd[%d]=%d closed ---\n",
		 __func__, 0x149, __func__, dev, g_sensor_fd[dev]);
	if (g_sensor_fd[dev] != -1) {
		close(g_sensor_fd[dev]);
		g_sensor_fd[dev] = -1;
	}
	return -1;
}

void vi_dev_close(int dev)
{
	if (video_fd[dev * 2] != -1) {
		close(video_fd[dev * 2]);
		video_fd[dev * 2] = -1;
	}
	ak_thread_mutex_destroy(&isp_frame_list_lock[dev * 2]);

	if (video_fd[dev * 2 + 1] != -1) {
		close(video_fd[dev * 2 + 1]);
		video_fd[dev * 2 + 1] = -1;
	}
	ak_thread_mutex_destroy(&isp_frame_list_lock[dev * 2 + 1]);

	ak_print(7, 3, "[%s:%d] --- %s g_sensor_fd[%d]=%d closed ---\n",
		 __func__, 0x168, __func__, dev, g_sensor_fd[dev]);
	if (g_sensor_fd[dev] != -1) {
		close(g_sensor_fd[dev]);
		g_sensor_fd[dev] = -1;
	}
}

int vi_dev_set_crop_attr(int dev_id, int left, int top, int width, int height)
{
	/* struct v4l2_streamparm, 0xcc bytes; the vendor puts the crop in it. */
	uint32_t streamparm[51];

	memset(streamparm, 0, 0xcc);
	memset(streamparm, 0, 0xcc);
	streamparm[0] = 1;		/* V4L2_BUF_TYPE_VIDEO_CAPTURE */
	streamparm[1] = 0x101;
	streamparm[3] = left;
	streamparm[4] = top;
	streamparm[5] = width;
	streamparm[6] = height;

	/* VIDIOC_S_PARM */
	if (xioctl(video_fd[dev_id * 2], 0xc0cc5616, streamparm) != 0) {
		ak_print(7, 1, "[%s:%d] init CROP failed!\n", __func__, 0x1b4);
		return -1;
	}
	ak_print(7, 4, "init CROP succeedded! reset to CROP[%d, %d]\n",
		 width, height);
	return 0;
}

int vi_dev_set_interface_mode(int dev_id, int mode)
{
	/* struct v4l2_streamparm, 0xcc bytes. */
	uint32_t streamparm[51];
	int fd;
	int ret;

	/* Only modes 3, 4 and 5 are accepted; others return 0 silently. */
	if ((unsigned int)(mode - 3) > 2)
		return 0;
	fd = video_fd[dev_id * 2];
	memset(streamparm, 0, 0xcc);
	memset(streamparm, 0, 0xcc);
	streamparm[0] = 1;		/* V4L2_BUF_TYPE_VIDEO_CAPTURE */
	streamparm[1] = 0x107;
	streamparm[2] = 1;
	ret = xioctl(fd, 0xc0cc5616, streamparm);	/* VIDIOC_S_PARM */
	if (ret == 0) {
		ak_print(7, 4, "[%s:%d] Set dev [%d] mode [%d]\n",
			 __func__, 0x1fb, dev_id, mode);
		return 0;
	}
	ak_print(7, 1, "[%s:%d] Set dev [%d] mode [%d] Failed\n",
		 __func__, 0x1ff, dev_id, mode);
	return -1;
}

int vi_dev_set_frame_rate(int dev_id, int frame_rate)
{
	/* struct v4l2_streamparm, 0xcc bytes. */
	uint32_t streamparm[51];
	int fd;
	int ret;

	fd = video_fd[dev_id * 2];
	memset(streamparm, 0, 0xcc);
	memset(streamparm, 0, 0xcc);
	streamparm[0] = 1;		/* V4L2_BUF_TYPE_VIDEO_CAPTURE */
	streamparm[1] = 0x106;
	/* The frame rate is stored at offset 8 of the buffer, as in stock. */
	streamparm[2] = frame_rate;
	ret = xioctl(fd, 0xc0cc5616, streamparm);	/* VIDIOC_S_PARM */
	if (ret == 0) {
		ak_print(7, 4, "[%s:%d] Set dev [%d] frame_rate [%d]\n",
			 __func__, 0x21e, dev_id, frame_rate);
		return 0;
	}
	ak_print(7, 1, "[%s:%d] Set dev [%d] frame_rate [%d] Failed\n",
		 __func__, 0x222, dev_id, frame_rate);
	return -1;
}

int vi_dev_set_chn_buf_size(int chn_id, int buf_size)
{
	/* struct v4l2_streamparm, 0xcc bytes. */
	uint32_t streamparm[51];
	int fd;
	int ret;

	/* Channels 16..19 use the TD fds; video_fd is indexed by channel. */
	if (chn_id == 0x10)
		fd = td_video_fd.fd[0];
	else if (chn_id == 0x11)
		fd = td_video_fd.fd[1];
	else if (chn_id == 0x12)
		fd = td_video_fd.fd[2];
	else if (chn_id == 0x13)
		fd = td_video_fd.fd[3];
	else
		fd = video_fd[chn_id];

	/* The buffer is cleared twice, as in stock. */
	memset(streamparm, 0, 0xcc);
	memset(streamparm, 0, 0xcc);
	streamparm[0] = 1;		/* V4L2_BUF_TYPE_VIDEO_CAPTURE */
	streamparm[1] = 0x109;
	streamparm[2] = buf_size;
	ret = xioctl(fd, 0xc0cc5616, streamparm);	/* VIDIOC_S_PARM */
	if (ret == 0) {
		ak_print(7, 4, "[%s:%d] Set Chn [%d] buf size [%d]\n",
			 __func__, 0x24a, chn_id, buf_size);
		return 0;
	}
	ak_print(7, 1, "[%s:%d] Set Chn [%d] buf size [%d] Failed\n",
		 __func__, 0x24e, chn_id, buf_size);
	return -1;
}

int vi_dev_set_chn_stitch_mode(int chn_id, int stitch_mode, int stitch_index,
			       int stitch_num, int stitch_id)
{
	/* struct v4l2_streamparm, 0xcc bytes. */
	uint32_t streamparm[51];
	int fd;
	int ret;

	/* Channels 16..19 use the TD fds; video_fd is indexed by channel. */
	if (chn_id == 0x10)
		fd = td_video_fd.fd[0];
	else if (chn_id == 0x11)
		fd = td_video_fd.fd[1];
	else if (chn_id == 0x12)
		fd = td_video_fd.fd[2];
	else if (chn_id == 0x13)
		fd = td_video_fd.fd[3];
	else
		fd = video_fd[chn_id];

	/* The buffer is cleared twice, as in stock. */
	memset(streamparm, 0, 0xcc);
	memset(streamparm, 0, 0xcc);
	streamparm[0] = 1;		/* V4L2_BUF_TYPE_VIDEO_CAPTURE */
	streamparm[1] = 0x108;
	streamparm[2] = stitch_mode;
	streamparm[3] = stitch_num;
	streamparm[4] = stitch_index;
	streamparm[5] = stitch_id;
	ret = xioctl(fd, 0xc0cc5616, streamparm);	/* VIDIOC_S_PARM */
	if (ret == 0) {
		ak_print(7, 4,
			 "[%s:%d] Set Chn [%d] stitch mode [%d], index[%d]\n",
			 __func__, 0x27a, chn_id, stitch_mode, stitch_index);
		return 0;
	}
	ak_print(7, 1,
		 "[%s:%d] Set Chn [%d] stitch mode [%d] index [%d] failed\n",
		 __func__, 0x27e, chn_id, stitch_mode, stitch_index);
	return -1;
}

int vi_dev_release_chn_buffer(int chn_id)
{
	/* struct v4l2_streamparm, 0xcc bytes. */
	uint32_t streamparm[51];
	int fd;
	int ret;

	/* Channels 16..19 use the TD fds; video_fd is indexed by channel. */
	if (chn_id == 0x10)
		fd = td_video_fd.fd[0];
	else if (chn_id == 0x11)
		fd = td_video_fd.fd[1];
	else if (chn_id == 0x12)
		fd = td_video_fd.fd[2];
	else if (chn_id == 0x13)
		fd = td_video_fd.fd[3];
	else
		fd = video_fd[chn_id];

	/* The buffer is cleared twice, as in stock. */
	memset(streamparm, 0, 0xcc);
	memset(streamparm, 0, 0xcc);
	streamparm[0] = 1;		/* V4L2_BUF_TYPE_VIDEO_CAPTURE */
	streamparm[1] = 0x10a;
	ret = xioctl(fd, 0xc0cc5616, streamparm);	/* VIDIOC_S_PARM */
	if (ret == 0) {
		ak_print(7, 4, "[%s:%d] Set Chn [%d] release chn buffer ok.\n",
			 __func__, 0x29e, chn_id);
		return 0;
	}
	ak_print(7, 1, "[%s:%d] Set Chn [%d] release chn buffer failed\n",
		 __func__, 0x2a2, chn_id);
	return -1;
}

int vi_dev_set_chn_mode(int chn_id, int mode, int slice_num, int frame_depth)
{
	/* struct v4l2_streamparm, 0xcc bytes. */
	uint32_t streamparm[51];
	int fd;
	int ret;

	/* Channels 16..19 use the TD fds; video_fd is indexed by channel. */
	if (chn_id == 0x10)
		fd = td_video_fd.fd[0];
	else if (chn_id == 0x11)
		fd = td_video_fd.fd[1];
	else if (chn_id == 0x12)
		fd = td_video_fd.fd[2];
	else if (chn_id == 0x13)
		fd = td_video_fd.fd[3];
	else
		fd = video_fd[chn_id];

	/* The buffer is cleared twice, as in stock. */
	memset(streamparm, 0, 0xcc);
	memset(streamparm, 0, 0xcc);
	streamparm[0] = 1;		/* V4L2_BUF_TYPE_VIDEO_CAPTURE */
	streamparm[1] = 0x103;
	streamparm[2] = mode;
	ret = xioctl(fd, 0xc0cc5616, streamparm);	/* VIDIOC_S_PARM */
	if (ret == 0) {
		ak_print(7, 4, "Set chn mode [%d]\n", mode);
	} else {
		ak_print(7, 1, "[%s:%d] Set chn mode failed\n",
			 __func__, 0x2d1);
		ret = -1;
	}
	if (mode == 0)
		return ret;

	memset(streamparm, 0, 0xcc);
	streamparm[0] = 1;
	streamparm[1] = 0x102;
	streamparm[2] = slice_num;
	if (xioctl(fd, 0xc0cc5616, streamparm) == 0) {
		ak_print(7, 4, "Set chn slice num [%d]\n", streamparm[2]);
	} else {
		ak_print(7, 1, "[%s:%d] Set chn slice num failed\n",
			 __func__, 0x2e4);
		ret = -1;
	}

	memset(streamparm, 0, 0xcc);
	streamparm[0] = 1;
	streamparm[1] = 0x104;
	streamparm[2] = frame_depth;
	if (xioctl(fd, 0xc0cc5616, streamparm) != 0) {
		ak_print(7, 1, "[%s:%d] Set chn block num failed\n",
			 __func__, 0x2f5);
		return -1;
	}
	ak_print(7, 4, "Set chn block num [%d]\n", streamparm[2]);
	return ret;
}

int vi_dev_reset_chn_crop(int chn, int left, int top, int width, int height,
			  int step)
{
	/* struct v4l2_streamparm, 0xcc bytes. */
	uint32_t streamparm[51];
	int fd;
	int ret;

	if (chn == 16)
		fd = td_video_fd.fd[0];
	else if (chn == 17)
		fd = td_video_fd.fd[1];
	else if (chn == 18)
		fd = td_video_fd.fd[2];
	else if (chn == 19)
		fd = td_video_fd.fd[3];
	else
		fd = video_fd[chn];	/* no range check in stock */

	memset(streamparm, 0, 0xcc);
	memset(streamparm, 0, 0xcc);
	streamparm[0] = 1;		/* V4L2_BUF_TYPE_VIDEO_CAPTURE */
	streamparm[1] = 0x105;
	streamparm[3] = left;
	streamparm[4] = top;
	streamparm[5] = width;
	streamparm[6] = height;
	streamparm[7] = step;
	ret = xioctl(fd, 0xc0cc5616, streamparm);	/* VIDIOC_S_PARM */
	if (ret == 0) {
		/* Stock prints top before left. */
		ak_print(7, 4,
			 "[%s:%d] init CROP succeedded! reset to CROP[%d, %d, %d, %d] by step [%d] \n",
			 __func__, 0x327, top, left, width, height, step);
		return 0;
	}
	ak_print(7, 1, "[%s:%d] init CROP failed!\n", __func__, 0x32b);
	return -1;
}

int vi_dev_set_chn_crop(int chn, int left, int top, int width, int height)
{
	struct v4l2_cropcap cropcap;
	struct v4l2_crop crop;
	int fd;
	int ret;

	if (chn == 16)
		fd = td_video_fd.fd[0];
	else if (chn == 17)
		fd = td_video_fd.fd[1];
	else if (chn == 18)
		fd = td_video_fd.fd[2];
	else if (chn == 19)
		fd = td_video_fd.fd[3];
	else
		fd = video_fd[chn];	/* no range check in stock */

	memset(&cropcap, 0, sizeof(cropcap));
	memset(&crop, 0, sizeof(crop));
	memset(&cropcap, 0, sizeof(cropcap));
	cropcap.type = V4L2_BUF_TYPE_VIDEO_CAPTURE;
	ret = xioctl(fd, 0xc02c563a, &cropcap);	/* VIDIOC_CROPCAP */
	if (ret != 0) {
		ak_print(7, 1, "[%s:%d] GET CROP CAP failed!\n",
			 __func__, 0x36a);
		return -1;
	}

	crop.type = V4L2_BUF_TYPE_VIDEO_CAPTURE;
	crop.c.left = left;
	crop.c.top = top;
	crop.c.width = width;
	crop.c.height = height;
	ret = xioctl(fd, 0x4014563c, &crop);	/* VIDIOC_S_CROP */
	if (ret == -1) {
		ak_print(7, 1, "[%s:%d] init CROP failed!\n", __func__, 0x361);
		return -1;
	}
	ak_print(7, 4, "init CROP succeedded! reset to CROP[%d, %d]\n",
		 crop.c.width, crop.c.height);
	return 0;
}

/* Does nothing in stock. vi_set_channel_attr() passes the channel id. */
int vi_dev_set_chn_enable(int chn_id)
{
	(void)chn_id;
	return 0;
}

int vi_dev_set_chn_res(int chn_id, int width, int height, int format)
{
	/* struct v4l2_format, 0xcc bytes. */
	uint32_t fmt[51];
	uint32_t pixelformat;
	int fd;
	int ret;

	/* Stock anchors its .rodata accesses at vi_dev_get_sensor_crop's __func__. */
	(void)"vi_dev_get_sensor_crop";

	/* Channels 16..19 use the TD fds; video_fd is indexed by channel. */
	if (chn_id == 0x10)
		fd = td_video_fd.fd[0];
	else if (chn_id == 0x11)
		fd = td_video_fd.fd[1];
	else if (chn_id == 0x12)
		fd = td_video_fd.fd[2];
	else if (chn_id == 0x13)
		fd = td_video_fd.fd[3];
	else
		fd = video_fd[chn_id];

	ak_print(7, 4, "[%s:%d] chn id is[%d], fd is:[%d]\n",
		 __func__, 0x3b5, chn_id, fd);
	if (fd < 0)
		return -1;

	switch (format) {
	case 1:
		pixelformat = 0x3032344d;	/* V4L2_PIX_FMT_M420 */
		break;
	case 2:
		pixelformat = 0x3231564e;	/* V4L2_PIX_FMT_NV12 */
		break;
	case 3:
		pixelformat = 0x32314742;	/* V4L2_PIX_FMT_SBGGR12 */
		break;
	case 4:
		pixelformat = 0x31424752;	/* V4L2_PIX_FMT_RGB332 */
		break;
	default:
		pixelformat = 0x3231564e;	/* V4L2_PIX_FMT_NV12 */
		break;
	}

	memset(fmt, 0, 0xcc);
	fmt[0] = 1;		/* V4L2_BUF_TYPE_VIDEO_CAPTURE */
	fmt[1] = width;
	fmt[2] = height;
	fmt[3] = pixelformat;
	fmt[4] = 4;		/* V4L2_FIELD_INTERLACED */
	ak_print(7, 4, "[%s:%d] %s w:%d, h:%d\n",
		 __func__, 0x3e2, __func__, width, height);

	ret = xioctl(fd, 0xc0cc5605, fmt);	/* VIDIOC_S_FMT */
	if (ret == -1) {
		ak_print(7, 1, "[%s:%d] VIDIOC_S_FMT, %s\n",
			 __func__, 0x3e7, strerror(errno));
		return -1;
	}
	return ret;
}

int vi_dev_get_chn_res(int chn, int *res)
{
	struct v4l2_format fmt;
	int fd;
	int ret;

	memset(&fmt, 0, sizeof(fmt));
	/* Channels 24 and 25 return 0 and leave res untouched. */
	if ((unsigned int)(chn - 24) <= 1)
		return 0;

	if (chn == 16)
		fd = td_video_fd.fd[0];
	else if (chn == 17)
		fd = td_video_fd.fd[1];
	else if (chn == 18)
		fd = td_video_fd.fd[2];
	else if (chn == 19)
		fd = td_video_fd.fd[3];
	else
		fd = video_fd[chn];	/* no range check in stock */

	if (fd < 0)
		return -1;

	memset(&fmt, 0, sizeof(fmt));
	fmt.type = V4L2_BUF_TYPE_VIDEO_CAPTURE;
	fmt.fmt.pix.field = V4L2_FIELD_INTERLACED;
	ret = xioctl(fd, 0xc0cc5604, &fmt);	/* VIDIOC_G_FMT */
	if (ret == -1) {
		/* The vendor message names S_FMT although this is G_FMT. */
		ak_print(7, 1, "[%s:%d] VIDIOC_S_FMT, %s\n",
			 __func__, 0x416, strerror(errno));
	}
	/* Stock copies the resolution out even when the ioctl failed. */
	res[0] = fmt.fmt.pix.width;
	res[1] = fmt.fmt.pix.height;
	return ret;
}

/* video_fd is indexed by channel id: the SDK caller (libapp_its) passes device * 2. */
int vi_dev_get_raw_data(int chn_id)
{
	/*
	 * struct v4l2_streamparm, 0xcc bytes: type @0,
	 * parm.capture.capability @4.
	 */
	uint32_t streamparm[51];
	int ret;

	memset(streamparm, 0, 0xcc);
	raw_ready_flag = 0;
	memset(streamparm, 0, 0xcc);
	streamparm[0] = 1;		/* V4L2_BUF_TYPE_VIDEO_CAPTURE */
	streamparm[1] = 0x100;
	ret = xioctl(video_fd[chn_id], 0xc0cc5616, streamparm);	/* VIDIOC_S_PARM */
	if (ret != 0) {
		ak_print(7, 1, "[%s:%d] VIDIOC_S_PARM fail!!! ret = %d\n",
			 __func__, 0x728, ret);
		return -1;
	}
	return 0;
}

int vi_dev_get_raw_flag(void)
{
	return raw_ready_flag;
}

int vi_dev_td_chn_capture_on(int dev_id, int chn_id, int arg3, int buf_size,
			     int buf_count)
{
	/* struct v4l2_requestbuffers: count, type, memory, reserved[2]. */
	uint32_t req[5];
	struct buffer *bufs;
	int idx;
	int fd;
	int ret;
	int i;

	/* Stock's .rodata section anchor is the __func__ of
	 * vi_dev_get_sensor_crop; dev_name and this function's strings are
	 * reached from it. The string itself is not used here. */
	(void)"vi_dev_get_sensor_crop";

	ak_print(7, 5, "[%s:%d] enter...\n", __func__, 0x743);

	if (chn_id == 0x11)
		idx = 1;
	else if (chn_id == 0x12)
		idx = 2;
	else if (chn_id == 0x13)
		idx = 3;
	else
		idx = 0;

	ak_print(7, 5, "[%s:%d] enter...\n", __func__, 0x74d);

	fd = td_video_fd.fd[idx];
	req[0] = buf_count;
	req[3] = 0;
	req[4] = 0;
	req[1] = 1;		/* V4L2_BUF_TYPE_VIDEO_CAPTURE */
	req[2] = 1;		/* V4L2_MEMORY_MMAP */
	ret = xioctl(fd, 0xc0145608, req);	/* VIDIOC_REQBUFS */
	if (ret == -1) {
		ak_print(7, 1, "[%s:%d] REQBUFS failed!\n", __func__, 0x759);
		if (errno == EINVAL)
			ak_print(7, 1,
				 "[%s:%d] %s does not support user pointer i/o\n",
				 __func__, 0x75b, dev_name[dev_id]);
		else
			ak_print(7, 1, "[%s:%d] VIDIOC_REQBUFS, %s\n",
				 __func__, 0x75d, strerror(errno));
		return ret;
	}

	/* The only stock caller passes 1. */
	if (arg3 != 1)
		return 0;

	td_buffers[idx] = ak_mem_alloc(MODULE_ID_VI,
				       buf_count * sizeof(struct buffer));
	if (td_buffers[idx] == NULL) {
		ak_print(7, 4, "[%s:%d] Out of memory\n", __func__, 0x767);
		return -1;
	}
	memset(td_buffers[idx], 0, buf_count * sizeof(struct buffer));

	for (i = 0; i < buf_count; i++) {
		td_v4l2_buf[idx][14] = buf_size;	/* length */
		td_v4l2_buf[idx][0] = i;		/* index */
		td_v4l2_buf[idx][1] = 1;		/* type */
		td_v4l2_buf[idx][12] = 1;		/* memory */
		/* VIDIOC_QUERYBUF */
		if (ioctl(fd, 0xc0445609, td_v4l2_buf[idx]) == -1) {
			ak_print(7, 1, "[%s:%d] query buffer error\n",
				 __func__, 0x779);
			goto fail;
		}

		td_buffers[idx][i].length = td_v4l2_buf[idx][14];
		td_buffers[idx][i].start =
			mmap(NULL, td_v4l2_buf[idx][14],
			     PROT_READ | PROT_WRITE, MAP_SHARED, fd,
			     td_v4l2_buf[idx][13]);
		if (td_buffers[idx][i].start == MAP_FAILED) {
			ak_print(7, 1,
				 "[%s:%d] V4L2 DMA buffer [%d] bytes alloc error\n",
				 __func__, 0x782,
				 (int)td_buffers[idx][i].length);
			goto fail;
		}
		ak_print(7, 3,
			 "[%s:%d] Chn [%d] buf [%d] len is:[%d], offset is:[%d], vaddr:[0x%x]\n",
			 __func__, 0x787, chn_id, i, td_v4l2_buf[idx][14],
			 td_v4l2_buf[idx][13],
			 (unsigned int)(uintptr_t)td_buffers[idx][i].start);
	}
	return 0;

fail:
	bufs = td_buffers[idx];
	for (i = 0; i < buf_count; i++) {
		/* A MAP_FAILED entry is unmapped too, as in stock. */
		if (bufs != NULL && bufs[i].start != NULL) {
			munmap(bufs[i].start, bufs[i].length);
			bufs[i].start = NULL;
			bufs[i].length = 0;
		}
	}
	if (bufs != NULL) {
		ak_mem_free(bufs);
		td_buffers[idx] = NULL;
	}
	return -1;
}

int vi_dev_td_chn_capture_off(int dev_id, int chn_id, int op, int count)
{
	struct frame_entry *entry, *next;
	struct buffer *bufs;
	int idx, i;

	/* The stock section anchors are raw_ready_flag and video_fd. */
	(void)&raw_ready_flag;
	(void)&video_fd;

	if (chn_id == 0x11)
		idx = 1;
	else if (chn_id == 0x12)
		idx = 2;
	else if (chn_id == 0x13)
		idx = 3;
	else
		idx = 0;

	if (op != 3)
		return 0;

	ak_thread_mutex_lock(&td_isp_frame_list_lock[idx]);
	bufs = td_buffers[idx];
	if (bufs != NULL) {
		for (i = 0; i < count; ++i) {
			if (bufs[i].start != NULL) {
				munmap(bufs[i].start, bufs[i].length);
				bufs[i].start = NULL;
			}
		}
		ak_mem_free(bufs);
		td_buffers[idx] = NULL;
	}
	list_for_each_entry_safe(entry, next, &td_v4l2_frame_list[idx], list) {
		list_del(&entry->list);
		free_frame_buf((void **)entry);
	}
	ak_thread_mutex_unlock(&td_isp_frame_list_lock[idx]);
	return vi_dev_release_chn_buffer(chn_id);
}

/*
 * dev_id is not used. status 0 stops streaming, 1 queues buf_count buffers
 * and starts it, any other value only starts it.
 */
int vi_dev_set_chn_status(int dev_id, int chn_id, int status, int buf_count)
{
	/*
	 * 0x44-byte vendor v4l2_buffer (32-bit time). Words: [0] index,
	 * [1] type, [12] memory, [13] m.userptr, [14] length.
	 */
	uint32_t v4l2[17];
	const char *cmd_name;
	int type;
	int fd;
	int i;

	/* No lower bound check, as in stock. */
	if (chn_id < 8)
		fd = video_fd[chn_id];
	else if (chn_id == 0x10)
		fd = td_video_fd.fd[0];
	else if (chn_id == 0x11)
		fd = td_video_fd.fd[1];
	else if (chn_id == 0x12)
		fd = td_video_fd.fd[2];
	else if (chn_id == 0x13)
		fd = td_video_fd.fd[3];
	else
		fd = -1;

	if (status == 1) {
		if ((unsigned int)chn_id <= 7) {
			int qbuf_fd;

			memset(v4l2, 0, sizeof(v4l2));
			qbuf_fd = video_fd[chn_id];
			if (buffers[chn_id] == NULL) {
				ak_print(7, 1, "[%s:%d] buffers[%d] is NULL! \n",
					 QBUF_FUNC, 0x6bb, chn_id);
				goto qbuf_failed;
			}
			for (i = 0; i != buf_count; i++) {
				ak_print(7, 6, "[%s:%d] %s %d,i:%d\n",
					 QBUF_FUNC, 0x6c0, QBUF_FUNC, 0x6c0, i);
				memset(v4l2, 0, sizeof(v4l2));
				v4l2[0] = i;
				v4l2[1] = 1;	/* V4L2_BUF_TYPE_VIDEO_CAPTURE */
				v4l2[12] = 1;	/* V4L2_MEMORY_MMAP */
				v4l2[13] = (uintptr_t)buffers[chn_id][i].start;
				v4l2[14] = buffers[chn_id][i].length;
				ak_print(7, 4,
					 "[%s:%d] i:%d, userptr:0x%lx, length:%d\n",
					 QBUF_FUNC, 0x6c9, i,
					 (unsigned long)v4l2[13], v4l2[14]);
				/* VIDIOC_QBUF */
				if (xioctl(qbuf_fd, 0xc044560f, v4l2) == -1) {
					ak_print(7, 1,
						 "[%s:%d] chn [%d] VIDIOC_QBUF, %s, i: %d\n",
						 QBUF_FUNC, 0x6cd, chn_id,
						 strerror(errno), i);
					ak_print(7, 1,
						 "[%s:%d] buf.type[%d],mem[%d],index[%d],vaddr[0x%x], len[%d]\n",
						 QBUF_FUNC, 0x6cf, v4l2[1],
						 v4l2[12], v4l2[0], v4l2[13],
						 v4l2[14]);
					goto qbuf_failed;
				}
			}
		} else {
			int qbuf_fd;
			int idx;

			if (chn_id == 0x11)
				idx = 1;
			else if (chn_id == 0x12)
				idx = 2;
			else if (chn_id == 0x13)
				idx = 3;
			else
				idx = 0;

			if (td_buffers[idx] == NULL) {
				ak_print(7, 1,
					 "[%s:%d] td_buffers[%d] is NULL! \n",
					 TD_QBUF_FUNC, 0x68b, idx);
				goto qbuf_failed;
			}
			qbuf_fd = td_video_fd.fd[idx];
			memset(v4l2, 0, sizeof(v4l2));
			for (i = 0; i != buf_count; i++) {
				ak_print(7, 6, "[%s:%d] %s %d,i:%d\n",
					 TD_QBUF_FUNC, 0x695, TD_QBUF_FUNC,
					 0x695, i);
				memset(v4l2, 0, sizeof(v4l2));
				v4l2[0] = i;
				v4l2[1] = 1;	/* V4L2_BUF_TYPE_VIDEO_CAPTURE */
				v4l2[12] = 1;	/* V4L2_MEMORY_MMAP */
				v4l2[13] = (uintptr_t)td_buffers[idx][i].start;
				v4l2[14] = td_buffers[idx][i].length;
				/* VIDIOC_QBUF */
				if (xioctl(qbuf_fd, 0xc044560f, v4l2) == -1) {
					ak_print(7, 1,
						 "[%s:%d] VIDIOC_QBUF, %s, i: %d\n",
						 TD_QBUF_FUNC, 0x69f,
						 strerror(errno), i);
					ak_print(7, 1,
						 "[%s:%d] buf.type[%d],mem[%d],index[%d],vaddr[0x%x], len[%d]\n",
						 TD_QBUF_FUNC, 0x6a1, v4l2[1],
						 v4l2[12], v4l2[0], v4l2[13],
						 v4l2[14]);
					goto qbuf_failed;
				}
			}
		}
	}

	type = 1;		/* V4L2_BUF_TYPE_VIDEO_CAPTURE */
	if (status == 0) {
		/* VIDIOC_STREAMOFF */
		if (xioctl(fd, 0x40045613, &type) != -1)
			return 0;
		cmd_name = "STREAM_OFF";
	} else {
		/* VIDIOC_STREAMON */
		if (xioctl(fd, 0x40045612, &type) != -1)
			return 0;
		cmd_name = "STREAM_ON";
	}
	ak_print(7, 1, "[%s:%d] set cmd [%s] failed, %s\n",
		 __func__, 0x836, cmd_name, strerror(errno));
	return -1;

qbuf_failed:
	/* Module id 0xfe, not 7, in stock. */
	ak_print(0xfe, 1, "[%s:%d] Set CHN [%d] QBUF failed!\n",
		 __func__, 0x829, chn_id);
	return -1;
}

int vi_dev_capture_on(int dev_id, int chn, int op, int size, int count)
{
	struct v4l2_requestbuffers req = {
		.count = count,
		.type = V4L2_BUF_TYPE_VIDEO_CAPTURE,
		.memory = V4L2_MEMORY_MMAP,
	};
	struct buffer *frames;
	int fd;
	int i;

	/*
	 * Stock's .rodata section anchor is the __func__ of
	 * vi_dev_get_sensor_crop; dev_name and this function's strings are
	 * reached from it. The string itself is not used here.
	 */
	(void)"vi_dev_get_sensor_crop";

	/* The last value is camera_lost_frame, always 0 here. */
	ak_print(7, 5, "[%s:%d] enter..., camera_lost_frame=%d\n",
		 __func__, 0x84a, 0);

	/* Channels 16..19 are the TD channels. */
	if ((unsigned int)(chn - 16) <= 3)
		return vi_dev_td_chn_capture_on(dev_id, chn, op, size, count);

	ak_print(7, 5, "[%s:%d] enter...\n", SET_SIZE_FUNC, 0x656);
	fd = video_fd[chn];

	if (xioctl(fd, VIDIOC_REQBUFS, &req) == -1) {
		ak_print(7, 1, "[%s:%d] REQBUFS failed!\n",
			 SET_SIZE_FUNC, 0x662);
		if (errno == EINVAL)
			/* dev_name has two entries per device. */
			ak_print(7, 1,
				 "[%s:%d] %s does not support user pointer i/o\n",
				 SET_SIZE_FUNC, 0x664, dev_name[dev_id]);
		else
			ak_print(7, 1, "[%s:%d] VIDIOC_REQBUFS, %s\n",
				 SET_SIZE_FUNC, 0x666, strerror(errno));
		goto set_size_failed;
	}

	if (op != 1)
		goto leave_failed;

	buffers[chn] = ak_mem_alloc_(7, count * sizeof(struct buffer),
				     MALLOC_FUNC, ak_get_os_timestamp());
	if (buffers[chn] == NULL) {
		ak_print(7, 4, "[%s:%d] Out of memory\n", MALLOC_FUNC, 0x60b);
		goto leave_failed;
	}
	memset(buffers[chn], 0, count * sizeof(struct buffer));

	for (i = 0; i < count; i++) {
		v4l2_buf[chn][0x38 / 4] = size;
		v4l2_buf[chn][0] = i;
		v4l2_buf[chn][0x4 / 4] = V4L2_BUF_TYPE_VIDEO_CAPTURE;
		v4l2_buf[chn][0x30 / 4] = V4L2_MEMORY_MMAP;

		/* VIDIOC_QUERYBUF */
		if (ioctl(fd, 0xc0445609, v4l2_buf[chn]) == -1) {
			ak_print(7, 1, "[%s:%d] query buffer error\n",
				 MALLOC_FUNC, 0x61c);
			goto unmap;
		}

		buffers[chn][i].length = v4l2_buf[chn][0x38 / 4];
		buffers[chn][i].start = mmap(NULL, v4l2_buf[chn][0x38 / 4],
					     PROT_READ | PROT_WRITE, MAP_SHARED,
					     fd, v4l2_buf[chn][0x34 / 4]);
		if (buffers[chn][i].start == MAP_FAILED) {
			ak_print(7, 1,
				 "[%s:%d] V4L2 DMA buffer [%d] bytes alloc error\n",
				 MALLOC_FUNC, 0x627, buffers[chn][i].length);
			goto unmap;
		}
		ak_print(7, 3,
			 "[%s:%d] Chn [%d] buf [%d] len is:[%d], offset is:[%d], vaddr:[0x%x]\n",
			 MALLOC_FUNC, 0x62c, chn, i, v4l2_buf[chn][0x38 / 4],
			 v4l2_buf[chn][0x34 / 4],
			 (unsigned int)(uintptr_t)buffers[chn][i].start);
	}

	ak_print(7, 5, "[%s:%d] leave...\n", SET_SIZE_FUNC, 0x66f);
	ak_get_ostime(&frame_tv_start);
	ak_print(7, 5, "[%s:%d] leave...\n", __func__, 0x881);
	return 0;

unmap:
	frames = buffers[chn];
	for (i = 0; i < count; i++) {
		if (frames != NULL && frames[i].start != NULL) {
			munmap(frames[i].start, frames[i].length);
			frames[i].start = NULL;
			frames[i].length = 0;
		}
	}
	if (frames != NULL) {
		ak_mem_free(frames);
		buffers[chn] = NULL;
	}
leave_failed:
	ak_print(7, 5, "[%s:%d] leave...\n", SET_SIZE_FUNC, 0x66f);
set_size_failed:
	ak_print(7, 1, "[%s:%d] set buffer size failed!\n",
		 SET_DATA_FUNC, 0x6e9);
	ak_print(7, 1, "[%s:%d] set_data_buffer failed!\n", __func__, 0x857);
	return -1;
}

int vi_dev_capture_off(int dev_id, int chn_id, int op, int count)
{
	struct frame_entry *entry, *next;
	struct buffer *bufs;
	int i;

	/* The stock section anchors are raw_ready_flag and video_fd. */
	(void)&raw_ready_flag;
	(void)&video_fd;

	if ((unsigned int)chn_id - 16 <= 3)
		return vi_dev_td_chn_capture_off(dev_id, chn_id, op, count);
	if (op != 3)
		return 0;

	ak_thread_mutex_lock(&isp_frame_list_lock[chn_id]);
	bufs = buffers[chn_id];
	if (bufs != NULL) {
		for (i = 0; i < count; ++i) {
			if (bufs[i].start != NULL) {
				munmap(bufs[i].start, bufs[i].length);
				bufs[i].start = NULL;
			}
		}
		ak_mem_free(bufs);
		buffers[chn_id] = NULL;
	}
	list_for_each_entry_safe(entry, next, &v4l2_frame_list[chn_id], list) {
		list_del(&entry->list);
		free_frame_buf((void **)entry);
	}
	ak_thread_mutex_unlock(&isp_frame_list_lock[chn_id]);
	return vi_dev_release_chn_buffer(chn_id);
}

/*
 * dev_id is not used. isp_frame words read: +0x10 is matched against
 * v4l2_buffer.m.userptr and +0x20 against v4l2_buffer.sequence.
 * v4l2_buffer words: [0] index, [11] sequence, [13] m.userptr, [14] length.
 */
int vi_dev_release_frame_by_ispframe(int dev_id, int chn_id, void *isp_frame)
{
	struct frame_entry *entry, *next;
	ak_mutex_t *lock;
	uint32_t *v4l2;
	int ret = -1;
	int fd;

	/* Channels 16..19 are the TD channels. */
	if ((unsigned int)(chn_id - 0x10) <= 3) {
		int idx;

		if (chn_id == 0x11)
			idx = 1;
		else if (chn_id == 0x12)
			idx = 2;
		else if (chn_id == 0x13)
			idx = 3;
		else
			idx = 0;

		fd = td_video_fd.fd[idx];
		lock = &td_isp_frame_list_lock[idx];
		ak_thread_mutex_lock(lock);
		/* Every matching entry is released, not only the first. */
		list_for_each_entry_safe(entry, next,
					 &td_v4l2_frame_list[idx], list) {
			v4l2 = entry->frame;
			if (*(uint32_t *)((char *)isp_frame + 0x10) != v4l2[13] ||
			    v4l2[11] != *(uint32_t *)((char *)isp_frame + 0x20))
				continue;

			ak_print(7, 6, "[%s:%d] CHN [%d] release, i = %d\n",
				 __func__, 0x8ed, chn_id, v4l2[0]);
			v4l2 = entry->frame;
			if (v4l2[14] > 0xa00000 ||
			    v4l2[14] != td_buffers[idx][0].length) {
				ak_print(7, 5,
					 "[%s:%d] CHN [%d] release frame[%d].length[%u],buffers[%d][0].length[%u]\n",
					 __func__, 0x8f3, chn_id, v4l2[0],
					 v4l2[14], chn_id,
					 (unsigned int)td_buffers[idx][0].length);
				v4l2 = entry->frame;
				v4l2[14] = td_buffers[idx][0].length;
			}
			ak_mem_dma_dec_extra_addr((void *)(uintptr_t)v4l2[13]);
			/* VIDIOC_QBUF */
			if (xioctl(fd, 0xc044560f, entry->frame) == -1) {
				ak_print(7, 1, "[%s:%d] CHN [%d] VIDIOC_QBUF, %s\n",
					 __func__, 0x8f9, chn_id,
					 strerror(errno));
				v4l2 = entry->frame;
				ak_print(7, 1,
					 "[%s:%d] CHN [%d] release frame[%d].length[%d]\n",
					 __func__, 0x8fb, chn_id, v4l2[0],
					 v4l2[14]);
			}
			/* A failed QBUF still counts as a release. */
			list_del(&entry->list);
			free_frame_buf((void **)entry);
			ret = 0;
		}
	} else {
		fd = video_fd[chn_id];
		lock = &isp_frame_list_lock[chn_id];
		ak_thread_mutex_lock(lock);
		list_for_each_entry_safe(entry, next,
					 &v4l2_frame_list[chn_id], list) {
			v4l2 = entry->frame;
			if (*(uint32_t *)((char *)isp_frame + 0x10) != v4l2[13] ||
			    v4l2[11] != *(uint32_t *)((char *)isp_frame + 0x20))
				continue;

			ak_print(7, 6, "[%s:%d] CHN [%d] release, i = %d\n",
				 __func__, 0x90c, chn_id, v4l2[0]);
			v4l2 = entry->frame;
			if (v4l2[14] > 0xa00000 ||
			    v4l2[14] != buffers[chn_id][0].length) {
				ak_print(7, 5,
					 "[%s:%d] CHN [%d] release frame[%d].length[%u],buffers[%d][0].length[%u]\n",
					 __func__, 0x911, chn_id, v4l2[0],
					 v4l2[14], chn_id,
					 (unsigned int)buffers[chn_id][0].length);
				v4l2 = entry->frame;
				v4l2[14] = buffers[chn_id][0].length;
			}
			ak_mem_dma_dec_extra_addr((void *)(uintptr_t)v4l2[13]);
			/* VIDIOC_QBUF */
			if (xioctl(fd, 0xc044560f, entry->frame) == -1) {
				ak_print(7, 1, "[%s:%d] CHN [%d] VIDIOC_QBUF, %s\n",
					 __func__, 0x917, chn_id,
					 strerror(errno));
				v4l2 = entry->frame;
				ak_print(7, 1,
					 "[%s:%d] CHN [%d] release frame[%d].length[%d]\n",
					 __func__, 0x919, chn_id, v4l2[0],
					 v4l2[14]);
			}
			list_del(&entry->list);
			free_frame_buf((void **)entry);
			ret = 0;
		}
	}

	ak_thread_mutex_unlock(lock);
	return ret;
}

/* dev is not used. */
int vi_dev_release_frame(int dev, int chn, void *frame)
{
	struct frame_entry *entry, *next;
	ak_mutex_t *lock;
	int ret = -1;
	int fd;

	/* Channels 16..19 are the TD channels. */
	if (chn == 0x10 || chn == 0x11 || chn == 0x12 || chn == 0x13) {
		int idx = chn - 0x10;

		fd = td_video_fd.fd[idx];
		lock = &td_isp_frame_list_lock[idx];
		ak_thread_mutex_lock(lock);
		list_for_each_entry_safe(entry, next,
					 &td_v4l2_frame_list[idx], list) {
			if (frame != entry->frame)
				continue;
			/* +0x34 is v4l2_buffer.m in the 32-bit vendor layout. */
			ak_mem_dma_dec_extra_addr(
				*(void **)((char *)frame + 0x34));
			ak_print(7, 6, "[%s:%d] CHN [%d] release, i = %d\n",
				 RELEASE_FUNC, 0x561, chn,
				 *(int *)entry->frame);
			/* VIDIOC_QBUF */
			if (xioctl(fd, 0xc044560f, entry->frame) == -1)
				ak_print(7, 1,
					 "[%s:%d] CHN [%d] VIDIOC_QBUF, %s\n",
					 RELEASE_FUNC, 0x563, chn,
					 strerror(errno));
			/* A failed QBUF still counts as a release. */
			ret = 0;
			list_del(&entry->list);
			free_frame_buf((void **)entry);
		}
	} else {
		fd = video_fd[chn];
		lock = &isp_frame_list_lock[chn];
		ak_thread_mutex_lock(lock);
		list_for_each_entry_safe(entry, next,
					 &v4l2_frame_list[chn], list) {
			if (frame != entry->frame)
				continue;
			ak_mem_dma_dec_extra_addr(
				*(void **)((char *)frame + 0x34));
			ak_print(7, 6, "[%s:%d] CHN [%d] release, i = %d\n",
				 RELEASE_FUNC, 0x573, chn,
				 *(int *)entry->frame);
			/* VIDIOC_QBUF */
			if (xioctl(fd, 0xc044560f, entry->frame) == -1)
				ak_print(7, 1,
					 "[%s:%d] CHN [%d] VIDIOC_QBUF, %s\n",
					 RELEASE_FUNC, 0x575, chn,
					 strerror(errno));
			ret = 0;
			list_del(&entry->list);
			free_frame_buf((void **)entry);
		}
	}

	ak_thread_mutex_unlock(lock);
	return ret;
}

int vi_dev_get_frame(int dev_id, int chn_id, void *frame_ptr)
{
	struct vi_dev_frame *frame = frame_ptr;
	struct queued_frame_entry *queued;
	struct buffer **channel_buffers;
	struct list_head *head;
	ak_mutex_t *lock;
	uint32_t *dequeued;
	uint32_t *saved;
	uint32_t raw_header[7];
	const void *raw_data;
	int td_idx, fd, ret;
	long seq_no;
	fd_set read_fds;
	struct timeval timeout = { .tv_sec = 2, .tv_usec = 0 };

	/* Stock uses raw_ready_flag as the .bss section anchor. */
	(void)&raw_ready_flag;

	if (frame == NULL) {
		ak_print(7, 1, "[%s:%d] pointer = NULL !\n", __func__, 0x94b);
		return -1;
	}

	FD_ZERO(&read_fds);
	td_idx = (unsigned int)(chn_id - 0x10) < 4 ? chn_id - 0x10 : -1;
	fd = td_idx >= 0 ? td_video_fd.fd[td_idx] : video_fd[chn_id];
	FD_ZERO(&read_fds);
	FD_SET(fd, &read_fds);
	ret = select(fd + 1, &read_fds, NULL, NULL, &timeout);
	if (ret == -1) {
		ak_print(7, 1, "[%s:%d] CHN [%d] select error\n",
			 "get_v4l2_ptr", 0x5b1, chn_id);
		goto get_failed;
	}
	if (ret == 0) {
		ak_print(7, 1, "[%s:%d] CHN [%d] select timeout!\n",
			 "get_v4l2_ptr", 0x5b5, chn_id);
		goto get_failed;
	}

	if (td_idx >= 0) {
		dequeued = td_v4l2_buf[td_idx];
		channel_buffers = &td_buffers[td_idx];
		lock = &td_isp_frame_list_lock[td_idx];
		head = &td_v4l2_frame_list[td_idx];
	} else {
		dequeued = v4l2_buf[chn_id];
		channel_buffers = &buffers[chn_id];
		lock = &isp_frame_list_lock[chn_id];
		head = &v4l2_frame_list[chn_id];
	}

	memset(dequeued, 0, 0x44);
	dequeued[1] = 1;      /* V4L2_BUF_TYPE_VIDEO_CAPTURE */
	dequeued[12] = 1;     /* V4L2_MEMORY_MMAP */
	dequeued[13] = 0;
	if (xioctl(fd, 0xc0445611, dequeued) == -1) {  /* VIDIOC_DQBUF */
		if (errno == EIO) {
			int line = td_idx >= 0 ? 0x4af : 0x4d0;

			ak_print(7, 1, "[%s:%d] CHN [%d] %s %d\n",
				 "read_frame", line, chn_id, "read_frame", line);
		} else if (errno == EAGAIN) {
			ak_print(7, 1, "[%s:%d] CHN [%d] interrupt\n",
				 "read_frame", td_idx >= 0 ? 0x4a9 : 0x4ca, chn_id);
			goto read_failed;
		}
		ak_print(7, 1, "[%s:%d] CHN [%d] VIDIOC_DQBUF, %s\n",
			 "read_frame", td_idx >= 0 ? 0x4b2 : 0x4d3,
			 chn_id, strerror(errno));
		goto read_failed;
	}

	if (td_idx >= 0)
		ak_print(7, 6, "[%s:%d] %s %d, td_v4l2_buf[%d].index:%d\n",
			 "read_frame", 0x4b7, "read_frame", 0x4b7,
			 chn_id, dequeued[0]);
	else
		ak_print(7, 6, "[%s:%d] %s %d, v4l2_buf[%d].index:%d\n",
			 "read_frame", 0x4d8, "read_frame", 0x4d8,
			 chn_id, dequeued[0]);

	ak_thread_mutex_lock(lock);
	if (*channel_buffers == NULL) {
		ak_thread_mutex_unlock(lock);
		goto read_failed;
	}
	dequeued[13] = (uintptr_t)(*channel_buffers)[dequeued[0]].start;
	ak_thread_mutex_unlock(lock);

	queued = ak_mem_alloc_(7, 0x10, "alloc_frame_buf", ak_get_os_timestamp());
	if (queued == NULL)
		goto alloc_failed;
	memset(queued, 0, 0x10);
	queued->entry.frame = ak_mem_alloc_(7, 0x44, "alloc_frame_buf",
					 ak_get_os_timestamp());
	if (queued->entry.frame == NULL) {
		ak_mem_free(queued);
		goto alloc_failed;
	}
	memset(queued->entry.frame, 0, 0x44);
	memcpy(queued->entry.frame, dequeued, 0x44);
	queued->queued = 1;
	ak_thread_mutex_lock(lock);
	list_add_tail(&queued->entry.list, head);
	ak_thread_mutex_unlock(lock);

	saved = queued->entry.frame;
	if (saved == NULL)
		goto get_failed;

	if (chn_id < 0x10)
		seq_no = (long)++frame_ptr_seq_no[chn_id];
	else if (td_idx >= 0)
		seq_no = (long)++frame_ptr_seq_no[8 + td_idx];
	else
		seq_no = 0;

	frame->v4l2 = saved;
	frame->data = (void *)(uintptr_t)saved[13];
	/* Stock sign-extends the timeval words before unsigned 64-bit division. */
	frame->ts = (int64_t)(int32_t)saved[5] * 1000 +
		    (uint64_t)(int64_t)(int32_t)saved[6] / 1000;
	frame->seq_no = seq_no;
	frame->sequence = saved[11];
	ak_mem_dma_add_extra_addr(frame->data, frame->sequence);
	frame->bytesused = saved[2];
	ak_get_ostime(&frame->os_time);

	if (drop_isp_frame != 0) {
		ak_get_ostime(&frame_tv_end);
		ak_print(7, 3, "[%s:%d] capture on --> real get frame time=%ld\n",
			 __func__, 0x99d, ak_diff_ms_time(&frame_tv_end, &frame_tv_start));
		ak_print(7, 3, "[%s:%d] seq_no=%ld, frame->ts=%llu, drop_isp_frame=%d\n",
			 __func__, 0x99f, frame->seq_no, frame->ts, drop_isp_frame);
		--drop_isp_frame;
		goto release_failed;
	}

	if (saved[4] == 1 || saved[4] == 2) {
		int raw_type = saved[4];

		memset(raw_header, 0, sizeof(raw_header));
		if (raw_type == 1) {
			raw_data = frame->data;
		} else {
			raw_data = (const void *)(uintptr_t)vi_get_3dnr_buf(dev_id);
			if (raw_data == NULL) {
				ak_print(7, 3, "[%s:%d] 3dnr buf is NULL!\n",
					 __func__, 0x9bf);
				goto release_failed;
			}
		}
		memcpy(raw_header, raw_data, sizeof(raw_header));
		if (raw_header[0] == 0x52415744) {
			ak_print(7, 3,
				 "[%s:%d] get a raw frame, headsize:%d,format:%d,bitsw:%d,size:%d,w:%d,h:%d",
				 __func__, raw_type == 1 ? 0x9b1 : 0x9ca,
				 raw_header[1], raw_header[2], raw_header[4],
				 raw_header[3], raw_header[5], raw_header[6]);
			if (raw_type == 1)
				raw_data = frame->data;
			raw_data_save(raw_data, raw_header[1] + raw_header[3]);
			goto release_failed;
		}
	}

	if (frame->ts != 0) {
		ak_print(7, 6, "[%s:%d] seq_no=%ld, frame->ts=%llu, success get frame!\n",
			 __func__, 0x9d9, frame->seq_no, frame->ts);
		return 0;
	}
	ak_print(7, 3, "[%s:%d] seq_no=%ld, frame->ts=%llu, we had dropped it!\n",
		 __func__, 0x9de, frame->seq_no, frame->ts);
release_failed:
	vi_dev_release_frame(dev_id, chn_id, frame->v4l2);
	return -1;

alloc_failed:
	ak_print(7, 2, "[%s:%d] calloc failed\n", "alloc_frame_buf", 0x510);
	goto get_failed;
read_failed:
	ak_print(7, 3, "[%s:%d] CHN [%d] read frame failed\n",
		 "get_v4l2_ptr", 0x5be, chn_id);
get_failed:
	ak_print(7, 1, "[%s:%d] get frame fail\n", __func__, 0x95f);
	return -1;
}

int isp_sensor_ioctl(int dev, unsigned int cmd, void *arg)
{
	int ret;
	int err;

	if (arg == NULL)
		return 0x100;
	if (g_sensor_fd[dev] < 0)
		return 0x105;

	ret = ioctl(g_sensor_fd[dev], cmd, arg);
	if (ret == 0)
		return 0;

	err = errno;
	ak_print(7, 1, "[%s:%d] cmd=0x%X, err:%d, estr:%s\n", __func__, 0x9f5,
		 cmd, err, strerror(err));
	return ret;
}

int vi_dev_get_sensor_id(unsigned int dev, unsigned int *sensor_id)
{
	/* struct v4l2_control: arg[0] = id, arg[1] = value. */
	uint32_t ctrl[2];
	int ret;

	if (dev > 4) {
		ak_print(7, 1, "[%s:%d] dev:%d invalid\n", __func__, 0xa01, dev);
		return -1;
	}
	if (sensor_id == NULL) {
		ak_print(7, 1, "[%s:%d] id is null!\n", __func__, 0xa07);
		return -1;
	}

	memset(ctrl, 0, sizeof(ctrl));
	ctrl[0] = 0x00910001;
	/*
	 * Vendor bug: dev 4 passes the check above but g_sensor_fd has only
	 * four entries, so it reads the word that follows the array.
	 */
	ret = ioctl(g_sensor_fd[dev], 0xc008561b, ctrl);	/* VIDIOC_G_CTRL */
	if (ret != 0) {
		int err = errno;

		ak_print(7, 1,
			 "[%s:%d] %s: VIDIOC_G_CTRL id=0x%X, err:%d, estr:%s\n",
			 __func__, 0xa12, "SENSOR", ctrl[0], err,
			 strerror(err));
	}
	/* Stored even when the ioctl failed. */
	*sensor_id = ctrl[1];
	return ret;
}

int vi_dev_load_sensor_conf(int dev, void *arg)
{
	/* Tail call: isp_sensor_ioctl(dev, 0x40085301, arg). */
	return isp_sensor_ioctl(dev, 0x40085301, arg);
}

int vi_dev_get_exptime_for_fps(int fps, int *exptime)
{
	/* arg[0] = fps in, arg[1] = max exposure out. */
	int arg[2];
	int ret;

	arg[0] = fps;
	arg[1] = 0;
	ret = isp_sensor_ioctl(0, 0xc0085300, arg);
	if (ret != 0) {
		ak_print(7, 1,
			 "[%s:%d] AK_SENSOR_GET_MAX_EXP_FOR_FPS fail!!! ret = %d\n",
			 __func__, 0xa2a, ret);
		return -1;
	}
	ak_print(7, 3, "[%s:%d] exptime:%d\n", __func__, 0xa2e, arg[1]);
	if (arg[1] <= 0) {
		ak_print(7, 1,
			 "[%s:%d] AK_SENSOR_GET_MAX_EXP_FOR_FPS max_exp error!!!\n",
			 __func__, 0xa32);
		return -1;
	}
	*exptime = arg[1];
	return 0;
}

int vi_dev_get_y_data(int dev_id, int chn, struct crop_info *rect,
		      unsigned char *buf, unsigned int buf_len)
{
	/* struct v4l2_streamparm, 0xcc bytes. */
	uint32_t streamparm[51];
	int ret;

	if ((unsigned int)dev_id > 3) {
		ak_print(7, 1, "[%s:%d] dev:%d invalid\n",
			 __func__, 0xa4c, dev_id);
		return -1;
	}
	/* Valid channels: 0..7 and 16..19. */
	if (chn < 0 || (chn > 7 && (unsigned int)(chn - 16) > 3)) {
		ak_print(7, 1, "[%s:%d]  vi_chn is incorrect[%d]\n",
			 __func__, 0xa56, chn);
		return 0x07000004;
	}
	if (rect == NULL) {
		ak_print(7, 1, "[%s:%d] rect is null!\n", __func__, 0xa5c);
		return -1;
	}
	if (buf == NULL) {
		ak_print(7, 1, "[%s:%d] buf is null!\n", __func__, 0xa62);
		return -1;
	}

	memset(streamparm, 0, 0xcc);
	streamparm[0] = 1;		/* V4L2_BUF_TYPE_VIDEO_CAPTURE */
	streamparm[1] = 0x303;
	streamparm[2] = (uintptr_t)buf;
	streamparm[3] = buf_len;
	streamparm[4] = rect->left;
	streamparm[5] = rect->top;
	streamparm[6] = rect->width;
	streamparm[7] = rect->height;
	/*
	 * Vendor bug: channels 16..19 index past video_fd[] (in the stock
	 * layout into td_v4l2_frame_list) instead of using td_video_fd[].
	 */
	ret = xioctl(video_fd[chn], 0xc0cc5616, streamparm);	/* VIDIOC_S_PARM */
	if (ret == 0)
		return 0;
	ak_print(7, 1, "[%s:%d] VIDIOC_S_PARM fail!!! ret = %d\n",
		 __func__, 0xa86, ret);
	if (ret > 0)
		ak_print(7, 1, "[%s:%d] y data height cannot larger than %d\n",
			 __func__, 0xa89, ret);
	return -1;
}

static void raw_data_save(const void *buf, int len)
{
	FILE *fp = fopen("/tmp/frame.raw", "w+b");
	int remaining = len;
	int written;

	if (fp == NULL) {
		ak_print(7, 1, "raw file create failed.\n");
		return;
	}

	do {
		written = (int)fwrite((const char *)buf + (len - remaining), 1, remaining, fp);
		remaining -= written;
	} while (remaining > 0);

	fclose(fp);
	raw_ready_flag = 1;
}

