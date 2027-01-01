// SPDX-License-Identifier: MIT
/* libplat_vi/ak_vi.c: reconstructed from the machine code of Anyka's AK3918AV130
 * libplat_vi, which is published without its source.
 */
#include <string.h>
#include "ak_common.h"
#include "ak_log.h"
#include "ak_vi.h"
#include <stddef.h>
#include "ak_mem.h"
#include "ak_vpss.h"
#include <stdio.h>
#include "ak_dbg.h"
#include "list.h"
#include <sys/mman.h>
#include <stdint.h>

/* __func__ of the device registration helper that stock inlined here. */
#define REGISTER_FUNC "vi_register_device"

static int vi_set_channel_attr(unsigned char *chn, VI_CHN_ATTR_EX *attr, int format);
static int vi_to_channel(struct video_input_frame *frame, void *entry, int chn_id);
static int vi_set_capture_on(int arg1, unsigned char *dev);
static int vi_set_capture_off(int *dev_id, unsigned char *chn);
const char *ak_vi_get_version(void);
int vi_find_stitch_id(void);
int vi_release_stitch_id(unsigned int stitch_id);
void *vi_find_device(int dev_id);
void *vi_find_channel(int channel);
void *vi_register_channel(int dev_id);
int ak_vi_open(VI_DEV dev_id);
int ak_vi_close(VI_DEV dev_id);
int ak_vi_load_sensor_cfg_ex(VI_DEV dev_id, const char *config_file, enum ak_vi_daynight_mode mode);
int ak_vi_load_sensor_cfg(VI_DEV dev_id, const char *config_file);
int ak_vi_get_sensor_resolution(VI_DEV dev_id, RECTANGLE_S *res);
int ak_vi_get_dev_attr(VI_DEV dev_id, VI_DEV_ATTR *dev_attr);
int ak_vi_get_chn_attr_ex(VI_CHN chn_id, VI_CHN_ATTR_EX *chn_attr);
int ak_vi_get_chn_attr(VI_CHN chn_id, VI_CHN_ATTR *chn_attr);
int vi_set_third_chn_attr(int chn_id, VI_CHN_ATTR_EX *attr);
int ak_vi_reset_chn_crop(VI_CHN chn_id, struct crop_info *crop, int step);
int ak_vi_set_chn_attr_ex(VI_CHN chn_id, VI_CHN_ATTR_EX *chn_attr);
int ak_vi_set_chn_attr(VI_CHN chn_id, VI_CHN_ATTR *chn_attr);
int ak_vi_enable_chn(VI_CHN chn_id);
int ak_vi_disable_chn(VI_CHN chn_id);
int ak_vi_enable_dev(VI_DEV dev_id);
int ak_vi_disable_dev(VI_DEV dev_id);
int ak_vi_set_dev_3DNR_memsize(VI_DEV dev_id, const int mem_size);
int ak_vi_get_dev_3DNR_memsize(VI_DEV dev_id, int *mem_size);
int ak_vi_set_dev_3DNR_YUVsize(VI_DEV dev_id, const int y_size, const int u_size, const int v_size);
int ak_vi_get_dev_3DNR_YUVsize(VI_DEV dev_id, int *y_size, int *u_size, int *v_size);
int vi_get_3dnr_buf(int dev_id);
int ak_vi_get_stitch_chn_attr(VI_CHN chn_id, VI_STITCH_ATTR *stitch_attr);
int ak_vi_get_frame_ex(VI_CHN chn_id, struct video_input_frame *frame, int arg2);
int ak_vi_get_frame(VI_CHN chn_id, struct video_input_frame *frame);
int ak_vi_release_frame(VI_CHN chn_id, struct video_input_frame *frame);
int ak_vi_change_dev_fps(VI_DEV dev_id, int frame_rate);
int ak_vi_change_chn_fps(VI_CHN chn_id, int frame_rate);
int ak_vi_switch_mode(VI_DEV dev_id, enum ak_vi_daynight_mode mode);
int ak_vi_get_sensor_id(int dev, int *id);
void ak_vi_set_stop_flag(int flag);
int ak_vi_set_box_color_table(VI_DEV dev_id, unsigned int *p_color_table);
int ak_vi_draw_box(VI_CHN chn_id, struct ak_vi_box_group *box_group);
int ak_vi_set_cfg_file_path(VI_DEV dev_id, const char *config_file);
int vi_calc_slice_param(unsigned char *chn, VI_STITCH_ATTR *stitch_attr);
int ak_vi_create_stitch_chn(VI_CHN chn_id, VI_CHN_ATTR_EX *chn_attr, VI_STITCH_ATTR *stitch_attr);
int ak_vi_destroy_stitch_chn(VI_CHN chn_id);
int ak_vi_get_stitch_chn_info(VI_CHN chn_id, int *s_type, int *stitch_master_chn_id);
int ak_vi_get_chn_status(VI_CHN chn_id, int *status);
int ak_vi_get_y_data(VI_CHN chn_id, struct crop_info *rect, unsigned char *buf, unsigned int buf_len);
__attribute__((section(".fastbootcode"))) __attribute__((section(".fastbootcode"))) int ak_vi_set_dev_attr(VI_DEV dev_id, VI_DEV_ATTR *dev_attr);

extern int vi_dev_set_chn_mode(int chn_id, int mode, int slice_num,
			       int frame_depth);
extern int vi_dev_set_chn_crop(int chn_id, int left, int top, int width,
			       int height);
extern int vi_dev_set_chn_res(int chn_id, int width, int height, int format);
extern int vi_dev_set_chn_buf_size(int chn_id, int size);
extern int vi_dev_set_chn_enable(int chn_id);
extern int vi_dev_capture_on(int arg1, int arg2, int arg3, int arg4, int arg5);
extern int vi_dev_capture_off(int dev, int chn, int op, int count);
static const char vi_version[];
extern int global_stitch_id;
extern void *vi_find_device(int dev_id);
extern int vi_dev_open(int dev);
extern int vi_dev_open_td_chn(int chn);
extern int isp_open(int dev);
extern int isp_close(int dev);
extern int isp_fps_main(int dev);
extern void vi_dev_close_td_chn(int chn);
extern void vi_dev_close(int dev);
extern int isp_match_sensor_cfgfile(int dev, const char *path, int mode);
extern int ak_vi_load_sensor_cfg_ex(VI_DEV dev_id, const char *config_file,
				    enum ak_vi_daynight_mode mode);
extern int vi_dev_get_sensor_crop(int dev_id, int *width, int *height);
extern void *vi_register_channel(int dev_id);
static int vi_set_channel_attr(unsigned char *chn, VI_CHN_ATTR_EX *attr,
			       int format);
extern int vi_dev_reset_chn_crop(int chn, int left, int top, int width,
				 int height, int step);
extern int vi_dev_set_chn_status(int dev_id, int chn_id, int status,
				 int buf_num);
static int vi_set_capture_on(int arg1, unsigned char *dev);
static int vi_set_capture_off(int *dev_id, unsigned char *chn);
extern int g_stop_flag;
static unsigned long long td_pre_ts_11149[4];
static unsigned long long pre_ts_11155[8];
static int vi_to_channel(struct video_input_frame *frame, void *entry, int chn_id);
extern int vi_dev_get_frame(int dev_id, int chn_id, void *frame_ptr);
extern int vi_dev_release_frame(int dev, int chn, void *frame);
extern int __aeabi_idiv(int numerator, int denominator);
extern unsigned long long __aeabi_uldivmod(unsigned long long numerator,
					 unsigned long long denominator);
extern int ak_vi_get_frame_ex(VI_CHN chn_id, struct video_input_frame *frame,
			      int arg2);
extern int vi_dev_release_frame_by_ispframe(int dev_id, int chn_id,
					    void *frame);
extern int vi_dev_set_frame_rate(int dev_id, int frame_rate);
extern int isp_switch(int dev, int mode);
extern int vi_dev_get_sensor_id(unsigned int dev, unsigned int *sensor_id);
extern int isp_set_draw_color_table(int dev, const void *draw_color_table);
static int g_BoxColorTableInit[4];
extern int isp_set_main_draw_param(int dev, void *param);
extern int isp_set_sub_draw_param(int dev, void *param);
extern void isp_cfg_file_set_path(int dev, const char *path);
extern int init_fps_info(int dev);
extern int vi_dev_set_chn_stitch_mode(int chn_id, int mode, int index,
				      int stitch_chn_num, int stitch_id);
extern int vi_dev_get_y_data(int dev_id, int chn, struct crop_info *rect,
			     unsigned char *buf, unsigned int buf_len);
extern int vi_dev_set_interface_mode(int dev_id, int mode);
extern int vi_dev_set_crop_attr(int dev_id, int left, int top, int width, int height);
extern void *isp_3D_NR_create(int dev, int width, int height, int *size,
                            int total_size, int arg6, int arg7, int arg8);

/* SDK ak_vi.o .rodata+0x5c (19 bytes). */
static const char vi_version[19] = "libplat_vi V3.4.33";
/*
 * SDK ak_vi.o .data: the number of open devices, then the heads (next, prev) of
 * the device list at +0x4 and of the channel list at +0xc.
 */
static union {
	void *words[5];
	unsigned char bytes[20];
} vi_ctrl = {
	.words = {
		0,
		&vi_ctrl.words[1], &vi_ctrl.words[1],
		&vi_ctrl.words[3], &vi_ctrl.words[3],
	},
};
/*
 * SDK ak_vi.o .bss, in stock order. The initializers keep the exported objects
 * out of common. ak_vi_set_box_color_table() lets device 4 through to the word
 * behind g_BoxColorTableInit, but isp_set_draw_color_table() rejects that device
 * first.
 */
int global_stitch_id = 0;
int g_stop_flag = 0;
static unsigned long long td_pre_ts_11149[4];
static unsigned long long pre_ts_11155[8];
static int g_BoxColorTableInit[4];

/*
 * Channel element: channel id at +0x4, a VI_CHN_ATTR_EX copy at +0x8,
 * slice_num at +0x58, driver frame depth at +0x5c, buffer size at +0x60.
 */
static int vi_set_channel_attr(unsigned char *chn, VI_CHN_ATTR_EX *attr, int format)
{
	int size;

	memcpy(chn + 8, attr, 0x34);

	if (attr->mode != FRAME_MODE) {
		/* +0x18 is frame_depth of the copy made above. */
		int frame_depth = *(int *)(chn + 0x18);

		if (frame_depth == 4)
			*(int *)(chn + 0x58) = 1;
		else if (frame_depth == 3)
			*(int *)(chn + 0x58) = 2;
		else if (frame_depth == 2)
			*(int *)(chn + 0x58) = 3;
		else if (frame_depth == 1)
			*(int *)(chn + 0x58) = 4;
		*(int *)(chn + 0x5c) = 4;
	}

	size = attr->max_res.width * attr->max_res.height * 3;
	if (attr->data_type != VI_DATA_TYPE_RGB_LINEINTL)
		size /= 2;
	*(int *)(chn + 0x60) = (size + 0xfff) & ~0xfff;

	if (vi_dev_set_chn_mode(*(int *)(chn + 4), attr->mode,
				*(int *)(chn + 0x58),
				*(int *)(chn + 0x5c)) != 0) {
		ak_print(7, 1,
			 "[%s:%d] Failed to set vi channel[%d] mode:[%d], frame_depth[%d]\n",
			 __func__, 0x4c8, *(int *)(chn + 4), attr->mode,
			 attr->frame_depth);
		return -1;
	}
	ak_print(7, 4,
		 "[%s:%d] set vi channel[%d] mode:[%d], slice_num[%d] frame_depth[%d]\n",
		 __func__, 0x4c3, *(int *)(chn + 4), attr->mode,
		 *(int *)(chn + 0x58), attr->frame_depth);

	if (vi_dev_set_chn_crop(*(int *)(chn + 4), attr->crop.left,
				attr->crop.top, attr->crop.width,
				attr->crop.height) != 0) {
		ak_print(7, 1,
			 "[%s:%d] Failed to set vi channel[%d] crop: left[%d] top[%d] w[%d] h[%d]\n",
			 __func__, 0x4d5, *(int *)(chn + 4), attr->crop.left,
			 attr->crop.top, attr->crop.width, attr->crop.height);
		return -1;
	}
	ak_print(7, 4,
		 "[%s:%d] set vi channel[%d] crop: left[%d] top[%d] w[%d] h[%d]\n",
		 __func__, 0x4d0, *(int *)(chn + 4), attr->crop.left,
		 attr->crop.top, attr->crop.width, attr->crop.height);

	if (vi_dev_set_chn_res(*(int *)(chn + 4), attr->res.width,
			       attr->res.height, format) != 0) {
		ak_print(7, 1,
			 "[%s:%d] Failed to set vi channel[%d] res w[%d] h[%d]\n",
			 __func__, 0x4e3, *(int *)(chn + 4), attr->res.width,
			 attr->res.height);
		return -1;
	}
	ak_print(7, 4, "[%s:%d] set vi channel[%d] res w[%d] h[%d]\n",
		 __func__, 0x4de, *(int *)(chn + 4), attr->res.width,
		 attr->res.height);

	if (vi_dev_set_chn_buf_size(*(int *)(chn + 4),
				    *(int *)(chn + 0x60)) != 0) {
		ak_print(7, 1,
			 "[%s:%d] Failed to set vi channel[%d] buf size[%d]\n",
			 __func__, 0x4ee, *(int *)(chn + 4),
			 *(int *)(chn + 0x60));
		return -1;
	}
	ak_print(7, 4, "[%s:%d] set vi channel[%d] buf size[%d]\n",
		 __func__, 0x4ea, *(int *)(chn + 4), *(int *)(chn + 0x60));

	/* Channels 16..19 are not enabled here. */
	if ((unsigned int)(*(int *)(chn + 4) - 0x10) > 3)
		return vi_dev_set_chn_enable(*(int *)(chn + 4));
	return 0;
}

/*
 * Fill a video_input_frame from a queued frame record and attach a copy of
 * the motion detection statistics of the channel's device. The record layout
 * is kept as byte offsets: data +0xc, len +0x10, ts +0x18, seq_no +0x20,
 * phyaddr +0x34. frame->type is not written.
 */
static int vi_to_channel(struct video_input_frame *frame, void *entry, int chn_id)
{
	unsigned char *rec = entry;
	struct vpss_md_info md;
	int dev;

	if (frame == NULL || rec == NULL)
		return -1;

	if (*(unsigned long long *)(rec + 0x18) == 0 ||
	    *(unsigned int *)(rec + 0x10) == 0)
		ak_print(7, 2,
			 "[%s:%d] entry: %p ts=%llu main_len=%u seq=%lu\n",
			 __func__, 0xc03, rec,
			 *(unsigned long long *)(rec + 0x18),
			 *(unsigned int *)(rec + 0x10),
			 *(unsigned long *)(rec + 0x20));

	frame->vi_frame.data = *(unsigned char **)(rec + 0xc);
	frame->vi_frame.len = *(unsigned int *)(rec + 0x10);
	frame->vi_frame.ts = *(unsigned long long *)(rec + 0x18);
	frame->vi_frame.seq_no = *(unsigned long *)(rec + 0x20);
	frame->phyaddr = *(unsigned long *)(rec + 0x34);
	frame->mdinfo = NULL;

	if (chn_id == 17 || chn_id == 2 || chn_id == 3)
		dev = 1;
	else if (chn_id == 18 || chn_id == 4 || chn_id == 5)
		dev = 2;
	else if (chn_id == 19 || chn_id == 6 || chn_id == 7)
		dev = 3;
	else
		dev = 0;

	memset(&md, 0, sizeof(md));
	if (ak_vpss_md_get_stat(dev, &md) != 0)
		return 0;

	frame->mdinfo = ak_mem_alloc(MODULE_ID_VI, sizeof(md));
	if (frame->mdinfo != NULL)
		memcpy(frame->mdinfo, &md, sizeof(md));
	return 0;
}

/* Called with the device record as the second argument. Offsets used:
 * +0x4 device id, +0x18 and +0x20 scale a value, +0x60 is passed through. */
static int vi_set_capture_on(int arg1, unsigned char *dev)
{
	int value = *(int *)(dev + 0x18);
	int ret;

	if (*(int *)(dev + 0x20) == 1) {
		if (value < 0)
			value += 3;
		value >>= 2;
		if (value == 0)
			value = 1;
	}

	ret = vi_dev_capture_on(arg1, *(int *)(dev + 4), 1, *(int *)(dev + 0x60), value);
	if (ret == 0) {
		ak_print(7, 3, "[%s:%d] vi channel [%d] is started!\n", __func__, 0x7e4,
			 *(int *)(dev + 4));
		return 0;
	}

	ak_print(7, 1, "[%s:%d] vi channel [%d] capture on failed!\n", __func__, 0x7e7,
		 *(int *)(dev + 4));
	return ret;
}

/* Called with the channel record as the second argument. Offsets used:
 * +0x0 status, +0x4 channel id, +0x18 and +0x20 scale a value, +0x60 is cleared. */
static int vi_set_capture_off(int *dev_id, unsigned char *chn)
{
	int value;
	int ret;

	ak_print(7, 5, "[%s:%d] enter...\n", __func__, 0x7f4);
	if (chn == NULL)
		return -1;

	value = *(int *)(chn + 0x18);
	if (*(int *)(chn + 0x20) == 1) {
		value /= 4;
		if (value == 0)
			value = 1;
	}

	ret = vi_dev_capture_off(*dev_id, *(int *)(chn + 4), 3, value);
	*(int *)(chn + 0x60) = 0;
	ak_print(7, 3,
		 "[%s:%d] channel [%d] capture off, ret [%d], pchn->status[%d]\n",
		 __func__, 0x812, *(int *)(chn + 4), ret, *(int *)chn);
	ak_print(7, 5, "[%s:%d] leave..., ret=%d\n", __func__, 0x814, ret);
	return ret;
}

const char *ak_vi_get_version(void)
{
	return vi_version;
}

/* First free bit 0..7 of the stitch bitmap is claimed and returned; -1 if all are in use. */
int vi_find_stitch_id(void)
{
	unsigned int i;

	for (i = 0; i != 8; i++) {
		if (((global_stitch_id >> i) & 1) == 0) {
			global_stitch_id |= 1 << i;
			return (int)i;
		}
	}
	return -1;
}

/* Valid stitch ids are 1..7; anything else returns -1 without touching the bitmap. */
int vi_release_stitch_id(unsigned int stitch_id)
{
	if (stitch_id - 1 < 7) {
		global_stitch_id &= ~(1 << stitch_id);
		return 0;
	}
	return -1;
}

/* 20-byte device-control block. Head of the device list is at +0x4 and
 * nodes are linked through element+0x44. */
void *vi_find_device(int dev_id)
{
	unsigned char *head = vi_ctrl.bytes + 4;
	unsigned char *node = *(unsigned char **)head;

	while (node != head) {
		unsigned char *elem = node - 0x44;

		if (*(int *)(elem + 4) == dev_id) {
			ak_print(7, 5, "[%s:%d] old device\n", __func__, 0x11c);
			return elem;
		}
		node = *(unsigned char **)(elem + 0x44);
	}
	return NULL;
}

/*
 * vi_ctrl holds a circular list head at +0xc. Each entry is 0x3c bytes before
 * its list node: the channel key is at entry+0x4 and the node (whose first
 * word is the next pointer) is at entry+0x3c. Returns the entry or NULL.
 */
void *vi_find_channel(int channel)
{
	unsigned char *head = vi_ctrl.bytes + 0xc;
	unsigned char *node = *(unsigned char **)head;
	int key;

	if (node == head)
		return NULL;

	key = *(int *)(node - 0x38);
	for (;;) {
		if (channel == key)
			return node - 0x3c;
		node = *(unsigned char **)node;
		if (node == head)
			break;
		key = *(int *)(node - 0x38);
	}
	return NULL;
}

/* 20-byte device-control block. Second list head is at +0xc (next) and +0x10
 * (prev); element+0x3c is its node link. */
void *vi_register_channel(int dev_id)
{
	unsigned char *head_b = vi_ctrl.bytes + 0xc;
	unsigned char *old_tail;
	unsigned char *elem;

	elem = ak_mem_alloc_(7, 0x88, __func__, (long)ak_get_os_timestamp());
	if (elem == NULL) {
		/* The message ends in a backspace in stock, not in a newline. */
		ak_print(7, 1, "[%s:%d] Alloc memory failed!\b", __func__, 0x140);
		return NULL;
	}

	memset(elem, 0, 0x88);
	*(int *)(elem + 4) = dev_id;
	old_tail = *(unsigned char **)(vi_ctrl.bytes + 0x10);
	*(unsigned char **)(elem + 0x40) = old_tail;
	*(unsigned char **)(elem + 0x3c) = head_b;
	*(unsigned char **)(vi_ctrl.bytes + 0x10) = elem + 0x3c;
	*(unsigned char **)old_tail = elem + 0x3c;
	*(int *)(elem + 0x44) = 0;
	*(int *)(elem + 0x48) = 0;
	*(int *)(elem + 0x4c) = 0;
	*(unsigned char **)(elem + 0x50) = elem + 0x50;
	*(unsigned char **)(elem + 0x54) = elem + 0x50;
	return elem;
}

int ak_vi_open(VI_DEV dev_id)
{
	char buf[64];
	unsigned char *dev;
	int td_chn;

	if ((unsigned int)dev_id > 3) {
		ak_print(7, 1, "[%s:%d] Unsupport Dev id:[%d]\n",
			 __func__, 500, dev_id);
		return ERROR_VI_INVALID_DEVID;
	}
	ak_print(7, 3, "[%s:%d] register device, device id:[%d]\n",
		 __func__, 504, dev_id);

	if (vi_find_device(dev_id) != NULL) {
		ak_print(7, 4, "old device\n");
	} else {
		ak_print(7, 4, "new device\n");

		dev = ak_mem_alloc_(7, 100, REGISTER_FUNC,
				    ak_get_os_timestamp());
		if (dev == NULL) {
			ak_print(7, 1, "[%s:%d] No memory\n",
				 REGISTER_FUNC, 0x176);
			goto fail;
		}
		memset(dev, 0, 100);
		ak_print(7, 4, "[%s:%d] new dev=%p\n",
			 REGISTER_FUNC, 0x17b, dev);

		if (isp_open(dev_id) != 0) {
			ak_mem_free(dev);
			ak_print(7, 1, "[%s:%d] isp open device %d failed\n",
				 REGISTER_FUNC, 0x182, dev_id);
			goto fail;
		}
		if (vi_dev_open(dev_id) == -1) {
			isp_close(dev_id);
			ak_mem_free(dev);
			ak_print(7, 1, "[%s:%d] dev id[%d] open failed!\n",
				 REGISTER_FUNC, 0x18d, dev_id);
			goto fail;
		}

		if (dev_id == 1)
			td_chn = 0x11;
		else if (dev_id == 2)
			td_chn = 0x12;
		else if (dev_id == 3)
			td_chn = 0x13;
		else
			td_chn = 0x10;
		/* A failure here is only logged; registration goes on. */
		if (vi_dev_open_td_chn(td_chn) != 0)
			ak_print(7, 1,
				 "[%s:%d] Open channel [%d] device failed!\n",
				 REGISTER_FUNC, 0x19e, td_chn);

		*(int *)(dev + 4) = dev_id;
		list_add_tail((struct list_head *)(dev + 0x44),
			      (struct list_head *)(vi_ctrl.bytes + 4));
		*(int *)vi_ctrl.bytes += 1;
		ak_print(7, 4, "register vi device ok, dev_count=%d\n",
			 *(int *)vi_ctrl.bytes);
	}

	isp_fps_main(dev_id);

	/* The buffer is cleared twice, as in stock. */
	memset(buf, 0, sizeof(buf));
	memset(buf, 0, sizeof(buf));
	snprintf(buf, sizeof(buf), "vi_version=%s", vi_version);
	ak_debug_info(MODULE_ID_VI, DBG_TYPE_STAT, buf);
	memset(buf, 0, sizeof(buf));
	snprintf(buf, sizeof(buf), "vi%d=opened", dev_id);
	ak_debug_info(MODULE_ID_VI, DBG_TYPE_STAT, buf);
	return 0;

fail:
	ak_print(7, 1, "[%s:%d] register video device failed!\n",
		 __func__, 508);
	return ERROR_VI_DEV_REGISTER_FAIL;
}

int ak_vi_close(VI_DEV dev_id)
{
	unsigned char *dev;
	unsigned char *head = vi_ctrl.bytes + 0xc;
	unsigned char *node;
	unsigned char *main_chn = NULL;
	unsigned char *sub_chn = NULL;
	int id, td_chn;
	char buf[64];

	ak_print(7, 3, "[%s:%d] enter close vi\n", __func__, 0x21c);
	if ((unsigned int)dev_id > 3) {
		ak_print(7, 1, "[%s:%d] Unsupport Dev id:[%d]\n",
			 __func__, 0x222, dev_id);
		return 0x07000000;
	}
	dev = vi_find_device(dev_id);
	if (dev == NULL) {
		ak_print(7, 1,
			 "[%s:%d] Can't find the video device according to the dev id[%d]\n",
			 __func__, 0x277, dev_id);
		return 0x07000001;
	}
	if (*(int *)dev != 0) {
		ak_print(7, 1, "[%s:%d] the device [%d] is not disabled yet!\n",
			 __func__, 0x22e, dev_id);
		return 0x07000006;
	}

	id = *(int *)(dev + 4);
	if ((unsigned int)id <= 3) {
		for (node = *(unsigned char **)head; node != head;
		     node = *(unsigned char **)node) {
			unsigned char *chn = node - 0x3c;
			int chn_id = *(int *)(chn + 4);

			if (main_chn == NULL && chn_id == id * 2)
				main_chn = chn;
			if (sub_chn == NULL && chn_id == id * 2 + 1)
				sub_chn = chn;
			if (main_chn != NULL && sub_chn != NULL)
				break;
		}
		if (main_chn != NULL && *(int *)main_chn != 0) {
			ak_print(7, 1,
				 "[%s:%d] Device main channel[%d] is not disable, status [%d]!\n",
				 __func__, 0x24f, *(int *)(main_chn + 4),
				 *(int *)main_chn);
			return 0x0700000c;
		}
		if (sub_chn != NULL && *(int *)sub_chn != 0) {
			ak_print(7, 1,
				 "[%s:%d] Device sub channel[%d] is not disable, status [%d]!\n",
				 __func__, 0x255, *(int *)(sub_chn + 4),
				 *(int *)sub_chn);
			return 0x0700000c;
		}
		if (main_chn != NULL) {
			list_del_init((struct list_head *)(main_chn + 0x3c));
			ak_mem_free(main_chn);
		}
		if (sub_chn != NULL) {
			list_del_init((struct list_head *)(sub_chn + 0x3c));
			ak_mem_free(sub_chn);
		}
	}

	id = *(int *)(dev + 4);
	if ((unsigned int)id <= 3) {
		for (node = *(unsigned char **)head; node != head;
		     node = *(unsigned char **)node) {
			unsigned char *chn = node - 0x3c;

			if (*(int *)(chn + 4) != id + 16)
				continue;
			/* Main and sub channels have already been unregistered. */
			if (*(int *)chn != 0) {
				ak_print(7, 1,
					 "[%s:%d] Device third channel[%d] is not disable, status [%d]!\n",
					 __func__, 0x26e, *(int *)(chn + 4),
					 *(int *)chn);
				return 0x0700000c;
			}
			list_del_init((struct list_head *)(chn + 0x3c));
			ak_mem_free(chn);
			break;
		}
	}

	if (*(void **)(dev + 8) != NULL) {
		munmap(*(void **)(dev + 8), *(size_t *)(dev + 0x50));
		*(void **)(dev + 8) = NULL;
	}
	isp_close(*(int *)(dev + 4));
	id = *(int *)(dev + 4);
	td_chn = (unsigned int)id <= 3 ? id + 16 : 16;
	vi_dev_close_td_chn(td_chn);
	vi_dev_close(*(int *)(dev + 4));
	--*(int *)vi_ctrl.bytes;
	list_del_init((struct list_head *)(dev + 0x44));
	ak_mem_free(dev);
	ak_print(7, 4, "[%s:%d] unregister done\n", "vi_unregister_device", 0x1e5);

	memset(buf, 0, sizeof(buf));
	memset(buf, 0, sizeof(buf));
	snprintf(buf, sizeof(buf), "vi%d=closed", dev_id);
	ak_debug_info(MODULE_ID_VI, DBG_TYPE_STAT, buf);
	memset(buf, 0, sizeof(buf));
	snprintf(buf, sizeof(buf), "vi%d_load_cfg=false", dev_id);
	ak_debug_info(MODULE_ID_VI, DBG_TYPE_STAT, buf);
	return 0;
}

int ak_vi_load_sensor_cfg_ex(VI_DEV dev_id, const char *config_file,
			     enum ak_vi_daynight_mode mode)
{
	char buf[64];
	unsigned char *dev;
	int ret;

	if ((unsigned int)dev_id > 3) {
		ak_print(7, 1, "[%s:%d] Unsupport Dev id:[%d]\n",
			 __func__, 0x2a3, dev_id);
		return ERROR_VI_INVALID_DEVID;
	}
	if ((unsigned int)mode >= VI_MODE_NUM) {
		ak_print(7, 1, "[%s:%d] Unsupport mode:[%d]\n",
			 __func__, 0x2a9, mode);
		return ERROR_TYPE_INVALID_ARG;
	}
	dev = vi_find_device(dev_id);
	if (dev == NULL) {
		ak_print(7, 1,
			 "[%s:%d] Can't find the video device according to the dev id[%d]\n",
			 __func__, 0x2b2, dev_id);
		return ERROR_VI_DEVID_NOT_OPEN;
	}
	ret = isp_match_sensor_cfgfile(dev_id, config_file, mode);
	if (ret != 0)
		return ret;

	*(int *)(dev + 0x4c) = 1;
	/* The buffer is cleared twice, as in stock. */
	memset(buf, 0, sizeof(buf));
	memset(buf, 0, sizeof(buf));
	snprintf(buf, sizeof(buf), "vi%d_load_cfg=true", dev_id);
	ak_debug_info(MODULE_ID_VI, DBG_TYPE_STAT, buf);
	return 0;
}

int ak_vi_load_sensor_cfg(VI_DEV dev_id, const char *config_file)
{
	/* Tail call with mode 0, VI_MODE_DAY_OUTDOOR. */
	return ak_vi_load_sensor_cfg_ex(dev_id, config_file, VI_MODE_DAY_OUTDOOR);
}

int ak_vi_get_sensor_resolution(VI_DEV dev_id, RECTANGLE_S *res)
{
	if ((unsigned int)dev_id > 3) {
		ak_print(7, 1, "[%s:%d] Unsupport Dev id:[%d]\n",
			 __func__, 0x2d1, dev_id);
		return 0x7000000;
	}
	if (res == NULL) {
		ak_print(7, 1, "[%s:%d] Input res is NULL!\n",
			 __func__, 0x2d6);
		return 0x101;
	}
	if (vi_find_device(dev_id) == NULL) {
		ak_print(7, 1,
			 "[%s:%d] Can't find the video device according to the dev id[%d]\n",
			 __func__, 0x2dc, dev_id);
		return 0x07000001;
	}
	return vi_dev_get_sensor_crop(dev_id, &res->width, &res->height);
}

/* 20-byte device-control block. Head of the device list is at +0x4 and
 * nodes are linked through element+0x44. The VI_DEV_ATTR copy lives at
 * element+0xc (0x38 bytes). */
int ak_vi_get_dev_attr(VI_DEV dev_id, VI_DEV_ATTR *dev_attr)
{
	unsigned char *head = vi_ctrl.bytes + 4;
	unsigned char *node;

	if ((unsigned int)dev_id > 3) {
		ak_print(7, 1, "[%s:%d] Unsupport Dev id:[%d]\n", __func__, 0x40a, dev_id);
		return 0x7000000;
	}
	if (dev_attr == NULL) {
		ak_print(7, 1, "[%s:%d] dev_attr is NULL!\n", __func__, 0x410);
		return 0x101;
	}

	node = *(unsigned char **)head;
	while (node != head) {
		unsigned char *elem = node - 0x44;

		if (*(int *)(elem + 4) == dev_id) {
			memcpy(dev_attr, elem + 0xc, 0x38);
			return 0;
		}
		node = *(unsigned char **)(elem + 0x44);
	}

	ak_print(7, 1, "[%s:%d] Can't find the video device according to the dev id[%d]\n",
		 __func__, 0x419, dev_id);
	return 0x7000001;
}

/* 20-byte device-control block. Second list head is at +0xc; element+0x3c is
 * its node link. */
int ak_vi_get_chn_attr_ex(VI_CHN chn_id, VI_CHN_ATTR_EX *chn_attr)
{
	unsigned char *head;
	unsigned char *node;

	/* Only channels whose bit is set in 0xff0f00ff are valid. */
	if ((unsigned int)chn_id >= 0x20 ||
	    ((0xff0f00ffU >> (chn_id & 0xff)) & 1) == 0) {
		ak_print(7, 1, "[%s:%d]  vi_chn is incorrect[%d]\n",
			 __func__, 0x530, chn_id);
		return 0x07000004;
	}
	if (chn_attr == NULL) {
		ak_print(7, 1,
			 "[%s:%d]  channel attribute argement is invalid!\n",
			 __func__, 0x536);
		return 0x101;
	}

	head = vi_ctrl.bytes + 0xc;
	for (node = *(unsigned char **)head; node != head;
	     node = *(unsigned char **)node) {
		unsigned char *elem = node - 0x3c;

		if (*(int *)(elem + 4) == chn_id) {
			/* The channel record holds the attributes at +0x8. */
			memcpy(chn_attr, elem + 8, sizeof(*chn_attr));
			return 0;
		}
	}

	ak_print(7, 1, "[%s:%d] Channel [%d] is not existed!\n",
		 __func__, 0x53e, chn_id);
	return 0x0700000a;
}

int ak_vi_get_chn_attr(VI_CHN chn_id, VI_CHN_ATTR *chn_attr)
{
	VI_CHN_ATTR_EX chn_attr_ex;
	int ret;

	/* Only channels whose bit is set in 0xff0f00ff are valid. */
	if ((unsigned int)chn_id >= 0x20 ||
	    ((0xff0f00ffU >> (chn_id & 0xff)) & 1) == 0) {
		ak_print(7, 1, "[%s:%d]  vi_chn is incorrect[%d]\n",
			 __func__, 0x50d, chn_id);
		return 0x07000004;
	}
	if (chn_attr == NULL) {
		ak_print(7, 1,
			 "[%s:%d]  channel attribute argement is invalid!\n",
			 __func__, 0x514);
		return 0x101;
	}
	memset(&chn_attr_ex, 0, 0x34);
	ret = ak_vi_get_chn_attr_ex(chn_id, &chn_attr_ex);
	if (ret != 0)
		return ret;
	/* 0x14 bytes: the VI_CHN_ATTR prefix of VI_CHN_ATTR_EX. */
	memcpy(chn_attr, &chn_attr_ex, 0x14);
	return 0;
}

int vi_set_third_chn_attr(int chn_id, VI_CHN_ATTR_EX *attr)
{
	char buf[64];
	unsigned char *dev;
	unsigned char *head;
	unsigned char *node;
	unsigned char *master;
	unsigned char *chn;
	int master_id;
	int format;
	int ret;

	/* Only the third (TD) channels 16..19. */
	if ((unsigned int)(chn_id - 0x10) > 3) {
		ak_print(7, 1, "[%s:%d]  vi_chn is incorrect[%d]\n",
			 __func__, 0x556, chn_id);
		return ERROR_VI_INVALID_CHNID;
	}
	if (attr == NULL) {
		ak_print(7, 1,
			 "[%s:%d]  channel attribute argement is invalid!\n",
			 __func__, 0x55c);
		return 0x101;
	}
	if (chn_id != attr->chn_id) {
		ak_print(7, 1,
			 "[%s:%d] chn id [%d] is not match the chn id in attr[%d]\n",
			 __func__, 0x563, chn_id, attr->chn_id);
		return ERROR_VI_CHANNEL_ID_NOT_MATCH;
	}

	if (chn_id == 0x10)
		dev = vi_find_device(0);
	else if (chn_id == 0x11)
		dev = vi_find_device(1);
	else
		dev = vi_find_device(chn_id == 0x12 ? 2 : 3);
	if (dev == NULL) {
		ak_print(7, 1,
			 "[%s:%d] Channel [%d] is master Device is not open yet!\n",
			 __func__, 0x57d, chn_id);
		return ERROR_VI_CHANNEL_DEVICE_NOT_OPEN;
	}
	if (*(int *)(dev + 0x4c) == 0) {
		ak_print(7, 1, "[%s:%d] dev id[%d] isp conf not loaded!\n",
			 __func__, 0x584, *(int *)(dev + 4));
		return ERROR_VI_ISP_CONF_NOT_LOADED;
	}

	/* The sub channel of the same device must exist already. */
	if (chn_id == 0x11)
		master_id = 3;
	else if (chn_id == 0x12)
		master_id = 5;
	else if (chn_id == 0x13)
		master_id = 7;
	else
		master_id = 1;

	head = vi_ctrl.bytes + 0xc;
	master = NULL;
	for (node = *(unsigned char **)head; node != head;
	     node = *(unsigned char **)node) {
		if (*(int *)(node - 0x3c + 4) == master_id) {
			master = node - 0x3c;
			break;
		}
	}
	if (master == NULL) {
		ak_print(7, 1,
			 "[%s:%d] Channel [%d] is master Channel[%d] is not resigter yet!\n",
			 __func__, 0x596, chn_id, master_id);
		return ERROR_VI_CHANNEL_NOT_EXIST;
	}

	/* The channel's VI_CHN_ATTR_EX copy starts at +0x8: res at +0x10. */
	if (attr->res.width != *(int *)(master + 0x10) / 2 ||
	    attr->res.height != *(int *)(master + 0x14) / 2) {
		ak_print(7, 1,
			 "[%s:%d] the channel resolution param w:[%d] h:[%d] is invalid, should be half of sub chn:[%d]h:[%d]!\n",
			 __func__, 0x5a5, attr->res.width, attr->res.height,
			 *(int *)(master + 0x10), *(int *)(master + 0x14));
		return 0x101;
	}
	if ((unsigned int)(attr->frame_depth - 1) > 3) {
		ak_print(7, 1,
			 "[%s:%d] the channel frame depth [%d] is out of range [%d - %d]\n",
			 __func__, 0x5ad, attr->frame_depth, 1, 4);
		return 0x101;
	}

	chn = NULL;
	for (node = *(unsigned char **)head; node != head;
	     node = *(unsigned char **)node) {
		if (*(int *)(node - 0x3c + 4) == chn_id) {
			chn = node - 0x3c;
			break;
		}
	}
	if (chn == NULL) {
		chn = vi_register_channel(chn_id);
		if (chn == NULL) {
			ak_print(7, 1,
				 "[%s:%d] register vi channel [%d] failed!\n",
				 __func__, 0x5bb, chn_id);
			return ERROR_VI_CHANNEL_REGISTER_FAIL;
		}
		ak_print(7, 4, "[%s:%d] success register vi channel[%d]\n",
			 __func__, 0x5bf, chn_id);
	}

	switch (*(int *)(dev + 0x1c)) {
	case 1:
		format = 1;
		break;
	case 3:
		format = 3;
		break;
	case 4:
		format = 4;
		break;
	default:
		format = 0;
		break;
	}

	ret = vi_set_channel_attr(chn, attr, format);
	if (ret != 0) {
		/* The record is dropped even if it existed before this call. */
		list_del_init((struct list_head *)(chn + 0x3c));
		ak_mem_free(chn);
		return ret;
	}

	/* The buffer is cleared twice the first time, as in stock. */
	memset(buf, 0, sizeof(buf));
	memset(buf, 0, sizeof(buf));
	snprintf(buf, sizeof(buf), "chn%d_id=%d", chn_id, chn_id);
	ak_debug_info(MODULE_ID_VI, DBG_TYPE_PARAM, buf);
	memset(buf, 0, sizeof(buf));
	snprintf(buf, sizeof(buf), "chn%d_frame_rate=%d", chn_id,
		 attr->frame_rate);
	ak_debug_info(MODULE_ID_VI, DBG_TYPE_PARAM, buf);
	memset(buf, 0, sizeof(buf));
	snprintf(buf, sizeof(buf), "chn%d_res=[%d*%d]", chn_id,
		 attr->res.width, attr->res.height);
	ak_debug_info(MODULE_ID_VI, DBG_TYPE_PARAM, buf);
	memset(buf, 0, sizeof(buf));
	snprintf(buf, sizeof(buf), "chn%d_frame_depth=%d", chn_id,
		 attr->frame_depth);
	ak_debug_info(MODULE_ID_VI, DBG_TYPE_PARAM, buf);
	memset(buf, 0, sizeof(buf));
	snprintf(buf, sizeof(buf), "chn%d_data_type=%d", chn_id,
		 attr->data_type);
	ak_debug_info(MODULE_ID_VI, DBG_TYPE_PARAM, buf);
	memset(buf, 0, sizeof(buf));
	snprintf(buf, sizeof(buf), "chn%d_crop=[%d:%d:%d:%d]", chn_id,
		 attr->crop.left, attr->crop.top, attr->crop.width,
		 attr->crop.height);
	ak_debug_info(MODULE_ID_VI, DBG_TYPE_PARAM, buf);
	return 0;
}

int ak_vi_reset_chn_crop(VI_CHN chn_id, struct crop_info *crop, int step)
{
	unsigned char *dev;
	unsigned char *head;
	unsigned char *node;
	unsigned char *elem;

	/* Valid channels: 0..7 and 16..19. */
	if ((unsigned int)chn_id - 0x10 > 3 && (unsigned int)chn_id > 7) {
		ak_print(7, 1, "[%s:%d]  vi_chn is incorrect[%d]\n",
			 __func__, 0x63a, chn_id);
		return ERROR_VI_INVALID_CHNID;
	}
	if (crop == NULL || (unsigned int)(step - 1) > 99) {
		ak_print(7, 1,
			 "[%s:%d] Input param invalid, step valid range [1:100]!\n",
			 __func__, 0x641);
		return ERROR_VI_INVALID_CHNID;
	}

	/* Stock only tells device 0 (channels 0, 1, 16) from device 1. */
	dev = vi_find_device(!(chn_id == 0x10 || chn_id <= 1));
	if (dev == NULL) {
		ak_print(7, 1,
			 "[%s:%d] Channel [%d] is master Device is not open yet!\n",
			 __func__, 0x652, chn_id);
		return ERROR_VI_CHANNEL_DEVICE_NOT_OPEN;
	}

	head = vi_ctrl.bytes + 0xc;
	for (node = *(unsigned char **)head; node != head;
	     node = *(unsigned char **)(node)) {
		elem = node - 0x3c;
		if (*(int *)(elem + 4) == chn_id)
			goto found;
	}
	ak_print(7, 1, "[%s:%d] Channel [%d] is not existed!\n",
		 __func__, 0x65b, chn_id);
	return ERROR_VI_CHANNEL_NOT_EXIST;

found:
	/* dev+0x28/+0x2c bound the crop; elem+0x10/+0x14 are its minimum. */
	if (crop->left < 0 || crop->top < 0 ||
	    crop->width <= 0 || crop->height <= 0 ||
	    crop->left > *(int *)(dev + 0x28) ||
	    crop->top > *(int *)(dev + 0x2c) ||
	    crop->left + crop->width > *(int *)(dev + 0x28) ||
	    crop->top + crop->height > *(int *)(dev + 0x2c) ||
	    crop->width < *(int *)(elem + 0x10) / 2 ||
	    crop->height < *(int *)(elem + 0x14) / 2) {
		ak_print(7, 1,
			 "[%s:%d] Chn crop info left[%d] top[%d] w[%d] h[%d] is invalid!\n",
			 __func__, 0x66c, crop->left, crop->top, crop->width,
			 crop->height);
		return 0x101;
	}
	/* Odd channels below 16, and all channels from 16 up. */
	if (((chn_id > 15 ? chn_id | 1 : chn_id) & 1) &&
	    (crop->width < *(int *)(elem + 0x10) ||
	     crop->height < *(int *)(elem + 0x14))) {
		ak_print(7, 1,
			 "[%s:%d] Chn crop info left[%d] top[%d] w[%d] h[%d] is invalid!\n",
			 __func__, 0x677, crop->left, crop->top, crop->width,
			 crop->height);
		return 0x101;
	}

	if (vi_dev_reset_chn_crop(chn_id, crop->left, crop->top, crop->width,
				  crop->height, step) != 0) {
		ak_print(7, 1,
			 "[%s:%d] Failed to set vi channel[%d] crop: left[%d] top[%d] w[%d] h[%d]\n",
			 __func__, 0x685, chn_id, crop->left, crop->top,
			 crop->width, crop->height);
		return ERROR_VI_RESET_CHN_CROP_FAIL;
	}
	ak_print(7, 4,
		 "[%s:%d] set vi channel[%d] crop: left[%d] top[%d] w[%d] h[%d]\n",
		 __func__, 0x680, chn_id, crop->left, crop->top, crop->width,
		 crop->height);
	memcpy(elem + 0x24, crop, 0x10);
	return 0;
}

/*
 * Device element: enable state at +0x0, device id at +0x4, the width and height
 * that bound the channel crop at +0x28/+0x2c, "isp conf loaded" flag at +0x4c.
 * Channel element: channel id at +0x4, a VI_CHN_ATTR_EX copy at +0x8,
 * slice_num at +0x58, block_num at +0x5c, buffer size at +0x60.
 *
 * chn_attr is also written: res, max_res and an all-zero crop are replaced by
 * the aligned or default values.
 */
int ak_vi_set_chn_attr_ex(VI_CHN chn_id, VI_CHN_ATTR_EX *chn_attr)
{
	unsigned char *dev;
	unsigned char *head;
	unsigned char *node;
	unsigned char *elem;
	int is_td_chn = (unsigned int)chn_id - 0x10 <= 3;
	int width, height;
	int max_width, max_height;
	int dev_id;
	int format;
	int slice_num;
	int ret;
	char buf[64];

	/* Valid channels: 0..7 and 16..19. */
	if (!is_td_chn && (unsigned int)chn_id > 7) {
		ak_print(7, 1, "[%s:%d]  vi_chn is incorrect[%d]\n",
			 __func__, 0x6ad, chn_id);
		return ERROR_VI_INVALID_CHNID;
	}
	if (chn_attr == NULL) {
		ak_print(7, 1,
			 "[%s:%d]  channel attribute argement is invalid!\n",
			 __func__, 0x6b3);
		return 0x101;
	}
	if (chn_id != chn_attr->chn_id) {
		ak_print(7, 1,
			 "[%s:%d] chn id [%d] is not match the chn id in attr[%d]\n",
			 __func__, 0x6ba, chn_id, chn_attr->chn_id);
		return ERROR_VI_CHANNEL_ID_NOT_MATCH;
	}

	if (chn_id == 0x10 || chn_id == 0 || chn_id == 1)
		dev_id = 0;
	else if (chn_id == 0x11 || chn_id == 2 || chn_id == 3)
		dev_id = 1;
	else if (chn_id == 0x12 || chn_id == 4 || chn_id == 5)
		dev_id = 2;
	else
		dev_id = 3;
	dev = vi_find_device(dev_id);
	if (dev == NULL) {
		ak_print(7, 1,
			 "[%s:%d] Channel [%d] is master Device is not open yet!\n",
			 __func__, 0x6d9, chn_id);
		return ERROR_VI_CHANNEL_DEVICE_NOT_OPEN;
	}
	if (*(int *)(dev + 0x4c) == 0) {
		ak_print(7, 1, "[%s:%d] dev id[%d] isp conf not loaded!\n",
			 __func__, 0x6e0, *(int *)(dev + 4));
		return ERROR_VI_ISP_CONF_NOT_LOADED;
	}

	if (chn_attr->max_res.width == 0)
		chn_attr->max_res.width = chn_attr->res.width;
	if (chn_attr->max_res.height == 0)
		chn_attr->max_res.height = chn_attr->res.height;

	width = chn_attr->res.width;
	height = chn_attr->res.height;
	max_width = chn_attr->max_res.width;
	max_height = chn_attr->max_res.height;
	if (!is_td_chn) {
		width = (width + 31) & ~31;
		height = (height + 7) & ~7;
		max_width = (max_width + 31) & ~31;
		max_height = (max_height + 7) & ~7;
	}

	/* Both messages print the resolution as given, before alignment. */
	if (width <= 17 || height <= 17 ||
	    max_width < width || max_height < height) {
		ak_print(7, 1,
			 "[%s:%d] the channel resolution param w:[%d] h:[%d] is invalid, larger than the dev max w:[%d]h:[%d]!\n",
			 __func__, 0x706, chn_attr->res.width,
			 chn_attr->res.height, max_width, max_height);
		return 0x101;
	}
	chn_attr->max_res.width = max_width;
	chn_attr->max_res.height = max_height;
	if (is_td_chn && (width > 640 || height > 480)) {
		ak_print(7, 1,
			 "[%s:%d] the channel resolution param w:[%d] h:[%d] is invalid, larger than the chip limitation w:[%d]h:[%d]!\n",
			 __func__, 0x716, chn_attr->res.width,
			 chn_attr->res.height, 640, 480);
		return 0x101;
	}

	if (chn_attr->frame_depth < 1 || chn_attr->frame_depth > 4) {
		ak_print(7, 1,
			 "[%s:%d] the channel[%d] frame depth [%d] is out of range [%d - %d]\n",
			 __func__, 0x723, chn_attr->chn_id,
			 chn_attr->frame_depth, 1, 4);
		return 0x101;
	}

	chn_attr->res.width = width;
	chn_attr->res.height = height;

	/* frame_rate: numerator in the low half, denominator in the high half. */
	if (chn_attr->frame_rate < 0 ||
	    (chn_attr->frame_rate != 0 &&
	     (chn_attr->frame_rate & 0xffff) == 0)) {
		ak_print(7, 1,
			 "[%s:%d] the channel frame rate [%d] is inavlid! \n",
			 __func__, 0x72c, chn_attr->frame_rate);
		return 0x101;
	}
	if (chn_attr->frame_rate != 0) {
		int frame_num = chn_attr->frame_rate & 0xffff;
		int frame_den = chn_attr->frame_rate >> 16;
		int interval = (frame_den < 1 ? 1 : frame_den) * 1000 /
			       frame_num;

		ak_print(7, 4,
			 "[%s:%d] chn[%d] frame_rate[%d] frame_num[%d],frame_den[%d], interval[%d]\n",
			 __func__, 0x737, chn_id, chn_attr->frame_rate,
			 frame_num, frame_den, interval);
	}

	if ((unsigned int)chn_attr->data_type > VI_DATA_TYPE_RGB_LINEINTL) {
		ak_print(7, 1,
			 "[%s:%d] the chn data type [%d] is inavlid! \n",
			 __func__, 0x73d, chn_attr->data_type);
		return 0x101;
	}

	if (chn_attr->crop.width == 0 && chn_attr->crop.height == 0 &&
	    chn_attr->crop.left == 0 && chn_attr->crop.top == 0) {
		chn_attr->crop.width = *(int *)(dev + 0x28);
		chn_attr->crop.height = *(int *)(dev + 0x2c);
	} else if (chn_attr->crop.left < 0 || chn_attr->crop.top < 0 ||
		   chn_attr->crop.width <= 0 || chn_attr->crop.height <= 0 ||
		   chn_attr->crop.left > *(int *)(dev + 0x28) ||
		   chn_attr->crop.top > *(int *)(dev + 0x2c) ||
		   chn_attr->crop.left + chn_attr->crop.width >
			   *(int *)(dev + 0x28) ||
		   chn_attr->crop.top + chn_attr->crop.height >
			   *(int *)(dev + 0x2c) ||
		   chn_attr->crop.width < chn_attr->res.width / 2 ||
		   chn_attr->crop.height < chn_attr->res.height / 2) {
		ak_print(7, 1,
			 "[%s:%d] Chn crop info left[%d] top[%d] w[%d] h[%d] is invalid!\n",
			 __func__, 0x757, chn_attr->crop.left,
			 chn_attr->crop.top, chn_attr->crop.width,
			 chn_attr->crop.height);
		return 0x101;
	}

	/* Three slices of a quarter height, rounded up to 32 lines, must not
	 * already cover the whole frame. */
	if (chn_attr->mode == SLICE_MODE) {
		int slice_height = (chn_attr->res.height / 4 + 31) / 32 * 32;

		if ((unsigned int)(slice_height * 3) >=
		    (unsigned int)chn_attr->res.height) {
			ak_print(7, 1,
				 "[%s:%d] Height %d can not suport slice mode .\n",
				 __func__, 0x761, chn_attr->res.height);
			return 0x101;
		}
	}

	head = vi_ctrl.bytes + 0xc;
	elem = NULL;
	for (node = *(unsigned char **)head; node != head;
	     node = *(unsigned char **)node) {
		if (*(int *)(node - 0x3c + 4) == chn_id) {
			elem = node - 0x3c;
			break;
		}
	}
	if (elem == NULL) {
		elem = vi_register_channel(chn_id);
		if (elem == NULL) {
			ak_print(7, 1,
				 "[%s:%d] register vi channel [%d] failed!\n",
				 __func__, 0x76d, chn_id);
			return ERROR_VI_CHANNEL_REGISTER_FAIL;
		}
		ak_print(7, 4, "[%s:%d] success register vi channel[%d]\n",
			 __func__, 0x771, chn_id);
	} else if (*(int *)dev == 1) {
		VI_CHN_ATTR_EX *old_attr = (VI_CHN_ATTR_EX *)(elem + 8);

		if (chn_attr->max_res.width != old_attr->max_res.width ||
		    chn_attr->max_res.height != old_attr->max_res.height ||
		    chn_attr->data_type != old_attr->data_type) {
			ak_print(7, 1,
				 "[%s:%d] Original max resolution[%d*%d] or datatype[%d] should not be change after device is enable\n",
				 __func__, 0x77e, old_attr->max_res.width,
				 old_attr->max_res.height,
				 old_attr->data_type);
			return 0x101;
		}
	}

	/* Stock has this switch as the lookup table CSWTCH.126 (.rodata+0x204),
	 * which it reaches from vi_set_channel_attr's __func__ at .rodata+0x0. */
	(void)"vi_set_channel_attr";
	switch (chn_attr->data_type) {
	case VI_DATA_TYPE_YUV420P:
		format = 1;
		break;
	case VI_DATA_TYPE_RAW:
		format = 3;
		break;
	case VI_DATA_TYPE_RGB_LINEINTL:
		format = 4;
		break;
	case VI_DATA_TYPE_RGB:
	default:
		format = 0;
		break;
	}
	ret = vi_set_channel_attr(elem, chn_attr, format);
	if (ret != 0)
		return ret;

	/* The buffer is cleared twice, as in stock. */
	memset(buf, 0, sizeof(buf));
	memset(buf, 0, sizeof(buf));
	snprintf(buf, sizeof(buf), "chn%d_id=%d", chn_id, chn_id);
	ak_debug_info(MODULE_ID_VI, DBG_TYPE_PARAM, buf);

	memset(buf, 0, sizeof(buf));
	snprintf(buf, sizeof(buf), "chn%d_frame_rate=%d", chn_id,
		 chn_attr->frame_rate);
	ak_debug_info(MODULE_ID_VI, DBG_TYPE_PARAM, buf);

	memset(buf, 0, sizeof(buf));
	snprintf(buf, sizeof(buf), "chn%d_res=[%d*%d]", chn_id,
		 chn_attr->res.width, chn_attr->res.height);
	ak_debug_info(MODULE_ID_VI, DBG_TYPE_PARAM, buf);

	memset(buf, 0, sizeof(buf));
	snprintf(buf, sizeof(buf), "chn%d_frame_depth=%d", chn_id,
		 chn_attr->frame_depth);
	ak_debug_info(MODULE_ID_VI, DBG_TYPE_PARAM, buf);

	memset(buf, 0, sizeof(buf));
	snprintf(buf, sizeof(buf), "chn%d_data_type=%d", chn_id,
		 chn_attr->data_type);
	ak_debug_info(MODULE_ID_VI, DBG_TYPE_PARAM, buf);

	memset(buf, 0, sizeof(buf));
	snprintf(buf, sizeof(buf), "chn%d_crop=[%d:%d:%d:%d]", chn_id,
		 chn_attr->crop.left, chn_attr->crop.top,
		 chn_attr->crop.width, chn_attr->crop.height);
	ak_debug_info(MODULE_ID_VI, DBG_TYPE_PARAM, buf);

	memset(buf, 0, sizeof(buf));
	snprintf(buf, sizeof(buf), "chn%d_slice_num=[%d]", chn_id,
		 *(int *)(elem + 0x58));
	ak_debug_info(MODULE_ID_VI, DBG_TYPE_PARAM, buf);

	memset(buf, 0, sizeof(buf));
	snprintf(buf, sizeof(buf), "chn%d_block_num=[%d]", chn_id,
		 *(int *)(elem + 0x5c));
	ak_debug_info(MODULE_ID_VI, DBG_TYPE_PARAM, buf);

	memset(buf, 0, sizeof(buf));
	slice_num = *(int *)(elem + 0x58);
	if (slice_num == 0)
		slice_num = 1;
	snprintf(buf, sizeof(buf), "chn%d_buf_len=[%d]", chn_id,
		 (*(int *)(elem + 0x60) / slice_num + 31) & ~31);
	ak_debug_info(MODULE_ID_VI, DBG_TYPE_PARAM, buf);
	return 0;
}

int ak_vi_set_chn_attr(VI_CHN chn_id, VI_CHN_ATTR *chn_attr)
{
	VI_CHN_ATTR_EX chn_attr_ex;
	unsigned int idx = (unsigned int)chn_id - 0x10;

	/* Valid channels: 0..7 and 16..19. */
	if (idx > 3 && (unsigned int)chn_id > 7) {
		ak_print(7, 1, "[%s:%d]  vi_chn is incorrect[%d]\n",
			 __func__, 0x612, chn_id);
		return 0x07000004;
	}
	if (chn_attr == NULL) {
		ak_print(7, 1,
			 "[%s:%d]  channel attribute argement is invalid!\n",
			 __func__, 0x618);
		return 0x101;
	}
	memset(&chn_attr_ex, 0, 0x34);
	/* 0x14 bytes: the VI_CHN_ATTR prefix of VI_CHN_ATTR_EX. */
	memcpy(&chn_attr_ex, chn_attr, 0x14);
	return ak_vi_set_chn_attr_ex(chn_id, &chn_attr_ex);
}

int ak_vi_enable_chn(VI_CHN chn_id)
{
	unsigned char *head;
	unsigned char *node;
	unsigned char *elem;
	unsigned char *dev;
	char info[64];
	int buf_num;

	/* Only channels whose bit is set in 0xff0f00ff are valid. */
	if ((unsigned int)chn_id >= 0x20 ||
	    ((0xff0f00ffU >> (chn_id & 0xff)) & 1) == 0) {
		ak_print(7, 1, "[%s:%d]  vi_chn is incorrect[%d]\n",
			 __func__, 0x826, chn_id);
		return 0x07000004;
	}

	/* Channels 24..31 are stitch channels. */
	if (chn_id > 23) {
		unsigned int i;

		head = vi_ctrl.bytes + 0xc;
		for (node = *(unsigned char **)head; node != head;
		     node = *(unsigned char **)node) {
			elem = node - 0x3c;
			if (*(int *)(elem + 4) == chn_id)
				goto found_stitch;
		}
		ak_print(7, 1, "[%s:%d] Channel [%d] is not existed!\n",
			 __func__, 0x832, chn_id);
		return 0x0700000a;

found_stitch:
		/* +0x64 is the stitch role: 2 marks a master stitch channel. */
		if (*(int *)(elem + 0x64) != 2) {
			ak_print(7, 1,
				 "[%s:%d] Channel [%d] is not a master stitch chn!\n",
				 __func__, 0x839, chn_id);
			return 0x101;
		}

		/*
		 * +0x70 is the number of bound channels and their ids start at
		 * +0x74. All of them have to be enabled.
		 */
		for (i = 0; i < *(unsigned int *)(elem + 0x70); i++) {
			int src_id = *((int *)(elem + 0x74) + i);
			unsigned char *src;

			for (node = *(unsigned char **)head; node != head;
			     node = *(unsigned char **)node) {
				src = node - 0x3c;
				if (*(int *)(src + 4) == src_id)
					goto found_src;
			}
			ak_print(7, 1,
				 "[%s:%d] Stitch Src Channel [%d] is not existed!\n",
				 __func__, 0x847, src_id);
			return 0x0700000a;

found_src:
			if (*(int *)src != 1) {
				ak_print(7, 1,
					 "[%s:%d] Stitch Src VI channel [%d] should be enable first!\n",
					 __func__, 0x84f, src_id);
				return 0x0700000b;
			}
		}

		*(int *)elem = 1;
		memset(info, 0, sizeof(info));
		snprintf(info, sizeof(info), "chn%d_status", chn_id);
		ak_dbg_json(MODULE_ID_VI, DBG_TYPE_STAT, DBG_ACT_ADD_STR, info,
			    "enabled");
		return 0;
	}

	if (chn_id == 16 || chn_id <= 1)
		dev = vi_find_device(0);
	else if (chn_id == 17 || chn_id <= 3)
		dev = vi_find_device(1);
	else if (chn_id == 18 || chn_id <= 5)
		dev = vi_find_device(2);
	else if (chn_id == 19 || chn_id <= 7)
		dev = vi_find_device(3);
	else
		dev = NULL;

	if (dev == NULL) {
		ak_print(7, 1,
			 "[%s:%d] Channel [%d] is master Device is not open yet!\n",
			 __func__, 0x878, chn_id);
		return 0x07000009;
	}
	if (*(int *)dev != 1) {
		ak_print(7, 1, "[%s:%d] vi device should be enable first!\n",
			 __func__, 0x87e);
		return 0x07000005;
	}
	if (*(int *)(dev + 0x4c) == 0) {
		ak_print(7, 1, "[%s:%d] dev id[%d] isp conf not loaded!\n",
			 __func__, 0x885, *(int *)(dev + 4));
		return 0x07000010;
	}

	head = vi_ctrl.bytes + 0xc;
	for (node = *(unsigned char **)head; node != head;
	     node = *(unsigned char **)node) {
		elem = node - 0x3c;
		if (*(int *)(elem + 4) == chn_id)
			goto found;
	}
	ak_print(7, 1, "[%s:%d] Channel [%d] is not existed!\n",
		 __func__, 0x88e, chn_id);
	return 0x0700000a;

found:
	/*
	 * The channel attributes start at +0x8: +0x18 is frame_depth and +0x20
	 * is mode. Slice mode uses a quarter of the depth, but at least one.
	 */
	buf_num = *(int *)(elem + 0x18);
	if (*(int *)(elem + 0x20) == SLICE_MODE) {
		buf_num /= 4;
		if (buf_num == 0)
			buf_num = 1;
	}

	if (vi_dev_set_chn_status(*(int *)(dev + 4), *(int *)(elem + 4), 1,
				  buf_num) != 0) {
		ak_print(7, 1, "[%s:%d] vi dev set chn status AK_TRUE failed!\n",
			 __func__, 0x89e);
		return 0x07000011;
	}

	ak_print(7, 4, "[%s:%d] set channel [%d] capture on\n",
		 __func__, 0x8a3, chn_id);
	*(unsigned long long *)(elem + 0x48) = 0;
	*(int *)(elem + 0x44) = 0;
	*(int *)elem = 1;

	/* The buffer is cleared twice, as in stock. */
	memset(info, 0, sizeof(info));
	memset(info, 0, sizeof(info));
	snprintf(info, sizeof(info), "chn%d_status=enabled", chn_id);
	ak_debug_info(MODULE_ID_VI, DBG_TYPE_STAT, info);
	return 0;
}

int ak_vi_disable_chn(VI_CHN chn_id)
{
	unsigned char *head;
	unsigned char *node;
	unsigned char *elem;
	unsigned char *dev;
	char info[64];

	/* Only channels whose bit is set in 0xff0f00ff are valid. */
	if ((unsigned int)chn_id >= 0x20 ||
	    ((0xff0f00ffU >> (chn_id & 0xff)) & 1) == 0) {
		ak_print(7, 1, "[%s:%d]  vi_chn is incorrect[%d]\n",
			 __func__, 0x8c3, chn_id);
		return 0x07000004;
	}

	head = vi_ctrl.bytes + 0xc;
	for (node = *(unsigned char **)head; node != head;
	     node = *(unsigned char **)node) {
		elem = node - 0x3c;
		if (*(int *)(elem + 4) == chn_id)
			goto found;
	}
	ak_print(7, 1, "[%s:%d] Channel [%d] is not existed!\n",
		 __func__, 0x8cb, chn_id);
	return 0x0700000a;

found:
	/* Channels 24..31 are stitch channels. */
	if (chn_id > 23) {
		unsigned char *master;
		unsigned int i;

		/* Stock searches the list again. */
		for (node = *(unsigned char **)head; node != head;
		     node = *(unsigned char **)node) {
			master = node - 0x3c;
			if (*(int *)(master + 4) == chn_id)
				goto found_master;
		}
		ak_print(7, 1, "[%s:%d] Channel [%d] is not existed!\n",
			 __func__, 0x8eb, chn_id);
		return 0x0700000a;

found_master:
		/* +0x64 is the stitch role: 2 marks a master stitch channel. */
		if (*(int *)(master + 0x64) != 2) {
			ak_print(7, 1,
				 "[%s:%d] Channel [%d] is not a master stitch chn!\n",
				 __func__, 0x8f2, chn_id);
			return 0x101;
		}

		/*
		 * +0x70 is the number of bound channels and their ids start at
		 * +0x74.
		 */
		for (i = 0; i < *(unsigned int *)(master + 0x70); i++) {
			int src_id = *((int *)(master + 0x74) + i);
			unsigned char *src;

			for (node = *(unsigned char **)head; node != head;
			     node = *(unsigned char **)node) {
				src = node - 0x3c;
				if (*(int *)(src + 4) == src_id)
					goto found_src;
			}
			ak_print(7, 1,
				 "[%s:%d] Stitch Src Channel [%d] is not existed!\n",
				 __func__, 0x900, src_id);
			return 0x0700000a;

found_src:
			/*
			 * The source channel must still be enabled, although
			 * the message says it "should not be enable first".
			 */
			if (*(int *)src != 1) {
				ak_print(7, 1,
					 "[%s:%d] Stitch Src VI channel [%d] should not be enable first!\n",
					 __func__, 0x908, src_id);
				return 0x0700000b;
			}
		}

		*(int *)master = 0;
		memset(info, 0, sizeof(info));
		snprintf(info, sizeof(info), "chn%d_status", chn_id);
		ak_dbg_json(MODULE_ID_VI, DBG_TYPE_STAT, DBG_ACT_ADD_STR, info,
			    "disabled");
		return 0;
	}

	/*
	 * A channel bound to a stitch channel needs that one disabled first:
	 * 24 for even channels, 25 for odd ones.
	 */
	if (*(int *)(elem + 0x64) != 0) {
		int stitch_chn = (chn_id & 1) ? 25 : 24;
		unsigned char *stitch;

		for (node = *(unsigned char **)head; node != head;
		     node = *(unsigned char **)node) {
			stitch = node - 0x3c;
			if (*(int *)(stitch + 4) == stitch_chn)
				goto found_stitch;
		}
		ak_print(7, 1, "[%s:%d] Channel [%d] is not existed!\n",
			 __func__, 0x8d8, stitch_chn);
		return 0x0700000a;

found_stitch:
		if (*(int *)stitch != 0) {
			ak_print(7, 1,
				 "[%s:%d] stitch chn[%d] is not disabled! \n",
				 __func__, 0x8de, *(int *)(stitch + 4));
			return -1;
		}
	}

	if (chn_id == 16 || chn_id <= 1)
		dev = vi_find_device(0);
	else if (chn_id == 17 || chn_id <= 3)
		dev = vi_find_device(1);
	else if (chn_id == 18 || chn_id <= 5)
		dev = vi_find_device(2);
	else if (chn_id == 19 || chn_id <= 7)
		dev = vi_find_device(3);
	else
		dev = NULL;

	if (dev == NULL) {
		ak_print(7, 1,
			 "[%s:%d] Channel [%d] is master Device is not open yet!\n",
			 __func__, 0x931, chn_id);
		return 0x07000009;
	}
	if (*(int *)(dev + 0x4c) == 0) {
		ak_print(7, 1, "[%s:%d] dev id[%d] isp conf not loaded!\n",
			 __func__, 0x938, *(int *)(dev + 4));
		return 0x07000010;
	}

	if (vi_dev_set_chn_status(*(int *)(dev + 4), *(int *)(elem + 4), 0,
				  0) != 0) {
		/* The message says AK_TRUE on the disable path too. */
		ak_print(7, 1, "[%s:%d] vi dev set chn status AK_TRUE failed!\n",
			 __func__, 0x941);
		return 0x07000011;
	}

	*(unsigned long long *)(elem + 0x48) = 0;
	*(int *)elem = 0;
	*(int *)(elem + 0x44) = 0;

	/* The buffer is cleared twice, as in stock. */
	memset(info, 0, sizeof(info));
	memset(info, 0, sizeof(info));
	snprintf(info, sizeof(info), "chn%d_status=disabled", chn_id);
	ak_debug_info(MODULE_ID_VI, DBG_TYPE_STAT, info);
	return 0;
}

/*
 * Device element: enabled flag at +0x0, device id at +0x4, "isp conf loaded"
 * flag at +0x4c. Channel element: channel id at +0x4.
 */
int ak_vi_enable_dev(VI_DEV dev_id)
{
	unsigned char *head = vi_ctrl.bytes + 0xc;
	unsigned char *node;
	unsigned char *dev;
	unsigned char *chn;
	char buf[64];
	int first_chn;
	int extra_chn;
	int chn_id;
	int ret;

	if ((unsigned int)dev_id > VIDEO_DEV_MUX) {
		ak_print(7, 1, "[%s:%d] Unsupport Dev id:[%d]\n",
			 __func__, 0x961, dev_id);
		return ERROR_VI_INVALID_DEVID;
	}
	dev = vi_find_device(dev_id);
	if (dev == NULL) {
		ak_print(7, 1, "[%s:%d] the device id [%d] is not open!\n",
			 __func__, 0x968, dev_id);
		return ERROR_VI_DEVID_NOT_OPEN;
	}
	if (*(int *)(dev + 0x4c) == 0) {
		ak_print(7, 1, "[%s:%d] dev id[%d] isp conf not loaded!\n",
			 __func__, 0x96f, dev_id);
		return ERROR_VI_ISP_CONF_NOT_LOADED;
	}
	if (*(int *)dev == 1)
		return 0;

	/* Each device owns channels dev_id * 2 and dev_id * 2 + 1. */
	first_chn = dev_id * 2;
	for (chn_id = first_chn; chn_id != first_chn + 2; chn_id++) {
		chn = NULL;
		for (node = *(unsigned char **)head; node != head;
		     node = *(unsigned char **)node) {
			if (*(int *)(node - 0x3c + 4) == chn_id) {
				chn = node - 0x3c;
				break;
			}
		}
		if (chn == NULL) {
			ak_print(7, 1, "[%s:%d] Channel [%d] is not existed!\n",
				 __func__, 0x980, chn_id);
			ret = ERROR_VI_CHANNEL_NOT_EXIST;
			goto capture_off;
		}
		ret = vi_set_capture_on(*(int *)(dev + 4), chn);
		if (ret != 0) {
			ak_print(7, 1,
				 "[%s:%d] Channel [%d] start capture on failed!\n",
				 __func__, 0x987, *(int *)(chn + 4));
			chn = NULL;
			goto capture_off;
		}
	}

	/* Channels 16..19 are optional. Device 4 uses 16, like device 0. */
	if (dev_id == VIDEO_DEV1)
		extra_chn = VIDEO_CHN17;
	else if (dev_id == VIDEO_DEV2)
		extra_chn = VIDEO_CHN18;
	else if (dev_id == VIDEO_DEV3)
		extra_chn = VIDEO_CHN19;
	else
		extra_chn = VIDEO_CHN16;

	for (node = *(unsigned char **)head; node != head;
	     node = *(unsigned char **)node) {
		chn = node - 0x3c;
		if (*(int *)(chn + 4) != extra_chn)
			continue;
		ret = vi_set_capture_on(*(int *)(dev + 4), chn);
		if (ret != 0) {
			ak_print(7, 1,
				 "[%s:%d] Channel [%d] start capture on failed!\n",
				 __func__, 0x99d, *(int *)(chn + 4));
			goto capture_off;
		}
		break;
	}

	*(int *)dev = 1;
	/* The buffer is cleared twice, as in stock. */
	memset(buf, 0, sizeof(buf));
	memset(buf, 0, sizeof(buf));
	snprintf(buf, sizeof(buf), "vi%d=enabled", dev_id);
	ak_debug_info(MODULE_ID_VI, DBG_TYPE_STAT, buf);
	return 0;

capture_off:
	/*
	 * Stock turns off both channels of the device, including any that was
	 * never started. chn is only set when the optional channel failed.
	 */
	for (chn_id = first_chn; chn_id != first_chn + 2; chn_id++) {
		unsigned char *started = NULL;

		for (node = *(unsigned char **)head; node != head;
		     node = *(unsigned char **)node) {
			if (*(int *)(node - 0x3c + 4) == chn_id) {
				started = node - 0x3c;
				break;
			}
		}
		if (started == NULL)
			ak_print(7, 1, "[%s:%d] Channel [%d] is not existed!\n",
				 __func__, 0x9b6, chn_id);
		else if (vi_set_capture_off((int *)(dev + 4), started) != 0)
			ak_print(7, 1,
				 "[%s:%d] Channel [%d] vi_set_capture_off failed!\n",
				 __func__, 0x9bb, chn_id);
	}
	if (chn != NULL && vi_set_capture_off((int *)(dev + 4), chn) != 0)
		ak_print(7, 1,
			 "[%s:%d] Channel [%d] vi_set_capture_off failed!\n",
			 __func__, 0x9c5, *(int *)(chn + 4));
	return ret;
}

int ak_vi_disable_dev(VI_DEV dev_id)
{
	unsigned char *head = vi_ctrl.bytes + 0xc;
	unsigned char *dev;
	unsigned char *node;
	unsigned char *chn;
	int first_chn;
	int chn_id;
	int extra_chn;
	int ret = 0;

	if ((unsigned int)dev_id > VIDEO_DEV_MUX) {
		ak_print(7, 1, "[%s:%d] Unsupport Dev id:[%d]\n",
			 __func__, 0x9d7, dev_id);
		return ERROR_VI_INVALID_DEVID;
	}
	dev = vi_find_device(dev_id);
	if (dev == NULL) {
		ak_print(7, 1, "[%s:%d] the device id [%d] is not open!\n",
			 __func__, 0x9de, dev_id);
		return ERROR_VI_DEVID_NOT_OPEN;
	}
	if (*(int *)(dev + 0x4c) == 0) {
		ak_print(7, 1, "[%s:%d] dev id[%d] isp conf not loaded!\n",
			 __func__, 0x9e5, dev_id);
		return ERROR_VI_ISP_CONF_NOT_LOADED;
	}
	if (*(int *)dev == 0)
		return 0;

	first_chn = dev_id * 2;
	for (chn_id = first_chn; chn_id < first_chn + 2; chn_id++) {
		chn = NULL;
		for (node = *(unsigned char **)head; node != head;
		     node = *(unsigned char **)node) {
			if (*(int *)(node - 0x3c + 4) == chn_id) {
				chn = node - 0x3c;
				break;
			}
		}
		if (chn == NULL) {
			ak_print(7, 1, "[%s:%d] Channel [%d] is not existed!\n",
				 __func__, 0x9f6, chn_id);
			continue;
		}
		if (*(int *)chn == 1)
			ak_vi_disable_chn(*(int *)(chn + 4));
		/* Stock returns the last capture-off result. */
		ret = vi_set_capture_off((int *)(dev + 4), chn);
	}

	/* The optional TD channel for device 4 is channel 16, like device 0. */
	if (dev_id == VIDEO_DEV1)
		extra_chn = VIDEO_CHN17;
	else if (dev_id == VIDEO_DEV2)
		extra_chn = VIDEO_CHN18;
	else if (dev_id == VIDEO_DEV3)
		extra_chn = VIDEO_CHN19;
	else
		extra_chn = VIDEO_CHN16;

	for (node = *(unsigned char **)head; node != head;
	     node = *(unsigned char **)node) {
		chn = node - 0x3c;
		if (*(int *)(chn + 4) != extra_chn)
			continue;
		if (*(int *)chn == 1)
			ak_vi_disable_chn(*(int *)(chn + 4));
		ret = vi_set_capture_off((int *)(dev + 4), chn);
		break;
	}

	*(int *)dev = 0;
	switch (dev_id) {
	case VIDEO_DEV0:
		ak_debug_info(MODULE_ID_VI, DBG_TYPE_STAT, "vi0=disabled");
		break;
	case VIDEO_DEV1:
		ak_debug_info(MODULE_ID_VI, DBG_TYPE_STAT, "vi1=disabled");
		break;
	case VIDEO_DEV2:
		ak_debug_info(MODULE_ID_VI, DBG_TYPE_STAT, "vi2=disabled");
		break;
	case VIDEO_DEV3:
		ak_debug_info(MODULE_ID_VI, DBG_TYPE_STAT, "vi3=disabled");
		break;
	}
	return ret;
}

int ak_vi_set_dev_3DNR_memsize(VI_DEV dev_id, const int mem_size)
{
	struct vpss_isp_3d_nr_attr nr_3d_attr;
	unsigned char *dev;
	int ret;
	int i;

	if ((unsigned int)dev_id > 4) {
		ak_print(7, 1, "[%s:%d] Unsupport Dev id:[%d].\n",
			 __func__, 0xa3b, dev_id);
		return 0x7000000;
	}
	dev = vi_find_device(dev_id);
	if (dev == NULL) {
		ak_print(7, 1, "[%s:%d] the device id [%d] is not open!\n",
			 __func__, 0xa42, dev_id);
		return 0x07000001;
	}
	if (*(int *)dev == 1) {
		ak_print(7, 1,
			 "[%s:%d] Device [%d] is already enabled, the set behavior is forbidden!\n",
			 __func__, 0xa49, dev_id);
		return -1;
	}
	if (*(int *)(dev + 0x4c) == 0) {
		ak_print(7, 1, "[%s:%d] dev id[%d] isp conf not loaded!\n",
			 __func__, 0xa50, dev_id);
		return 0x07000010;
	}

	memset(&nr_3d_attr, 0, sizeof(nr_3d_attr));
	ret = ak_vpss_get_3d_nr_attr(dev_id, &nr_3d_attr);
	if (ret != 0) {
		ak_print(7, 1,
			 "[%s:%d] Faild to get the 3DNR attribute of dev [%d]!\n",
			 __func__, 0xa59, dev_id);
		return -1;
	}

	for (i = 0; i < 16; i++) {
		if (nr_3d_attr.linkage_3d_nr[i].tnr_refFrame_format != 2) {
			ak_print(7, 1,
				 "[%s:%d] The 3DNR refFrame_format in env [%d] of dev [%d] must be format 2, cur is [%d]!\n",
				 __func__, 0xa6d, i, dev_id,
				 nr_3d_attr.linkage_3d_nr[i].tnr_refFrame_format);
			return -1;
		}
	}

	if (*(int *)(dev + 8) != 0) {
		ak_print(7, 1,
			 "[%s:%d] The 3DNR buf of device [%d] is already initialized, the set behavior is forbidden !\n",
			 __func__, 0xa75, dev_id);
		return -1;
	}
	/* 3DNR memory size is stored in the device record at offset 0x54. */
	*(int *)(dev + 0x54) = mem_size;
	return 0;
}

int ak_vi_get_dev_3DNR_memsize(VI_DEV dev_id, int *mem_size)
{
	int *dev;

	if ((unsigned int)dev_id > 4) {
		ak_print(7, 1, "[%s:%d] Unsupport Dev id:[%d]\n",
			 __func__, 0xa88, dev_id);
		return 0x7000000;
	}
	if (mem_size == NULL) {
		ak_print(7, 1, "[%s:%d] Pointer of buf_size is NULL\n",
			 __func__, 0xa8f);
		return 0x7000000;
	}
	dev = vi_find_device(dev_id);
	if (dev == NULL) {
		ak_print(7, 1, "[%s:%d] the device id [%d] is not open!\n",
			 __func__, 0xa97, dev_id);
		return 0x07000001;
	}
	/* 3DNR memory size is stored in the device record at offset 0x54. */
	*mem_size = *(int *)((char *)dev + 0x54);
	return 0;
}

int ak_vi_set_dev_3DNR_YUVsize(VI_DEV dev_id, const int y_size,
			       const int u_size, const int v_size)
{
	struct vpss_isp_3d_nr_attr nr_attr;
	unsigned char *dev;
	int i;

	/* Accepts dev_id 0..4, unlike the 0..3 check elsewhere in the library. */
	if ((unsigned int)dev_id > 4) {
		ak_print(7, 1, "[%s:%d] Unsupport Dev id:[%d].\n",
			 __func__, 0xaac, dev_id);
		return ERROR_VI_INVALID_DEVID;
	}
	dev = vi_find_device(dev_id);
	if (dev == NULL) {
		ak_print(7, 1, "[%s:%d] the device id [%d] is not open!\n",
			 __func__, 0xab3, dev_id);
		return ERROR_VI_DEVID_NOT_OPEN;
	}
	/* The first word of the device record is 1 once it is enabled. */
	if (*(int *)dev == 1) {
		ak_print(7, 1,
			 "[%s:%d] Device [%d] is already enabled, the set behavior is forbidden!\n",
			 __func__, 0xaba, dev_id);
		return -1;
	}
	if (*(int *)(dev + 0x4c) == 0) {
		ak_print(7, 1, "[%s:%d] dev id[%d] isp conf not loaded!\n",
			 __func__, 0xac1, dev_id);
		return 0x07000010;
	}

	memset(&nr_attr, 0, sizeof(nr_attr));
	if (ak_vpss_get_3d_nr_attr(dev_id, &nr_attr) != 0) {
		ak_print(7, 1,
			 "[%s:%d] Faild to get the 3DNR attribute of dev [%d]!\n",
			 __func__, 0xaca, dev_id);
		return -1;
	}
	/* Only the first 12 of the 16 linkage entries are checked. */
	for (i = 0; i < 12; i++) {
		unsigned short format =
			nr_attr.linkage_3d_nr[i].tnr_refFrame_format;

		if (format != 2) {
			ak_print(7, 1,
				 "[%s:%d] The 3DNR refFrame_format in env [%d] of dev [%d] must be format 2, cur is [%d]!\n",
				 __func__, 0xade, i, dev_id, format);
			return -1;
		}
	}
	if (*(int *)(dev + 8) != 0) {
		ak_print(7, 1,
			 "[%s:%d] The 3DNR buf of device [%d] is already initialized, the set behavior is forbidden !\n",
			 __func__, 0xae6, dev_id);
		return -1;
	}
	*(int *)(dev + 0x58) = y_size;
	*(int *)(dev + 0x5c) = u_size;
	*(int *)(dev + 0x60) = v_size;
	return 0;
}

int ak_vi_get_dev_3DNR_YUVsize(VI_DEV dev_id, int *y_size, int *u_size,
			       int *v_size)
{
	unsigned char *dev;

	/* Accepts dev_id 0..4, unlike the 0..3 check elsewhere in the library. */
	if ((unsigned int)dev_id > 4) {
		ak_print(7, 1, "[%s:%d] Unsupport Dev id:[%d]\n",
			 __func__, 0xafd, dev_id);
		return ERROR_VI_INVALID_DEVID;
	}
	/* Stock also returns ERROR_VI_INVALID_DEVID for the NULL pointers. */
	if (y_size == NULL) {
		ak_print(7, 1, "[%s:%d] Pointer of y_size is NULL\n",
			 __func__, 0xb04);
		return ERROR_VI_INVALID_DEVID;
	}
	if (u_size == NULL) {
		ak_print(7, 1, "[%s:%d] Pointer of u_size is NULL\n",
			 __func__, 0xb0a);
		return ERROR_VI_INVALID_DEVID;
	}
	if (v_size == NULL) {
		ak_print(7, 1, "[%s:%d] Pointer of v_size is NULL\n",
			 __func__, 0xb10);
		return ERROR_VI_INVALID_DEVID;
	}
	dev = vi_find_device(dev_id);
	if (dev == NULL) {
		ak_print(7, 1, "[%s:%d] the device id [%d] is not open!\n",
			 __func__, 0xb18, dev_id);
		return ERROR_VI_DEVID_NOT_OPEN;
	}
	*y_size = *(int *)(dev + 0x58);
	*u_size = *(int *)(dev + 0x5c);
	*v_size = *(int *)(dev + 0x60);
	return 0;
}

/* 20-byte device-control block. Head of the device list is at +0x4 and
 * nodes are linked through element+0x44. */
int vi_get_3dnr_buf(int dev_id)
{
	unsigned char *head = vi_ctrl.bytes + 4;
	unsigned char *node = *(unsigned char **)head;

	while (node != head) {
		unsigned char *elem = node - 0x44;

		if (*(int *)(elem + 4) == dev_id)
			return *(int *)(elem + 8);
		node = *(unsigned char **)(elem + 0x44);
	}
	return 0;
}

/* 20-byte device-control block. Second list head is at +0xc; element+0x3c is
 * its node link. */
int ak_vi_get_stitch_chn_attr(VI_CHN chn_id, VI_STITCH_ATTR *stitch_attr)
{
	unsigned char *head;
	unsigned char *node;

	/* Stitch channels are 24..31. */
	if ((unsigned int)chn_id - 0x18 > 7 || stitch_attr == NULL) {
		ak_print(7, 1,
			 "[%s:%d] Channel [%d] isn't stitch chn OR attr is NULL!\n",
			 __func__, 0xc6b, chn_id);
		return 0x07000004;
	}

	head = vi_ctrl.bytes + 0xc;
	for (node = *(unsigned char **)head; node != head;
	     node = *(unsigned char **)node) {
		unsigned char *elem = node - 0x3c;

		if (*(int *)(elem + 4) != chn_id)
			continue;
		/* +0x64 must be 2 for a master stitch channel. */
		if (*(int *)(elem + 0x64) != 2) {
			ak_print(7, 1,
				 "[%s:%d] Channel [%d] is not a master stitch chn!\n",
				 __func__, 0xc79, chn_id);
			return 0x101;
		}
		memcpy(stitch_attr, elem + 0x6c, sizeof(*stitch_attr));
		return 0;
	}

	ak_print(7, 1, "[%s:%d] Channel [%d] is not existed!\n",
		 __func__, 0xc72, chn_id);
	return 0x0700000a;
}

int ak_vi_get_frame_ex(VI_CHN chn_id, struct video_input_frame *frame, int arg2)
{
	unsigned char *head = vi_ctrl.bytes + 0xc;
	unsigned char *node;
	unsigned char *chn = NULL;
	unsigned char *dev = NULL;
	uint32_t isp_frame[0x28 / 4] __attribute__((aligned(8)));
	int retries = 69;

	/* Stock uses global_stitch_id as the .bss anchor for the stop flag
	 * and both arrays of previous frame timestamps. */
	(void)&global_stitch_id;
	if ((unsigned int)chn_id > 31 ||
	    ((0xff0f00ffU >> (chn_id & 0xff)) & 1) == 0) {
		ak_print(7, 1, "[%s:%d]  vi_chn is incorrect[%d]\n",
			 __func__, 0xc95, chn_id);
		return 0x07000004;
	}
	if (frame == NULL) {
		ak_print(7, 1, "[%s:%d] frame is NULL!\n", __func__, 0xc9b);
		return 0x101;
	}

	if (chn_id > 23) {
		unsigned int min_id = UINT32_MAX;
		unsigned int src_count, i;
		unsigned char *stitch = NULL;

		for (node = *(unsigned char **)head; node != head;
		     node = *(unsigned char **)node) {
			unsigned char *elem = node - 0x3c;
			if (*(int *)(elem + 4) == chn_id) {
				stitch = elem;
				break;
			}
		}
		if (stitch == NULL) {
			ak_print(7, 1, "[%s:%d] Channel [%d] is not existed!\n",
				 __func__, 0xca7, chn_id);
			return 0x0700000a;
		}
		if (*(int *)(stitch + 0x64) != 2) {
			ak_print(7, 1,
				 "[%s:%d] Channel [%d] is not a master stitch chn!\n",
				 __func__, 0xcae, chn_id);
			return 0x101;
		}
		if (*(int *)stitch != 1) {
			ak_print(7, 1,
				 "[%s:%d] vi channel [%d] should be enable first!\n",
				 __func__, 0xcb5, chn_id);
			return 0x0700000b;
		}
		src_count = *(unsigned int *)(stitch + 0x70);
		for (i = 0; i < src_count; i++) {
			unsigned int src_id = ((unsigned int *)(stitch + 0x74))[i];
			unsigned char *src = NULL;

			for (node = *(unsigned char **)head; node != head;
			     node = *(unsigned char **)node) {
				unsigned char *elem = node - 0x3c;
				if (*(unsigned int *)(elem + 4) == src_id) {
					src = elem;
					break;
				}
			}
			if (src == NULL) {
				ak_print(7, 1,
					 "[%s:%d] Stitch Src Channel [%d] is not existed!\n",
					 __func__, 0xcc4, (int)src_id);
				return 0x0700000a;
			}
			if (*(int *)src != 1) {
				ak_print(7, 1,
					 "[%s:%d] Stitch Src VI channel [%d] should be enable first!\n",
					 __func__, 0xccc, (int)src_id);
				return 0x0700000b;
			}
			if (src_id <= min_id)
				min_id = src_id;
		}
		if (min_id == UINT32_MAX) {
			ak_print(7, 1, "[%s:%d] Cant' find the stitch source chn info!\n",
				 __func__, 0xcd8);
			return 0x0700000a;
		}
		chn_id = min_id;
	}

	if (chn_id == 16 || chn_id <= 1)
		dev = vi_find_device(0);
	else if (chn_id == 17 || (unsigned int)(chn_id - 2) <= 1)
		dev = vi_find_device(1);
	else if (chn_id == 18 || (unsigned int)(chn_id - 4) <= 1)
		dev = vi_find_device(2);
	else if (chn_id == 19 || (unsigned int)(chn_id - 6) <= 1)
		dev = vi_find_device(3);
	if (dev == NULL) {
		ak_print(7, 1,
			 "[%s:%d] Channel [%d] is master Device is not open yet!\n",
			 __func__, 0xcf6, chn_id);
		return 0x07000009;
	}
	if (*(int *)dev != 1) {
		ak_print(7, 1, "[%s:%d] vi device should be enable first!\n",
			 __func__, 0xcfc);
		return 0x07000005;
	}
	for (node = *(unsigned char **)head; node != head;
	     node = *(unsigned char **)node) {
		unsigned char *elem = node - 0x3c;
		if (*(int *)(elem + 4) == chn_id) {
			chn = elem;
			break;
		}
	}
	if (chn == NULL) {
		ak_print(7, 1, "[%s:%d] Channel [%d] is not existed!\n",
			 __func__, 0xd05, chn_id);
		return 0x0700000a;
	}
	if (*(int *)chn != 1) {
		ak_print(7, 1, "[%s:%d] vi channel [%d] should be enable first!\n",
			 __func__, 0xd0b, chn_id);
		return 0x0700000b;
	}
	if (g_stop_flag != 0 && arg2 == 0)
		return 0x0700000b;

	memset(isp_frame, 0, sizeof(isp_frame));
	for (;;) {
		unsigned char *entry;
		unsigned long long ts, previous_ts, start_ts;
		unsigned long long *last_ts;
		unsigned int frame_count;
		int channel, is_td, rate, result;

		memset(isp_frame, 0, sizeof(isp_frame));
		if (vi_dev_get_frame(*(int *)(dev + 4), *(int *)(chn + 4),
				     isp_frame) != 0) {
			ak_print(7, 1, "[%s:%d] CHN [%d] vi_dev_get_frame failed!\n",
				 "vi_get_one_frame", 0xb57, *(int *)(chn + 4));
			break;
		}
		entry = ak_mem_alloc_(7, 0x38, "vi_get_one_frame", ak_get_os_timestamp());
		if (entry == NULL) {
			ak_print(7, 1, "[%s:%d] calloc struct ak_frame failed\n",
				 "vi_get_one_frame", 0xb61);
			if (isp_frame[0] != 0)
				vi_dev_release_frame(*(int *)(dev + 4), *(int *)(chn + 4),
						     (void *)(uintptr_t)isp_frame[0]);
			break;
		}
		memset(entry, 0, 0x38);
		channel = *(int *)(chn + 4);
		ts = ((unsigned long long)isp_frame[3] << 32) | isp_frame[2];
		*(uint32_t *)(entry + 8) = isp_frame[0];
		*(uint32_t *)(entry + 0xc) = isp_frame[4];
		*(uint32_t *)(entry + 0x10) = isp_frame[9];
		*(unsigned long long *)(entry + 0x18) = ts;
		*(uint32_t *)(entry + 0x20) = isp_frame[5];
		*(uint32_t *)(entry + 0x24) = isp_frame[6];
		*(uint32_t *)(entry + 0x28) = isp_frame[7];
		*(uint32_t *)(entry + 0x34) = isp_frame[8];

		is_td = (unsigned int)(channel - 16) < 4;
		last_ts = is_td ? &td_pre_ts_11149[channel - 16] : &pre_ts_11155[channel];
		previous_ts = *last_ts;
		if (previous_ts != 0 && ts < previous_ts) {
			if (is_td)
				ak_print(7, 1,
					 "[%s:%d] CHN [%d] frame rollback, len[%d], pre_ts=%llu, entry->ts=%llu,diff=%llu\n",
					 "vi_get_one_frame", 0xb80, channel, (int)isp_frame[9],
					 previous_ts, ts, previous_ts - ts);
			else
				ak_print(7, 1,
					 "[%s:%d] CHN [%d] frame rollback, len[%d], pre_ts=%llu, entry->ts=%llu, diff=%llu\n",
					 "vi_get_one_frame", 0xbb4, channel, (int)isp_frame[9],
					 previous_ts, ts, previous_ts - ts);
			vi_dev_release_frame(*(int *)(dev + 4), *(int *)(chn + 4),
					     *(void **)(entry + 8));
			ak_mem_free(entry);
			break;
		}

		rate = *(int *)(chn + 0xc);
		frame_count = *(unsigned int *)(chn + 0x44);
		start_ts = *(unsigned long long *)(chn + 0x48);
		if (rate > 0) {
			int denominator = (unsigned int)rate >> 16;
			int target_interval;
			int interval;

			if (denominator < 1)
				denominator = 1;
			target_interval = __aeabi_idiv(denominator * 1000, rate & 0xffff);
			/* The stock comparison uses the low 32 bits of the quotient. */
			interval = (int)__aeabi_uldivmod(ts - start_ts, frame_count + 1U);
			if (interval < target_interval && frame_count != 0 && start_ts != 0) {
				if (is_td)
					ak_print(7, 5,
						 "[%s:%d] chn[%d] frame advanced, should drop, len[%d], pre_ts=%llu,pos->ts=%llu, stime[%llu], fcnt[%d], cur frame interval time=%d int=%d\n",
						 "vi_get_one_frame", 0xb98, channel, (int)isp_frame[9],
						 previous_ts, ts, start_ts, (int)frame_count,
						 interval, target_interval);
				else
					ak_print(7, 5,
						 "[%s:%d] chn[%d] frame advanced, should drop, len[%d], pre_ts=%llu, pos->ts=%llu, stime[%llu], fcnt[%d], cur frame interval time=%d frame rate ctl time=%d\n",
						 "vi_get_one_frame", 0xbcc, channel, (int)isp_frame[9],
						 previous_ts, ts, start_ts, (int)frame_count,
						 interval, target_interval);
				vi_dev_release_frame(*(int *)(dev + 4), *(int *)(chn + 4),
						     *(void **)(entry + 8));
				ak_mem_free(entry);
				if (retries <= 0)
					break;
				--retries;
				continue;
			}
		}
		if (start_ts == 0)
			*(unsigned long long *)(chn + 0x48) = ts;
		*last_ts = ts;
		*(unsigned int *)(chn + 0x44) = frame_count + 1U;
		ak_print(7, 6, "[%s:%d] seq_no=%lu, ts=%llu\n",
			 "vi_data_to_frame", 0xc43, (unsigned long)isp_frame[5], ts);
		result = vi_to_channel(frame, entry, channel);
		ak_mem_free(entry);
		return result;
	}

	ak_print(7, 1, "[%s:%d] CHN [%d] get frame failed\n",
		 __func__, 0xd2c, chn_id);
	return -1;
}

int ak_vi_get_frame(VI_CHN chn_id, struct video_input_frame *frame)
{
	/* Tail call with the third argument set to 0. */
	return ak_vi_get_frame_ex(chn_id, frame, 0);
}

int ak_vi_release_frame(VI_CHN chn_id, struct video_input_frame *frame)
{
	unsigned char *head;
	unsigned char *node;
	unsigned char *elem;
	unsigned char *dev;
	/* 0x28-byte record read by vi_dev_release_frame_by_ispframe(). */
	uint32_t isp_frame[0x28 / 4];

	/* Only channels whose bit is set in 0xff0f00ff are valid. */
	if ((unsigned int)chn_id >= 0x20 ||
	    ((0xff0f00ffU >> (chn_id & 0xff)) & 1) == 0) {
		ak_print(7, 1, "[%s:%d]  vi_chn is incorrect[%d]\n",
			 __func__, 0xd43, chn_id);
		return 0x07000004;
	}
	if (frame == NULL) {
		ak_print(7, 1, "[%s:%d] frame is NULL!\n", __func__, 0xd49);
		return 0x101;
	}
	if (frame->phyaddr == 0 || frame->vi_frame.data == NULL) {
		ak_print(7, 1, "[%s:%d] data is NULL!\n", __func__, 0xd4f);
		return 0x101;
	}

	/*
	 * Channels 24..31 are stitch channels. The release is done on the
	 * lowest of their source channels.
	 */
	if (chn_id > 23) {
		unsigned int min_id = 0xffffffff;
		unsigned int i;

		head = vi_ctrl.bytes + 0xc;
		for (node = *(unsigned char **)head; node != head;
		     node = *(unsigned char **)node) {
			elem = node - 0x3c;
			if (*(int *)(elem + 4) == chn_id)
				goto found_stitch;
		}
		ak_print(7, 1, "[%s:%d] Channel [%d] is not existed!\n",
			 __func__, 0xd5b, chn_id);
		return 0x0700000a;

found_stitch:
		/* +0x64 is the stitch role: 2 marks a master stitch channel. */
		if (*(int *)(elem + 0x64) != 2) {
			ak_print(7, 1,
				 "[%s:%d] Channel [%d] is not a master stitch chn!\n",
				 __func__, 0xd62, chn_id);
			return 0x101;
		}
		if (*(int *)elem != 1) {
			ak_print(7, 1,
				 "[%s:%d] vi channel [%d] should be enable first!\n",
				 __func__, 0xd69, chn_id);
			return 0x0700000b;
		}

		/*
		 * +0x70 is the number of bound channels and their ids start at
		 * +0x74.
		 */
		for (i = 0; i < *(unsigned int *)(elem + 0x70); i++) {
			unsigned int src_id =
				*((unsigned int *)(elem + 0x74) + i);
			unsigned char *src;

			for (node = *(unsigned char **)head; node != head;
			     node = *(unsigned char **)node) {
				src = node - 0x3c;
				if (*(unsigned int *)(src + 4) == src_id)
					goto found_src;
			}
			ak_print(7, 1,
				 "[%s:%d] Stitch Src Channel [%d] is not existed!\n",
				 __func__, 0xd78, src_id);
			return 0x0700000a;

found_src:
			if (*(int *)src != 1) {
				ak_print(7, 1,
					 "[%s:%d] Stitch Src VI channel [%d] should be enable first!\n",
					 __func__, 0xd80, src_id);
				return 0x0700000b;
			}
			if (min_id == 0xffffffff || src_id <= min_id)
				min_id = src_id;
		}

		if (min_id == 0xffffffff) {
			ak_print(7, 1,
				 "[%s:%d] Cant' find the stitch source chn info!\n",
				 __func__, 0xd8c);
			return 0x0700000a;
		}
		chn_id = min_id;
	}

	if (chn_id == 16 || chn_id <= 1)
		dev = vi_find_device(0);
	else if (chn_id == 17 || (unsigned int)(chn_id - 2) <= 1)
		dev = vi_find_device(1);
	else if (chn_id == 18 || (unsigned int)(chn_id - 4) <= 1)
		dev = vi_find_device(2);
	else if (chn_id == 19 || (unsigned int)(chn_id - 6) <= 1)
		dev = vi_find_device(3);
	else
		dev = NULL;

	if (dev == NULL) {
		ak_print(7, 1,
			 "[%s:%d] 111 Channel [%d] is master Device is not open yet!\n",
			 __func__, 0xdab, chn_id);
		return 0x07000009;
	}
	if (*(int *)dev != 1) {
		ak_print(7, 1, "[%s:%d] vi device should be enable first!\n",
			 __func__, 0xdb1);
		return 0x07000005;
	}

	head = vi_ctrl.bytes + 0xc;
	for (node = *(unsigned char **)head; node != head;
	     node = *(unsigned char **)node) {
		elem = node - 0x3c;
		if (*(int *)(elem + 4) == chn_id)
			goto found;
	}
	ak_print(7, 1, "[%s:%d] Channel [%d] is not existed!\n",
		 __func__, 0xdba, chn_id);
	return 0x0700000a;

found:
	if (*(int *)elem != 1) {
		ak_print(7, 1,
			 "[%s:%d] vi channel [%d] should be enable first!\n",
			 __func__, 0xdc1, chn_id);
		return 0x0700000b;
	}

	/* Only the words at +0x10 and +0x20 are filled in. */
	memset(isp_frame, 0, sizeof(isp_frame));
	isp_frame[0x10 / 4] = (uintptr_t)frame->vi_frame.data;
	isp_frame[0x20 / 4] = frame->phyaddr;

	if (frame->mdinfo != NULL) {
		ak_mem_free(frame->mdinfo);
		frame->mdinfo = NULL;
	}

	return vi_dev_release_frame_by_ispframe(*(int *)(dev + 4), chn_id,
						isp_frame);
}

int ak_vi_change_dev_fps(VI_DEV dev_id, int frame_rate)
{
	unsigned char *dev;
	char info[64];
	int ret;

	if ((unsigned int)dev_id > 1) {
		ak_print(7, 1, "[%s:%d] Unsupport Dev id:[%d]\n",
			 __func__, 0xdf4, dev_id);
		return 0x7000000;
	}

	dev = vi_find_device(dev_id);
	if (dev == NULL) {
		ak_print(7, 1, "[%s:%d] the device id [%d] is not open!\n",
			 __func__, 0xdfc, dev_id);
		return 0x7000001;
	}

	ret = vi_dev_set_frame_rate(dev_id, frame_rate);
	if (ret != 0) {
		ak_print(7, 1, "[%s:%d] Set dev[%d] frame_rate to [%d] failed!\n",
			 __func__, 0xe03, dev_id, frame_rate);
		return ret;
	}

	*(int *)(dev + 0x38) = frame_rate;
	memset(info, 0, sizeof(info));
	memset(info, 0, sizeof(info));
	snprintf(info, sizeof(info), "vi%d_frame_rate=%d", dev_id, frame_rate);
	ak_debug_info(MODULE_ID_VI, DBG_TYPE_PARAM, info);
	return ret;
}

int ak_vi_change_chn_fps(VI_CHN chn_id, int frame_rate)
{
	unsigned char *head;
	unsigned char *node;
	int dev_id;

	/* Valid channels: 0..7 and 16..19. */
	if ((unsigned int)chn_id - 0x10 > 3 && (unsigned int)chn_id > 7) {
		ak_print(7, 1, "[%s:%d]  vi_chn is incorrect[%d]\n",
			 __func__, 0xe24, chn_id);
		return ERROR_VI_INVALID_CHNID;
	}

	/* The signed comparisons are stock's. */
	if (chn_id == 0x10 || chn_id <= 1)
		dev_id = 0;
	else if (chn_id == 0x11 || (unsigned int)(chn_id - 2) <= 1)
		dev_id = 1;
	else if (chn_id == 0x12 || (unsigned int)(chn_id - 4) <= 1)
		dev_id = 2;
	else if (chn_id == 0x13 || (unsigned int)(chn_id - 6) <= 1)
		dev_id = 3;
	else
		goto dev_not_open;

	if (vi_find_device(dev_id) == NULL)
		goto dev_not_open;

	head = vi_ctrl.bytes + 0xc;
	for (node = *(unsigned char **)head; node != head;
	     node = *(unsigned char **)(node)) {
		unsigned char *elem = node - 0x3c;

		if (*(int *)(elem + 4) != chn_id)
			continue;
		if (frame_rate < 0) {
			ak_print(7, 1,
				 "[%s:%d] frame rate param [%d] is invalid!\n",
				 __func__, 0xe4c, frame_rate);
			return 0x101;
		}
		*(int *)(elem + 0xc) = frame_rate;
		*(int *)(elem + 0x44) = 0;
		*(uint64_t *)(elem + 0x48) = 0;
		return 0;
	}
	ak_print(7, 1, "[%s:%d] Channel [%d] is not existed!\n",
		 __func__, 0xe46, chn_id);
	return ERROR_VI_CHANNEL_NOT_EXIST;

dev_not_open:
	ak_print(7, 1,
		 "[%s:%d] Channel [%d] is master Device is not open yet!\n",
		 __func__, 0xe3e, chn_id);
	return ERROR_VI_CHANNEL_DEVICE_NOT_OPEN;
}

int ak_vi_switch_mode(VI_DEV dev_id, enum ak_vi_daynight_mode mode)
{
	if ((unsigned int)dev_id > 3) {
		ak_print(7, 1, "[%s:%d] Unsupport Dev id:[%d]\n", __func__, 0xe65, dev_id);
		return 0x7000000;
	}

	if (vi_find_device(dev_id) != NULL)
		return isp_switch(dev_id, mode);

	ak_print(7, 1, "[%s:%d] the device id [%d] is not open!\n", __func__, 0xe6c, dev_id);
	return 0x7000001;
}

/* Tail call: r0 and r1 pass straight through to vi_dev_get_sensor_id and its result is returned. */
int ak_vi_get_sensor_id(int dev, int *id)
{
	return vi_dev_get_sensor_id(dev, (unsigned int *)id);
}

void ak_vi_set_stop_flag(int flag)
{
	g_stop_flag = flag;
}

int ak_vi_set_box_color_table(VI_DEV dev_id, unsigned int *p_color_table)
{
	unsigned int color_table_yuv[3] = { 0, 0, 0 };
	int i;

	if ((unsigned int)dev_id > 4) {
		ak_print(7, 1, "[%s:%d] Unsupport Dev id:[%d]\n",
			 __func__, 0xe93, dev_id);
		return 0x7000000;
	}
	if (p_color_table == NULL) {
		ak_print(7, 1, "[%s:%d] p_color_table is null\n",
			 __func__, 0xe99);
		return 0x101;
	}

	for (i = 0; i < 3; i++) {
		unsigned int color = p_color_table[i];
		/*
		 * The conversion weights the low byte as red and the third
		 * byte as blue, although ak_vi.h documents the input as ARGB.
		 */
		int c0 = color & 0xff;
		int c1 = (color & 0xff00) >> 8;
		int c2 = (color & 0xff0000) >> 16;
		unsigned int y, u, v;
		int tmp;

		tmp = (c0 * 0x132 + c1 * 0x259 + c2 * 0x75) >> 10;
		y = 0;
		if (tmp != 0) {
			if (tmp >= 0xff)
				tmp = 0xff;
			y = (unsigned int)tmp << 16;
		}

		tmp = (c0 * -173 + c1 * -339 + c2 * 512) >> 10;
		if (tmp == -128)
			u = 0;
		else if (tmp == 127)
			u = 0xff00;
		else
			u = (unsigned int)(tmp + 128) << 8;

		tmp = (c0 * 512 + c1 * -429 + c2 * -83) >> 10;
		if (tmp == -128)
			v = 0;
		else if (tmp == 127)
			v = 0xff;
		else
			v = tmp + 128;

		color_table_yuv[i] = y | (color & 0xff000000) | u | v;
		ak_print(7, 3, "[%s:%d] color_table_yuv[%d] = %u!\n",
			 __func__, 0xeab, i, color_table_yuv[i]);
	}

	if (isp_set_draw_color_table(dev_id, color_table_yuv) != 0) {
		ak_print(7, 1, "[%s:%d] ak_vi_set_box_color_table error!\n",
			 __func__, 0xeb2);
		return 0x0700000e;
	}

	/*
	 * dev_id 4 passes the check above and would index one entry past the
	 * 4-entry table, but isp_set_draw_color_table() has rejected it.
	 */
	g_BoxColorTableInit[dev_id] = 1;
	return 0;
}

int ak_vi_draw_box(VI_CHN chn_id, struct ak_vi_box_group *box_group)
{
	VI_CHN_ATTR chn_attr = { 0 };
	/*
	 * 0x90-byte block for isp_set_*_draw_param(): 10 areas of 10 bytes
	 * (left, right, top, bottom, enable), 10 (color_id, line_width) pairs
	 * at +0x64 and draw_frame_num at +0x8c.
	 */
	uint32_t draw_param[0x90 / 4];
	unsigned char *param = (unsigned char *)draw_param;
	unsigned char *head;
	unsigned char *node;
	unsigned char *elem;
	unsigned char *dev;
	int dev_id = 0;
	int i;

	if ((unsigned int)chn_id > 7) {
		ak_print(7, 1, "[%s:%d] vi_chn is incorrect[%d]\n",
			 __func__, 0xecc, chn_id);
		return 0x07000004;
	}
	if (box_group == NULL) {
		ak_print(7, 1, "[%s:%d] box_group is NULL!\n", __func__, 0xed2);
		return 0x101;
	}

	if (chn_id <= 1) {
		dev = vi_find_device(0);
	} else if ((unsigned int)(chn_id - 2) <= 1) {
		dev = vi_find_device(1);
		dev_id = 1;
	} else if ((unsigned int)(chn_id - 4) <= 1) {
		dev = vi_find_device(2);
		dev_id = 2;
	} else if ((unsigned int)(chn_id - 6) <= 1) {
		dev = vi_find_device(3);
		dev_id = 3;
	} else {
		dev = NULL;
	}

	if (dev == NULL) {
		ak_print(7, 1,
			 "[%s:%d] Channel [%d] is master Device is not open yet!\n",
			 __func__, 0xef0, chn_id);
		return 0x07000009;
	}
	if (*(int *)dev != 1) {
		ak_print(7, 1, "[%s:%d] vi device should be enable first!\n",
			 __func__, 0xef6);
		return 0x07000005;
	}
	if (g_BoxColorTableInit[dev_id] == 0) {
		ak_print(7, 1,
			 "[%s:%d] vi device %d should set color table first!\n",
			 __func__, 0xefc, dev_id);
		return 0x0700000e;
	}

	head = vi_ctrl.bytes + 0xc;
	for (node = *(unsigned char **)head; node != head;
	     node = *(unsigned char **)node) {
		elem = node - 0x3c;
		if (*(int *)(elem + 4) == chn_id)
			goto found;
	}
	ak_print(7, 1, "[%s:%d] Channel [%d] is not existed!\n",
		 __func__, 0xf05, chn_id);
	return 0x0700000a;

found:
	if (*(int *)elem != 1) {
		ak_print(7, 1,
			 "[%s:%d] vi channel [%d] should be enable first!\n",
			 __func__, 0xf0b, chn_id);
		return 0x0700000b;
	}
	if (box_group->draw_frame_num < -1) {
		ak_print(7, 1, "[%s:%d] draw_frame_num %d error!\n",
			 __func__, 0xf1a, box_group->draw_frame_num);
		return 0x101;
	}

	/* The result is not checked: res stays 0 if this fails. */
	ak_vi_get_chn_attr(chn_id, &chn_attr);
	memset(draw_param, 0, sizeof(draw_param));

	for (i = 0; i < BOX_MAX_NUM; i++) {
		struct ak_vi_box *box = &box_group->box[i];
		unsigned char *area = param + i * 10;
		unsigned char *style = param + 0x64 + i * 4;
		int right;
		int bottom;

		if (box->enable == 0)
			continue;

		right = box->left + box->width;
		if (box->left >= chn_attr.res.width || box->width == 0 ||
		    chn_attr.res.width <= right) {
			ak_print(7, 1,
				 "[%s:%d] box[%d] h param error, left:%d, width:%d, res.width:%d!\n",
				 __func__, 0xf2c, i, box->left, box->width,
				 chn_attr.res.width);
			return 0x101;
		}
		bottom = box->top + box->height;
		if (box->top >= chn_attr.res.height || box->height == 0 ||
		    chn_attr.res.height <= bottom) {
			ak_print(7, 1,
				 "[%s:%d] box[%d] v param error, top:%d, height:%d, res.height:%d!\n",
				 __func__, 0xf35, i, box->top, box->height,
				 chn_attr.res.height);
			return 0x101;
		}
		if (box->enable > 1) {
			ak_print(7, 1, "[%s:%d] box[%d] enable %d error!\n",
				 __func__, 0xf3b, i, box->enable);
			return 0x101;
		}
		if (box->color_id > 2) {
			ak_print(7, 1, "[%s:%d] box[%d] color_id %d error!\n",
				 __func__, 0xf41, i, box->color_id);
			return 0x101;
		}
		if (box->line_width > 15) {
			ak_print(7, 1, "[%s:%d] box[%d] line_width %d error!\n",
				 __func__, 0xf47, i, box->line_width);
			return 0x101;
		}

		*(uint16_t *)area = box->left;
		*(uint16_t *)(area + 2) = right;
		*(uint16_t *)(area + 4) = box->top;
		*(uint16_t *)(area + 6) = bottom;
		area[8] = 1;
		*(uint16_t *)style = box->color_id;
		*(uint16_t *)(style + 2) = box->line_width;
	}

	draw_param[0x8c / 4] = box_group->draw_frame_num;
	ak_print(7, 6, "[%s:%d] vi channel [%d] draw_frame_num :%d!\n",
		 __func__, 0xf5a, chn_id, box_group->draw_frame_num);

	/* Odd channels are the sub channels. */
	if (((chn_id & 1) ? isp_set_sub_draw_param(dev_id, draw_param)
			  : isp_set_main_draw_param(dev_id, draw_param)) != 0) {
		ak_print(7, 1, "[%s:%d] vi channel [%d] draw box error!\n",
			 __func__, 0xf67, chn_id);
		return 0x0700000f;
	}
	return 0;
}

int ak_vi_set_cfg_file_path(VI_DEV dev_id, const char *config_file)
{
	unsigned char *dev = vi_find_device(dev_id);

	if (dev == NULL) {
		ak_print(7, 1, "[%s:%d] Can't find the video device according to the dev id[%d]\n",
			 __func__, 0xf76, dev_id);
		return 0x7000001;
	}

	isp_cfg_file_set_path(dev_id, config_file);
	init_fps_info(dev_id);
	*(int *)(dev + 0x4c) = 1;
	return 0;
}

/*
 * Compute the slice layout of a channel used in stitch mode and hand it to the
 * driver.
 *
 * Channel element: channel id at +0x4, a VI_CHN_ATTR_EX copy at +0x8,
 * slice_num at +0x58, block_num at +0x5c, buffer size at +0x60.
 *
 * Uncertain: only the log strings name slice_num and block_num. The names of
 * the height locals below describe the arithmetic and are not from the binary.
 */
int vi_calc_slice_param(unsigned char *chn, VI_STITCH_ATTR *stitch_attr)
{
	VI_CHN_ATTR_EX *attr;
	char buf[64];
	int frame_depth;
	int height;
	int max_height;
	int slices;		/* slices per source frame */
	int slice_h;		/* slice height, rounded up to 32 lines */
	int max_slice_h;
	int size;
	int max_size;
	int chn_num;
	int ret;

	if (chn == NULL) {
		ak_print(7, 1, "[%s:%d]  spchn is null!\n", __func__, 0xf91);
		return ERROR_TYPE_INVALID_ARG;
	}
	if (stitch_attr == NULL) {
		ak_print(7, 1, "[%s:%d]  stitch_attr is null!\n",
			 __func__, 0xf98);
		return ERROR_TYPE_INVALID_ARG;
	}

	attr = (VI_CHN_ATTR_EX *)(chn + 8);
	frame_depth = attr->frame_depth;
	height = attr->res.height;
	max_height = attr->max_res.height;

	if (frame_depth > 2) {
		/* Three aligned quarter slices must not cover the frame. */
		if (((height + 3) / 4 + 31) / 32 * 96 >= height ||
		    ((max_height + 3) / 4 + 31) / 32 * 96 >= max_height)
			goto bad_height;
		slices = 4;
	} else if (stitch_attr->mode == VERTICAL_STITCH && height == 1296 &&
		   max_height == 1296 && frame_depth == 2) {
		slices = 6;
	} else {
		ak_print(7, 1,
			 "[%s:%d] The frame_depth[%d] of chn[%d] should be not less then %d \n",
			 __func__, 0xfb3, frame_depth, *(int *)(chn + 4), 3);
		/* Stock also prints the height message on this path. */
		height = attr->res.height;
		max_height = attr->max_res.height;
		goto bad_height;
	}

	slice_h = ((height + slices - 1) / slices + 31) / 32 * 32;
	max_slice_h = ((max_height + slices - 1) / slices + 31) / 32 * 32;

	if (frame_depth == 4) {
		/* Four blocks of one slice each. */
		size = slice_h * 4 * attr->res.width * 3;
		max_size = max_slice_h * 4 * attr->max_res.width * 3;
		if (attr->data_type != VI_DATA_TYPE_RGB_LINEINTL) {
			size /= 2;
			max_size /= 2;
		}
		*(int *)(chn + 0x58) = slices;
		*(int *)(chn + 0x5c) = 4;
		*(int *)(chn + 0x60) = size >= max_size ? size : max_size;
	} else if (frame_depth == 3) {
		int lines = slices * slice_h;
		int max_lines = slices * max_slice_h;
		int need;
		int max_need;

		chn_num = stitch_attr->stitch_chn_num;
		/* (chn_num - 1) frames plus the height of the last slice. */
		need = (chn_num - 1) * height + (slice_h - (lines - height));
		max_need = (chn_num - 1) * max_height +
			   (max_slice_h - (max_lines - max_height));
		if (lines < need)
			lines = need;
		if (max_lines < max_need)
			max_lines = max_need;

		size = lines * attr->res.width * 3;
		max_size = max_lines * attr->max_res.width * 3;
		if (attr->data_type != VI_DATA_TYPE_RGB_LINEINTL) {
			size /= 2;
			max_size /= 2;
		}
		*(int *)(chn + 0x58) = chn_num * slices;
		*(int *)(chn + 0x5c) = (chn_num - 1) * 4;
		*(int *)(chn + 0x60) = size >= max_size ? size : max_size;
	} else if (frame_depth <= 2) {
		/* Slice height is neither rounded up nor aligned here. */
		size = height / slices * 4 * attr->res.width * 3;
		max_size = max_height / slices * 4 * attr->max_res.width * 3;
		if (attr->data_type != VI_DATA_TYPE_RGB_LINEINTL) {
			size /= 2;
			max_size /= 2;
		}
		chn_num = stitch_attr->stitch_chn_num;
		*(int *)(chn + 0x58) = chn_num * slices;
		*(int *)(chn + 0x5c) = (chn_num - 1) * 4;
		*(int *)(chn + 0x60) = size >= max_size ? size : max_size;
	}
	/* A frame_depth above 4 keeps the values already in the element. */

	ret = vi_dev_set_chn_mode(*(int *)(chn + 4), attr->mode,
				  *(int *)(chn + 0x58), *(int *)(chn + 0x5c));
	if (ret != 0) {
		ak_print(7, 1,
			 "[%s:%d] In stitch mode, failed to set vi channel[%d] mode:[%d], slice_num[%d], block_num[%d]!\n",
			 __func__, 0x1033, *(int *)(chn + 4), attr->mode,
			 *(int *)(chn + 0x58), *(int *)(chn + 0x5c));
		return ret;
	}
	ak_print(7, 4,
		 "[%s:%d] In stitch mode reset vi channel[%d] mode:[%d], slice_num[%d] block_num[%d]!\n",
		 __func__, 0x102d, *(int *)(chn + 4), attr->mode,
		 *(int *)(chn + 0x58), *(int *)(chn + 0x5c));

	ret = vi_dev_set_chn_buf_size(*(int *)(chn + 4), *(int *)(chn + 0x60));
	if (ret != 0) {
		ak_print(7, 1,
			 "[%s:%d] In stitch mode, failed to set vi channel[%d] buf size[%d]\n",
			 __func__, 0x1041, *(int *)(chn + 4),
			 *(int *)(chn + 0x60));
		return ret;
	}
	ak_print(7, 4,
		 "[%s:%d] In stitch mode, set vi channel[%d] buf size[%d]\n",
		 __func__, 0x103c, *(int *)(chn + 4), *(int *)(chn + 0x60));

	/* The buffer is cleared twice, as in stock. */
	memset(buf, 0, sizeof(buf));
	memset(buf, 0, sizeof(buf));
	snprintf(buf, sizeof(buf), "chn%d_slice_num=[%d]",
		 *(int *)(chn + 4), *(int *)(chn + 0x58));
	ak_debug_info(MODULE_ID_VI, DBG_TYPE_PARAM, buf);

	memset(buf, 0, sizeof(buf));
	snprintf(buf, sizeof(buf), "chn%d_block_num=[%d]",
		 *(int *)(chn + 4), *(int *)(chn + 0x5c));
	ak_debug_info(MODULE_ID_VI, DBG_TYPE_PARAM, buf);

	memset(buf, 0, sizeof(buf));
	snprintf(buf, sizeof(buf), "chn%d_buf_len=[%d]",
		 *(int *)(chn + 4), *(int *)(chn + 0x60));
	ak_debug_info(MODULE_ID_VI, DBG_TYPE_PARAM, buf);
	return 0;

bad_height:
	ak_print(7, 1,
		 "[%s:%d] the res.height[%d] or max_res.height[%d] can't support slice mode!\n",
		 __func__, 0xfba, height, max_height);
	return -1;
}

/*
 * Channel element: enable state at +0x0, channel id at +0x4, a VI_CHN_ATTR_EX
 * copy at +0x8, list node at +0x3c, stitch role at +0x64 (1 source, 2 master),
 * master channel id at +0x68, a VI_STITCH_ATTR copy at +0x6c, stitch id at
 * +0x84.
 *
 * Stock never reads chn_attr: the attributes of the stitch channel come from
 * its first source channel.
 */
int ak_vi_create_stitch_chn(VI_CHN chn_id, VI_CHN_ATTR_EX *chn_attr,
			    VI_STITCH_ATTR *stitch_attr)
{
	unsigned char *head;
	unsigned char *node;
	unsigned char *elem;
	unsigned char *next;
	unsigned char *prev;
	VI_CHN_ATTR_EX *first_attr = NULL;
	VI_CHN_ATTR_EX *attr;
	unsigned int i;
	int stitch_id;
	int ret = -1;
	char mode_name[64];
	char chn_str[64];
	char slave_str[64];
	char name[64];
	char json[256];

	(void)chn_attr;

	/* Stitch channels are 24..31. */
	if ((unsigned int)(chn_id - 24) > 7) {
		ak_print(7, 1, "[%s:%d]  vi_chn is incorrect[%d]\n",
			 __func__, 0x1068, chn_id);
		return ERROR_VI_INVALID_CHNID;
	}
	if (stitch_attr == NULL) {
		ak_print(7, 1, "[%s:%d]  Stitch channel info is invalid!\n",
			 __func__, 0x106f);
		return 0x101;
	}
	if (stitch_attr->mode != VERTICAL_STITCH &&
	    stitch_attr->mode != HORIZONTAL_STITCH) {
		ak_print(7, 1, "[%s:%d]  Stitch mode [%d] is invalid!\n",
			 __func__, 0x1076, stitch_attr->mode);
		return 0x101;
	}
	if (stitch_attr->stitch_chn_num - 2 > 2) {
		ak_print(7, 1, "[%s:%d]  Stitch src_chn_bit [%d] is invalid!\n",
			 __func__, 0x107d, stitch_attr->stitch_chn_num);
		return 0x101;
	}

	/* All sources must exist, be disabled and have matching attributes. */
	head = vi_ctrl.bytes + 0xc;
	for (i = 0; i < stitch_attr->stitch_chn_num; i++) {
		int bind_chn = stitch_attr->stitch_bind_chn[i];

		for (node = *(unsigned char **)head; node != head;
		     node = *(unsigned char **)node) {
			if (*(int *)(node - 0x3c + 4) == bind_chn)
				break;
		}
		if (node == head) {
			/* Stock prints the index here, not the channel id. */
			ak_print(7, 1,
				 "[%s:%d] Stitch src_chn_chn [%d] is not existed!\n",
				 __func__, 0x108c, i);
			return ERROR_VI_CHANNEL_NOT_EXIST;
		}
		elem = node - 0x3c;

		if (*(int *)elem == 1) {
			ak_print(7, 1,
				 "[%s:%d] Stitch src_chn_chn [%d] is should not be enabled!\n",
				 __func__, 0x1094, bind_chn);
			return ERROR_VI_CHANNEL_NOT_DISABLE;
		}

		attr = (VI_CHN_ATTR_EX *)(elem + 8);
		if (first_attr == NULL) {
			first_attr = attr;
			continue;
		}
		if (stitch_attr->mode == VERTICAL_STITCH) {
			if (first_attr->res.width != attr->res.width ||
			    first_attr->frame_depth != attr->frame_depth ||
			    first_attr->data_type != attr->data_type ||
			    first_attr->mode != attr->mode) {
				ak_print(7, 1,
					 "[%s:%d] Stitch chn attr did not match source chn [%d] attr!\n",
					 __func__, 0x10a8, bind_chn);
				return 0x101;
			}
		} else {
			if (first_attr->res.height != attr->res.height ||
			    first_attr->frame_depth != attr->frame_depth ||
			    first_attr->data_type != attr->data_type ||
			    first_attr->mode != attr->mode) {
				ak_print(7, 1,
					 "[%s:%d] Stitch chn attr did not match source chn [%d] attr!\n",
					 __func__, 0x10b4, bind_chn);
				return 0x101;
			}
			if (first_attr->mode != FRAME_MODE) {
				ak_print(7, 1,
					 "[%s:%d] HORIZONTAL_STITCH required chn [%d] must be frame mode!\n",
					 __func__, 0x10bc, *(int *)(elem + 4));
				return 0x101;
			}
		}
	}

	for (node = *(unsigned char **)head; node != head;
	     node = *(unsigned char **)node) {
		if (*(int *)(node - 0x3c + 4) == chn_id) {
			ak_print(7, 1,
				 "[%s:%d]  channel [%d] already existed!\n",
				 __func__, 0x10c6, chn_id);
			return 0x101;
		}
	}

	elem = vi_register_channel(chn_id);
	if (elem == NULL) {
		ak_print(7, 1, "[%s:%d] register vi channel [%d] failed!\n",
			 __func__, 0x10ce, chn_id);
		return ERROR_VI_CHANNEL_REGISTER_FAIL;
	}
	ak_print(7, 4, "[%s:%d] success register vi channel[%d]\n",
		 __func__, 0x10d2, chn_id);

	/* Take the lowest free stitch id. */
	for (stitch_id = 0; stitch_id < 8; stitch_id++) {
		if (!((global_stitch_id >> stitch_id) & 1))
			break;
	}
	if (stitch_id == 8) {
		/* Stock leaves the new channel registered on this path. */
		*(int *)(elem + 0x84) = -1;
		ak_print(7, 1,
			 "[%s:%d] stitch chn reaches the max limitation!\n",
			 __func__, 0x10d7);
		return 0x101;
	}
	*(int *)(elem + 0x84) = stitch_id;
	global_stitch_id |= 1 << stitch_id;

	for (i = 0; i < stitch_attr->stitch_chn_num; i++) {
		int *bind_chn = (int *)&stitch_attr->stitch_bind_chn[i];

		ret = vi_dev_set_chn_stitch_mode(*bind_chn, stitch_attr->mode,
						 i, stitch_attr->stitch_chn_num,
						 *(int *)(elem + 0x84));
		if (ret != 0) {
			ak_print(7, 1,
				 "[%s:%d] Set src chn [%d] stitch mode [%d] failed!\n",
				 __func__, 0x10e3, *bind_chn,
				 stitch_attr->mode);
			goto fail;
		}

		for (node = *(unsigned char **)head; node != head;
		     node = *(unsigned char **)node) {
			unsigned char *bind = node - 0x3c;

			if (*(int *)(bind + 4) == *bind_chn) {
				*(int *)(bind + 0x68) = chn_id;
				*(int *)(bind + 0x64) = 1;
				break;
			}
		}
	}

	*(int *)(elem + 0x64) = 2;
	*(int *)elem = 0;
	memcpy(elem + 0x6c, stitch_attr, 0x18);
	memcpy(elem + 8, first_attr, 0x34);

	attr = (VI_CHN_ATTR_EX *)(elem + 8);
	attr->chn_id = *(int *)(elem + 4);
	if (*(int *)(elem + 0x6c) == VERTICAL_STITCH) {
		attr->res.height = stitch_attr->stitch_chn_num *
				   first_attr->res.height;
		attr->max_res.height = stitch_attr->stitch_chn_num *
				       first_attr->max_res.height;
	} else if (*(int *)(elem + 0x6c) == HORIZONTAL_STITCH) {
		attr->res.width = stitch_attr->stitch_chn_num *
				  first_attr->res.width;
		attr->max_res.width = stitch_attr->stitch_chn_num *
				      first_attr->max_res.width;
	}

	memset(mode_name, 0, sizeof(mode_name));
	memset(chn_str, 0, sizeof(chn_str));
	memset(slave_str, 0, sizeof(slave_str));
	if (stitch_attr->mode == VERTICAL_STITCH)
		strcpy(mode_name, "vertical");
	else if (stitch_attr->mode == HORIZONTAL_STITCH)
		strcpy(mode_name, "horizontal");
	for (i = 0; i < stitch_attr->stitch_chn_num; i++) {
		snprintf(chn_str, sizeof(chn_str), "%d ",
			 stitch_attr->stitch_bind_chn[i]);
		strcat(slave_str, chn_str);
	}

	memset(name, 0, sizeof(name));
	snprintf(name, sizeof(name), "chn%d", chn_id);
	memset(json, 0, sizeof(json));
	snprintf(json, sizeof(json),
		 "{\"frame_rate\": %d,\"chn_res\": \"[%d*%d]\",\"frame_depth\": %d,\"data_type\": %d,\"chn_crop\": \"[%d:%d:%d:%d]\",\"stitch_num\": %d,\"stitch_mode\": \"%s\",\"chn%d_slave\": \"%s\",\"stitch_id\":\"%d\"}",
		 attr->frame_rate, attr->res.width, attr->res.height,
		 attr->frame_depth, attr->data_type, attr->crop.left,
		 attr->crop.top, attr->crop.width, attr->crop.height,
		 stitch_attr->stitch_chn_num, mode_name, chn_id, slave_str,
		 *(int *)(elem + 0x84));
	ak_dbg_json(MODULE_ID_VI, DBG_TYPE_PARAM, DBG_ACT_ADD_OBJ, name, json);
	return ret;

fail:
	/* Undo every source channel, including those not set yet. */
	for (i = 0; i < stitch_attr->stitch_chn_num; i++) {
		int *bind_chn = (int *)&stitch_attr->stitch_bind_chn[i];

		vi_dev_set_chn_stitch_mode(*bind_chn, DISABLED_STITCH, i,
					   stitch_attr->stitch_chn_num,
					   *(int *)(elem + 0x84));

		for (node = *(unsigned char **)head; node != head;
		     node = *(unsigned char **)node) {
			unsigned char *bind = node - 0x3c;

			if (*(int *)(bind + 4) == *bind_chn) {
				*(int *)(bind + 0x64) = 0;
				*(int *)(bind + 0x68) = 0;
				break;
			}
		}
	}

	/* Stock only releases ids 1..7, so id 0 stays taken. */
	stitch_id = *(int *)(elem + 0x84);
	if ((unsigned int)(stitch_id - 1) < 7)
		global_stitch_id &= ~(1 << stitch_id);

	/* Unlink the channel record and leave its node pointing at itself. */
	next = *(unsigned char **)(elem + 0x3c);
	prev = *(unsigned char **)(elem + 0x40);
	*(unsigned char **)(next + 4) = prev;
	*(unsigned char **)prev = next;
	*(unsigned char **)(elem + 0x3c) = elem + 0x3c;
	*(unsigned char **)(elem + 0x40) = elem + 0x3c;
	ak_mem_free(elem);
	return ret;
}

int ak_vi_destroy_stitch_chn(VI_CHN chn_id)
{
	unsigned char *head;
	unsigned char *node;
	unsigned char *elem;
	unsigned char *next;
	unsigned char *prev;
	unsigned int i;
	int stitch_id;
	char name[64];

	/* Stitch channels are 24..31. */
	if ((unsigned int)(chn_id - 24) > 7) {
		ak_print(7, 1, "[%s:%d]  vi_chn is incorrect[%d]\n",
			 __func__, 0x115a, chn_id);
		return 0x07000004;
	}

	head = vi_ctrl.bytes + 0xc;
	for (node = *(unsigned char **)head; node != head;
	     node = *(unsigned char **)node) {
		elem = node - 0x3c;
		if (*(int *)(elem + 4) == chn_id)
			goto found;
	}
	ak_print(7, 1, "[%s:%d] Channel [%d] is not existed!\n",
		 __func__, 0x1161, chn_id);
	return 0x101;

found:
	/* +0x64 is the stitch role: 2 marks a master stitch channel. */
	if (*(int *)(elem + 0x64) != 2) {
		ak_print(7, 1,
			 "[%s:%d] Channel [%d] is not a master stitch chn!\n",
			 __func__, 0x1168, chn_id);
		return 0x101;
	}
	if (*(int *)elem != 0) {
		ak_print(7, 1, "[%s:%d] Channel [%d] is not disable!\n",
			 __func__, 0x116e, chn_id);
		return 0x0700000c;
	}

	/*
	 * +0x70 is the number of bound channels, their ids start at +0x74 and
	 * +0x84 is the stitch id.
	 */
	for (i = 0; i < *(unsigned int *)(elem + 0x70); i++) {
		int *bind_chn = (int *)(elem + 0x74) + i;
		unsigned char *bind_node;

		vi_dev_set_chn_stitch_mode(*bind_chn, 0, i,
					   *(int *)(elem + 0x70),
					   *(int *)(elem + 0x84));

		for (bind_node = *(unsigned char **)head; bind_node != head;
		     bind_node = *(unsigned char **)bind_node) {
			unsigned char *bind = bind_node - 0x3c;

			if (*(int *)(bind + 4) == *bind_chn) {
				*(int *)(bind + 0x64) = 0;
				*(int *)(bind + 0x68) = 0;
				break;
			}
		}
	}

	/* Return the stitch id (1..7) to the bitmap. */
	stitch_id = *(int *)(elem + 0x84);
	if ((unsigned int)(stitch_id - 1) < 7)
		global_stitch_id &= ~(1 << stitch_id);

	/* Unlink the channel record and leave its node pointing at itself. */
	next = *(unsigned char **)(elem + 0x3c);
	prev = *(unsigned char **)(elem + 0x40);
	*(unsigned char **)(next + 4) = prev;
	*(unsigned char **)prev = next;
	*(unsigned char **)(elem + 0x3c) = elem + 0x3c;
	*(unsigned char **)(elem + 0x40) = elem + 0x3c;
	ak_mem_free(elem);

	memset(name, 0, sizeof(name));
	snprintf(name, sizeof(name), "chn%d", chn_id);
	ak_dbg_json(MODULE_ID_VI, DBG_TYPE_PARAM, DBG_ACT_DROP, name);
	return 0;
}

/* 20-byte device-control block. Second list head is at +0xc; element+0x3c is
 * its node link. */
int ak_vi_get_stitch_chn_info(VI_CHN chn_id, int *s_type,
			      int *stitch_master_chn_id)
{
	unsigned char *head;
	unsigned char *node;

	/* Valid channels are 0..7 and 16..19. */
	if (chn_id < 0 ||
	    (chn_id > 7 && (unsigned int)(chn_id - 16) > 3)) {
		ak_print(7, 1, "[%s:%d]  vi_chn is incorrect[%d]\n",
			 __func__, 0x119c, chn_id);
		return 0x07000004;
	}
	if (s_type == NULL) {
		ak_print(7, 1, "[%s:%d] s_type is NULL!\n", __func__, 0x11a2);
		return 0x101;
	}
	if (stitch_master_chn_id == NULL) {
		ak_print(7, 1, "[%s:%d] stitch_master_chn_id is NULL!\n",
			 __func__, 0x11a8);
		return 0x101;
	}

	head = vi_ctrl.bytes + 0xc;
	for (node = *(unsigned char **)head; node != head;
	     node = *(unsigned char **)node) {
		unsigned char *elem = node - 0x3c;

		if (*(int *)(elem + 4) == chn_id) {
			*s_type = *(int *)(elem + 0x64);
			*stitch_master_chn_id = *(int *)(elem + 0x68);
			return 0;
		}
	}

	ak_print(7, 1, "[%s:%d] Channel [%d] is not existed!\n",
		 __func__, 0x11af, chn_id);
	return 0x101;
}

/* 20-byte device-control block. Second list head is at +0xc; element+0x3c is
 * its node link. */
int ak_vi_get_chn_status(VI_CHN chn_id, int *status)
{
	unsigned char *head;
	unsigned char *node;

	/* Only channels whose bit is set in 0xff0f00ff are valid. */
	if ((unsigned int)chn_id >= 0x20 ||
	    ((0xff0f00ffU >> (chn_id & 0xff)) & 1) == 0) {
		ak_print(7, 1, "[%s:%d]  vi_chn is incorrect[%d]\n",
			 __func__, 0x11c8, chn_id);
		return 0x07000004;
	}
	if (status == NULL) {
		ak_print(7, 1, "[%s:%d] Pointer of status is NULL\n",
			 __func__, 0x11cd);
		return 0x101;
	}

	head = vi_ctrl.bytes + 0xc;
	for (node = *(unsigned char **)head; node != head;
	     node = *(unsigned char **)node) {
		unsigned char *elem = node - 0x3c;

		if (*(int *)(elem + 4) == chn_id) {
			*status = *(int *)elem;
			return 0;
		}
	}

	ak_print(7, 1, "[%s:%d] Channel [%d] is not existed!\n",
		 __func__, 0x11d5, chn_id);
	return 0x0700000a;
}

int ak_vi_get_y_data(VI_CHN chn_id, struct crop_info *rect,
		     unsigned char *buf, unsigned int buf_len)
{
	unsigned char *dev;
	unsigned char *head;
	unsigned char *node;

	/* Valid channels: 0..7 and 16..19. */
	if (chn_id < 0 ||
	    (chn_id > 7 && (unsigned int)(chn_id - 16) > 3)) {
		ak_print(7, 1, "[%s:%d]  vi_chn is incorrect[%d]\n",
			 __func__, 0x11f4, chn_id);
		return ERROR_VI_INVALID_CHNID;
	}
	if (rect == NULL) {
		ak_print(7, 1, "[%s:%d] rect is NULL!\n", __func__, 0x11fa);
		return 0x101;
	}
	if (buf == NULL) {
		ak_print(7, 1, "[%s:%d] buf is NULL!\n", __func__, 0x1200);
		return 0x101;
	}

	/* Stock picks device 0 for channels 0, 1 and 16, device 1 for all
	 * the others (including 4..7 and 18..19). */
	dev = vi_find_device(chn_id != 16 && chn_id > 1);
	if (dev == NULL) {
		ak_print(7, 1,
			 "[%s:%d] Channel [%d] is master Device is not open yet!\n",
			 __func__, 0x1212, chn_id);
		return ERROR_VI_CHANNEL_DEVICE_NOT_OPEN;
	}
	/* The first word of the device record is 1 once it is enabled. */
	if (*(int *)dev != 1) {
		ak_print(7, 1, "[%s:%d] vi device should be enable first!\n",
			 __func__, 0x1218);
		return ERROR_VI_DEV_NOT_ENABLE;
	}

	head = vi_ctrl.bytes + 0xc;
	for (node = *(unsigned char **)head; node != head;
	     node = *(unsigned char **)node) {
		unsigned char *elem = node - 0x3c;
		int chn_width;
		int chn_height;

		if (*(int *)(elem + 4) != chn_id)
			continue;
		if (*(int *)elem != 1) {
			ak_print(7, 1,
				 "[%s:%d] vi channel [%d] should be enable first!\n",
				 __func__, 0x1227, chn_id);
			return ERROR_VI_CHANNEL_NOT_ENABLE;
		}

		/* The channel's VI_CHN_ATTR_EX copy starts at +0x8. */
		chn_width = *(int *)(elem + 0x10);
		chn_height = *(int *)(elem + 0x14);
		/* left and top equal to 0 are rejected too, as in stock. */
		if (rect->left >= chn_width ||
		    chn_width < rect->left + rect->width ||
		    rect->top >= chn_height ||
		    rect->left <= 0 || rect->top <= 0 ||
		    rect->width <= 0 || rect->height <= 0 ||
		    chn_height < rect->top + rect->height) {
			ak_print(7, 1,
				 "[%s:%d] rect [%d, %d, %d, %d] is exceed chn [%d, %d]\n",
				 __func__, 0x1236, rect->left, rect->top,
				 rect->width, rect->height, chn_width,
				 chn_height);
			return 0x101;
		}
		if ((unsigned int)rect->width * (unsigned int)rect->height >
		    buf_len) {
			ak_print(7, 1,
				 "[%s:%d] buf_len %d is not enough for rect [%d , %d].\n",
				 __func__, 0x123e, buf_len, rect->width,
				 rect->height);
			return 0x101;
		}
		/* +0x20 is the channel mode, 1 = SLICE_MODE. */
		if (*(int *)(elem + 0x20) == SLICE_MODE) {
			ak_print(7, 1,
				 "[%s:%d] vi channel [%d] is slice mode, not support get y data\n",
				 __func__, 0x1244, chn_id);
			return 0x101;
		}
		return vi_dev_get_y_data(*(int *)(dev + 4), chn_id, rect, buf,
					 buf_len);
	}

	ak_print(7, 1, "[%s:%d] Channel [%d] is not existed!\n",
		 __func__, 0x1221, chn_id);
	return ERROR_VI_CHANNEL_NOT_EXIST;
}

__attribute__((section(".fastbootcode"))) __attribute__((section(".fastbootcode")))
int ak_vi_set_dev_attr(VI_DEV dev_id, VI_DEV_ATTR *dev_attr)
{
	RECTANGLE_S sensor_res = { 0 };
	struct crop_info crop = { 0 };
	unsigned char *dev;
	int main_width, main_height, sub_width, sub_height;
	int ret;
	char info[64];

	if ((unsigned int)dev_id > 3) {
		ak_print(7, 1, "[%s:%d] Unsupport Dev id:[%d]\n",
			 __func__, 0x348, dev_id);
		return ERROR_VI_INVALID_DEVID;
	}
	if (dev_attr == NULL) {
		ak_print(7, 1, "[%s:%d] dev_attr is NULL!\n", __func__, 0x34e);
		return 0x101;
	}
	if (dev_id != dev_attr->dev_id) {
		ak_print(7, 1, "[%s:%d] dev id [%d] is not match the dev id in attr[%d]\n",
			 __func__, 0x354, dev_id, dev_attr->dev_id);
		return ERROR_VI_DEVID_NOT_MATCH;
	}
	if ((unsigned int)dev_attr->interf_mode >= VI_INTF_TOTAL) {
		ak_print(7, 1, "[%s:%d] interface mode[%d] is out of rang [%d,%d)\n",
			 __func__, 0x35c, dev_attr->interf_mode, 0, VI_INTF_TOTAL);
		return 0x101;
	}
	dev = vi_find_device(dev_id);
	if (dev == NULL) {
		ak_print(7, 1,
			 "[%s:%d] Can't find the video device according to the dev id[%d]\n",
			 __func__, 0x366, dev_id);
		return ERROR_VI_DEVID_NOT_OPEN;
	}
	if (*(int *)(dev + 0x4c) == 0) {
		ak_print(7, 1, "[%s:%d] dev id[%d] isp conf not loaded!\n",
			 __func__, 0x36d, dev_id);
		return ERROR_VI_ISP_CONF_NOT_LOADED;
	}
	ret = ak_vi_get_sensor_resolution(dev_id, &sensor_res);
	if (ret != 0) {
		ak_print(7, 1, "[%s:%d] get sensor resolution failed!\n", __func__, 0x377);
		return ret;
	}
	if ((int32_t)((uint32_t)dev_attr->crop.left + dev_attr->crop.width) > sensor_res.width ||
	    (int32_t)((uint32_t)dev_attr->crop.top + dev_attr->crop.height) > sensor_res.height) {
		ak_print(7, 1, "[%s:%d] the crop is out the sensor resolution[%d*%d]!\n",
			 __func__, 0x37f, sensor_res.width, sensor_res.height);
		return 0x101;
	}

	main_width = dev_attr->max_width;
	main_height = dev_attr->max_height;
	sub_width = dev_attr->sub_max_width;
	sub_height = dev_attr->sub_max_height;
	if (main_width < 18 || main_width > 2304 || main_height < 18 || main_height > 1296 ||
	    sub_width < 18 || sub_width > 1280 || sub_height < 18 || sub_height > 1024) {
		ak_print(7, 1, "[%s:%d] the res is out the range main[%d*%d]sub[%d*%d], min[%d*%d]!\n",
			 __func__, 0x390, 2304, 1296, 1280, 1024, 18, 18);
		return 0x101;
	}

	memcpy(&crop, &dev_attr->crop, sizeof(crop));
	crop.width = ((uint32_t)crop.width + 1) & ~1U;
	crop.height = ((uint32_t)crop.height + 1) & ~1U;
	main_width = (main_width + 31) & ~31;
	main_height = (main_height + 7) & ~7;
	sub_width = (sub_width + 31) & ~31;
	sub_height = (sub_height + 7) & ~7;

	if (crop.left < 0 || crop.top < 0) {
		ak_print(7, 1, "[%s:%d] crop argument error, left: %d, top: %d\n",
			 "vi_check_dev_resolution_align", 0x300, crop.left, crop.top);
		goto invalid_alignment;
	}
	if (crop.width <= 0 || crop.height <= 0) {
		ak_print(7, 1, "[%s:%d] crop argument error, w: %d, h: %d\n",
			 "vi_check_dev_resolution_align", 0x306, crop.width, crop.height);
		goto invalid_alignment;
	}
	if (main_width == 0 || main_height == 0) {
		ak_print(7, 1, "[%s:%d] main chn argument error, w: %d, h: %d\n",
			 "vi_check_dev_resolution_align", 0x30d, main_width, main_height);
		goto invalid_alignment;
	}
	if (sub_width == 0 || sub_height == 0) {
		/* The stock sub-channel error prints the main-channel dimensions. */
		ak_print(7, 1, "[%s:%d] sub chn argument error, w: %d, h: %d\n",
			 "vi_check_dev_resolution_align", 0x314, main_width, main_height);
		goto invalid_alignment;
	}
	if (sub_width > crop.width || sub_height > crop.height) {
		ak_print(7, 1,
			 "[%s:%d] the sub_max_width(32 align)/height(8 align):[%d][%d] should not larger then crop resolution[%d][%d]\n",
			 __func__, 0x3a0, sub_width, sub_height, crop.width, crop.height);
		return ERROR_VI_ATTR_PARM_WRONG;
	}

	dev_attr->crop.width = crop.width;
	dev_attr->crop.height = crop.height;
	dev_attr->max_width = main_width;
	dev_attr->max_height = main_height;
	dev_attr->sub_max_width = sub_width;
	dev_attr->sub_max_height = sub_height;

	if (*(void **)(dev + 8) == NULL) {
		/* The device record stores configured memory sizes in KiB at +0x54
		 * through +0x60; +0x50 receives the actual allocated byte count. */
		uint32_t pixels = (uint32_t)crop.width * crop.height;
		uint32_t y_min = (int32_t)pixels >> 1;
		uint32_t y_max = pixels * 2;
		uint32_t uv_min = (int32_t)pixels >> 3;
		uint32_t uv_max = y_min;
		uint32_t mem_max = pixels * 3;
		uint32_t mem_min = (int32_t)mem_max >> 2;
		uint32_t y_size = *(uint32_t *)(dev + 0x58) << 10;
		uint32_t u_size = *(uint32_t *)(dev + 0x5c) << 10;
		uint32_t v_size = *(uint32_t *)(dev + 0x60) << 10;

		if (y_size < y_min || y_size > y_max ||
		    u_size < uv_min || u_size > uv_max ||
		    v_size < uv_min || v_size > uv_max) {
			ak_print(7, 3,
				 "[%s:%d] The 3DNR yuv size[%d][%d][%d] is out of range [%d:%d][%d:%d][%d:%d] bytes!\n",
				 __func__, 0x3c1, (int)y_size, (int)u_size, (int)v_size,
				 (int)y_min, (int)y_max, (int)uv_min, (int)uv_max,
				 (int)uv_min, (int)uv_max);
			*(int *)(dev + 0x58) = 0;
			*(int *)(dev + 0x5c) = 0;
			*(int *)(dev + 0x60) = 0;
		}
		if (*(int *)(dev + 0x54) != 0) {
			uint32_t mem_size = *(uint32_t *)(dev + 0x54) << 10;

			if (mem_size < mem_min || mem_size > mem_max) {
				ak_print(7, 1,
					 "[%s:%d] The 3DNR mem_size[%d] is out of range [%d:%d] bytes,used default value!\n",
					 __func__, 0x3cb, (int)mem_size, (int)mem_min, (int)mem_max);
				*(int *)(dev + 0x54) = 0;
			}
		}
		*(void **)(dev + 8) = isp_3D_NR_create(dev_id, dev_attr->crop.width,
			dev_attr->crop.height, (int *)(dev + 0x50),
			*(uint32_t *)(dev + 0x54) << 10, *(uint32_t *)(dev + 0x58) << 10,
			*(uint32_t *)(dev + 0x5c) << 10, *(uint32_t *)(dev + 0x60) << 10);
	}

	ret = vi_dev_set_interface_mode(*(int *)(dev + 4), dev_attr->interf_mode);
	if (ret != 0) {
		ak_print(7, 1, "[%s:%d] Set dev[%d] interface mode to [%d] failed!\n",
			 "vi_set_dev_attr", 0x328, *(int *)(dev + 4), dev_attr->interf_mode);
		return ret;
	}
	ret = vi_dev_set_frame_rate(*(int *)(dev + 4), dev_attr->frame_rate);
	if (ret != 0) {
		ak_print(7, 1, "[%s:%d] Set dev[%d] frame_rate to [%d] failed!\n",
			 "vi_set_dev_attr", 0x32f, *(int *)(dev + 4), dev_attr->frame_rate);
		return ret;
	}
	ret = vi_dev_set_crop_attr(*(int *)(dev + 4), dev_attr->crop.left,
		dev_attr->crop.top, dev_attr->crop.width, dev_attr->crop.height);
	memcpy(dev + 0xc, dev_attr, sizeof(*dev_attr));
	if (ret != 0)
		return ret;

	memset(info, 0, sizeof(info));
	memset(info, 0, sizeof(info));
	snprintf(info, sizeof(info), "vi%d_id=%d", dev_id, dev_id);
	ak_debug_info(7, 0, info);
	memset(info, 0, sizeof(info));
	snprintf(info, sizeof(info), "vi%d_intf_mode=%d", dev_id, dev_attr->interf_mode);
	ak_debug_info(7, 0, info);
	memset(info, 0, sizeof(info));
	snprintf(info, sizeof(info), "vi%d_crop=[%d,%d,%d,%d]", dev_id,
		 dev_attr->crop.left, dev_attr->crop.top, dev_attr->crop.width, dev_attr->crop.height);
	ak_debug_info(7, 0, info);
	memset(info, 0, sizeof(info));
	snprintf(info, sizeof(info), "vi%d_max_res=[%d*%d]", dev_id,
		 dev_attr->max_width, dev_attr->max_height);
	ak_debug_info(7, 0, info);
	memset(info, 0, sizeof(info));
	snprintf(info, sizeof(info), "vi%d_frame_rate=%d", dev_id, dev_attr->frame_rate);
	ak_debug_info(7, 0, info);
	memset(info, 0, sizeof(info));
	snprintf(info, sizeof(info), "vi%d_sub_max_res=[%d*%d]", dev_id,
		 dev_attr->sub_max_width, dev_attr->sub_max_height);
	ak_debug_info(7, 0, info);
	memset(info, 0, sizeof(info));
	snprintf(info, sizeof(info), "vi%d_3DNR_memsize=[%d:%d]", dev_id,
		 *(int *)(dev + 0x54), *(int *)(dev + 0x50));
	ak_debug_info(7, 0, info);
	return 0;

invalid_alignment:
	ak_print(7, 1, "[%s:%d] check device resolution attribute argument failed!\n",
		 __func__, 0x398);
	return ERROR_VI_ATTR_PARM_WRONG;
}

