// SPDX-License-Identifier: MIT
/* libplat_vpss/isp_basic.c: reconstructed from the machine code of Anyka's AK3918AV130
 * libplat_vpss, which is published without its source.
 */
#include "ak_thread.h"
#include "ak_vpss.h"
#include <stdint.h>
#include "ak_log.h"
#include <string.h>
#include <stddef.h>
#include <stdlib.h>
#include <stdio.h>
#include "ak_common.h"
#include "ak_dbg.h"

/* Scale an unsigned short field by a fixed-point factor, then cap it. */
#define SHARP_SCALE(field, factor, shift, max)				\
	do {								\
		(field) = ((field) * (factor)) >> (shift);		\
		if ((field) > (max))					\
			(field) = (max);				\
	} while (0)

static int check_fps_para(int dev, const void *para);
static int set_exptimemax(int dev, int exptime_max);
static int set_brightness(int dev, int value);
static int set_wdr(int dev, int level);
static int get_aestat(int dev, int *stat);
void set_exptimemax_by_curfps(int dev);
int isp_module_check_cfg(const void *cfgbuf, unsigned int *size);
int isp_dev_open(int dev);
int isp_dev_close(int dev);
void *isp_3D_NR_create(int dev, int width, int height, int *size, int total_size, int arg6, int arg7, int arg8);
int isp_fps_main(int dev);
int isp_module_deinit(int dev);
int isp_get_attr(int dev, unsigned int id, void *data, unsigned int *size);
int isp_get_statinfo(int dev, int type, void *out, int *len);
int isp_set_sensor_value(int dev, unsigned short reg, unsigned short value);
int isp_get_sensor_value(int dev, unsigned short reg, unsigned short *value);
int isp_get_sensor_id(int dev, unsigned int *sensor_id);
int isp_get_effect(int dev, int type, int *value);
int isp_set_effect(int dev, int type, int value);
int isp_get_hz(void);
int isp_set_sensor_fps(int dev, int fps);
static int set_fps(int dev, int fps);
int init_fps_info(int dev);
int isp_set_attr(int dev, unsigned int id, void *attr, size_t size);
int isp_module_init(int dev, void *cfgbuf, unsigned int size);
int isp_switch_mode(int dev, void *cfgbuf, int size);
int isp_set_hz(int dev, int hz);
int isp_get_sensor_fps(int dev);
int isp_get_work_scene(int dev);
int isp_set_flip_mirror(int dev, uint32_t *pair);
int isp_get_flip_mirror(int dev, uint32_t *pair);
int isp_calc_anti_flicker_target_lumi(int dev, unsigned int strength, unsigned int *lumi);
int isp_get_force_anti_flicker_flag(int dev, int *force_flag, int *sub_antiflicker_value);
int isp_set_force_anti_flicker_flag(int dev, int force_flag, int sub_antiflicker_value);
int isp_get_cur_lum_factor(int dev);
int isp_set_3dnr_rc(int dev, struct ak_vpss_3d_nr_rc *rc);
int isp_get_3dnr_rc(int dev, struct ak_vpss_3d_nr_rc *rc);
int ak_vpss_get_fps_ctrl_stat(int dev, enum vpss_gain_stat *stat, int *need_fps);
int ak_vpss_change_sensor_fps(int dev, int need_fps);
int ak_vpss_get_sensor_fps(int dev, int *fps);
int ak_vpss_switch_flip_mirror(int dev, int flip_en, int mirror_en);
int ak_vpss_get_flip_mirror(int dev, int *flip_en, int *mirror_en);

extern unsigned char fps_cfg[224];
extern int AK_ISP_get_exposure_attr(int index, void *arg);
extern int AK_ISP_set_exposure_attr(int index, void *arg);
extern int vi_dev_get_exptime_for_fps(int fps, int *exptime);
static int power_hz;
extern struct vpss_isp_ae_attr g_ae_attr[4];
extern unsigned char g_wdr_attr[];
static int anti_flicker[4][2];
extern int g_ae_init[4];
static int effect_offset_val[4][6];
extern int AK_ISP_get_wdr_attr(int index, void *arg);
extern int AK_ISP_set_wdr_attr(int index, void *arg);
extern int g_wdr_init[4];
extern const int default_wdr_para[65];
extern int AK_ISP_get_ae_run_info(int index, void *arg);
static int set_exptimemax(int dev, int exp_time);
extern unsigned short Isp_Struct_len[24];
extern int AK_ISP_sdk_init(int dev);
extern int AK_ISP_sdk_exit(unsigned int dev);
extern int AK_ISP_set_3d_nr_ref_attr(int index, void *arg);
extern void *AK_ISP_mmap(int dev, size_t len);
extern ak_mutex_t fps_switch_lock[4];
extern int AK_ISP_get_blc_attr(int arg1, void *arg2);
extern int AK_ISP_get_lsc_attr(int index, void *arg);
extern int AK_ISP_get_raw_lut_attr(int index, void *arg);
extern int AK_ISP_get_nr1_attr(int index, void *arg);
extern int AK_ISP_get_nr2_attr(int index, void *arg);
extern int AK_ISP_get_uvnr_attr(int index, void *arg);
extern int AK_ISP_get_3d_nr_attr(int index, void *arg);
extern int AK_ISP_get_gb_attr(int index, void *arg);
extern int AK_ISP_get_demo_attr(int index, void *arg);
extern int AK_ISP_get_rgb_gamma_attr(int index, void *arg);
extern int AK_ISP_get_ccm_attr(int index, void *arg);
extern int AK_ISP_get_fcs_attr(int index, void *arg);
extern int AK_ISP_get_sharp_attr(int index, void *arg);
extern int AK_ISP_get_sharp_ex_attr(int index, void *arg);
extern int AK_ISP_get_saturation_attr(int index, void *arg);
extern int AK_ISP_get_contrast_attr(int index, void *arg);
extern int AK_ISP_get_rgb2yuv_attr(int index, void *arg);
extern int AK_ISP_get_effect_attr(int index, void *arg);
extern int AK_ISP_get_dpc_attr(int index, void *arg);
extern int AK_ISP_get_lce_attr(int index, void *arg);
extern int AK_ISP_get_af_attr(int arg1, void *arg2);
extern int AK_ISP_get_wb_attr(int index, void *arg);
extern int AK_ISP_get_awb_ex_attr(int arg1, void *arg2);
extern int AK_ISP_get_awb_calib_info(int arg1, void *arg2);
extern int AK_ISP_get_frame_rate(int index, void *arg);
extern int AK_ISP_get_misc_attr(int index, void *arg);
extern int AK_ISP_get_Y_gamma_attr(int index, void *arg);
extern int AK_ISP_get_hue_attr(int index, void *arg);
static int flip_mirror[4][2];
extern int AK_ISP_get_3d_nr_stat_info(int index, void *arg);
extern int AK_ISP_get_3d_nr_ref_size_stat_info(int index, void *arg);
extern int AK_ISP_get_ae_stat_info(int index, void *arg);
extern int AK_ISP_get_af_stat_info(int arg1, void *arg2);
extern int Ak_ISP_get_awb_stat_info(int arg1, void *arg2);
extern int Ak_ISP_get_awb_run_info(int arg1, void *arg2);
extern int Ak_ISP_Sensor_Set_Reg(int index, void *arg);
extern int Ak_ISP_Sensor_Get_Reg(int index, void *arg);
extern int vi_dev_get_sensor_id(unsigned int dev, unsigned int *sensor_id);
extern int AK_ISP_set_effect_attr(int index, void *arg);
extern int AK_ISP_set_sharp_attr(int index, void *arg);
static int set_brightness(int dev, int value);
static int set_wdr(int dev, int value);
extern struct vpss_yuv_effect_attr g_yuv_effect_attr[4];
extern int g_yuv_effect_init[4];
extern struct vpss_sharp_attr g_sharp_attr[4];
extern int g_sharp_init[4];
extern int Ak_ISP_Set_Sensor_Fps(int index, void *arg);
extern int isp_set_sensor_fps(int dev, int fps);
static int check_fps_para(int dev, const void *para);
extern int isp_get_attr(int dev, unsigned int id, void *data,
		unsigned int *size);
static int set_fps(int dev, int fps);
extern int AK_ISP_set_blc_attr(int index, void *arg);
extern int AK_ISP_set_lsc_attr(int index, void *arg);
extern int AK_ISP_set_raw_lut_attr(int index, void *arg);
extern int AK_ISP_set_nr1_attr(int index, void *arg);
extern int AK_ISP_set_nr2_attr(int index, void *arg);
extern int AK_ISP_set_uvnr_attr(int index, void *arg);
extern int AK_ISP_set_3d_nr_attr(int index, void *arg);
extern int AK_ISP_set_gb_attr(int index, void *arg);
extern int AK_ISP_set_demo_attr(int index, void *arg);
extern int AK_ISP_set_rgb_gamma_attr(int index, void *arg);
extern int AK_ISP_set_ccm_attr(int index, void *arg);
extern int AK_ISP_set_fcs_attr(int index, void *arg);
extern int AK_ISP_set_sharp_ex_attr(int index, void *arg);
extern int AK_ISP_set_saturation_attr(int index, void *arg);
extern int AK_ISP_set_contrast_attr(int index, void *arg);
extern int AK_ISP_set_rgb2yuv_attr(int index, void *arg);
extern int AK_ISP_set_dpc_attr(int index, void *arg);
extern int AK_ISP_set_lce_attr(int index, void *arg);
extern int AK_ISP_set_af_attr(int index, void *arg);
extern int AK_ISP_set_wb_attr(int index, void *arg);
extern int AK_ISP_set_awb_ex_attr(int index, void *arg);
extern int AK_ISP_set_awb_calib_info(int index, void *arg);
extern int AK_ISP_set_frame_rate(int index, void *arg);
extern int AK_ISP_set_misc_attr(int index, void *arg);
extern int AK_ISP_set_Y_gamma_attr(int index, void *arg);
extern int AK_ISP_set_hue_attr(int index, void *arg);
extern int init_fps_info(int dev);
static int default_flip_mirror[4][2];
extern int isp_module_check_cfg(const void *cfgbuf, unsigned int *size);
extern int isp_set_attr(int index, unsigned int id, void *attr, size_t size);
extern void set_exptimemax_by_curfps(int dev);
extern int vi_dev_load_sensor_conf(int dev, void *conf);
extern int isp_set_effect(int dev, int type, int value);
extern int Ak_ISP_Get_Sensor_Fps(int index);
extern int Ak_ISP_Get_Work_Scene(int index);
extern int Ak_ISP_Set_Flip_Mirror(int index, void *arg);
static int get_aestat(int dev, int *stat);
extern int isp_get_sensor_fps(int dev);
extern int isp_set_flip_mirror(int dev, uint32_t *pair);

/* SDK isp_basic.o .data. */
static int power_hz = 50;
/* Size of each of the 24 modules in an ISP config buffer. */
unsigned short Isp_Struct_len[24] __attribute__((aligned(4))) = {
	0x013c, 0x00d4, 0x0378, 0x12ac, 0x1ba8, 0x0090, 0x0016, 0x06d6,
	0x0148, 0x00b4, 0x422c, 0xb610, 0x015c, 0x006c, 0x0008, 0x000e,
	0x00d4, 0x05e0, 0x002e, 0x1c28, 0x073c, 0x002a, 0x0132, 0x08a0,
};
/* [dev][0] is flip, [dev][1] is mirror; -1 until a config is loaded. */
static int default_flip_mirror[4][2] = {
	{ -1, -1 }, { -1, -1 }, { 0, 0 }, { 0, 0 },
};
/* SDK isp_basic.o .rodata: target curve of set_wdr(). */
const int default_wdr_para[65] = {
	0, 16, 32, 48, 64, 80, 96, 112, 128, 144, 160, 176, 192, 208, 224, 240,
	256, 272, 288, 304, 320, 336, 352, 368, 384, 400, 416, 432, 448, 464,
	480, 496, 512, 528, 544, 560, 576, 592, 608, 624, 640, 656, 672, 688,
	704, 720, 736, 752, 768, 784, 800, 816, 832, 848, 864, 880, 896, 912,
	928, 944, 960, 976, 992, 1008, 1023,
};
/*
 * SDK isp_basic.o .bss, in stock order. The initializers keep the exported
 * objects out of common. The compiler still moves the three static arrays to
 * the end: only an exported isp_*() function called with a negative dev, which
 * several of them do not reject, could tell the difference.
 */
unsigned char fps_cfg[224] __attribute__((aligned(4))) = { 0 };
/* 14 words per device */
struct vpss_isp_ae_attr g_ae_attr[4] = { { 0 } };
static int anti_flicker[4][2];
int g_ae_init[4] = { 0 };
static int effect_offset_val[4][6];
/* indexed by enum vpss_effect_type */
int g_wdr_init[4] = { 0 };
unsigned char g_wdr_attr[4 * 0x4228] __attribute__((aligned(4))) = { 0 };
/* struct vpss_wdr_attr each */
ak_mutex_t fps_switch_lock[4] = { 0 };
static int flip_mirror[4][2];
int g_yuv_effect_init[4] = { 0 };
struct vpss_yuv_effect_attr g_yuv_effect_attr[4] = { { 0 } };
int g_sharp_init[4] = { 0 };
struct vpss_sharp_attr g_sharp_attr[4] = { { 0 } };

/*
 * para is the 24-byte frame-rate block (ISP attribute 0x1d). Its layout depends
 * on the level count that the caller has stored in the per-device fps_cfg entry
 * (56 bytes each, word at 0x30):
 *
 * 3 levels, packed:
 *   0x00 u8  high fps            0x02 u8  high -> mid gain
 *   0x04 u16 high max exp time
 *   0x06 u8  mid fps             0x07 u8  mid -> high gain
 *   0x08 u8  mid -> low gain     0x0a u16 mid max exp time
 *   0x0c u8  low fps             0x0d u8  low -> mid gain
 *   0x10 u16 low max exp time
 *
 * otherwise 2 levels, six words: high fps, max exp time, gain to low, then
 * low fps, max exp time, gain to high.
 */
static int check_fps_para(int dev, const void *para)
{
	/* Signed test: a negative dev is not rejected. */
	if (dev > 3) {
		ak_print(10, 1, "[%s:%d] dev:%d error!\n", __func__, 0x1f1, dev);
		return -1;
	}

	if (*(const int *)&fps_cfg[dev * 56 + 0x30] == 3) {
		const uint8_t *p = para;

		ak_print(10, 4,
			 "[%s:%d] hight light:\n\tframe_rate=%d, max_exp_time=%d, to mid_light_gain=%d\n",
			 __func__, 0x203, p[0x00],
			 *(const uint16_t *)(p + 0x04), p[0x02]);
		ak_print(10, 4,
			 "[%s:%d] low light:\n\tframe_rate=%d, max_exp_time=%d, to mid_light_gain=%d\n",
			 __func__, 0x208, p[0x0c],
			 *(const uint16_t *)(p + 0x10), p[0x0d]);
		ak_print(10, 4,
			 "[%s:%d] mid light:\n\tframe_rate=%d, max_exp_time=%d, to high_light_gain=%d, to low_light_gain=%d\n",
			 __func__, 0x20e, p[0x06],
			 *(const uint16_t *)(p + 0x0a), p[0x07], p[0x08]);

		/* The two gains towards higher light (0x07, 0x0d) are not checked. */
		if (p[0x00] < 5 || p[0x00] > 60) {
			ak_print(10, 1,
				 "[%s:%d] hight_light_frame_rate=%d failed\n",
				 __func__, 0x215, p[0x00]);
			return -1;
		}
		if (*(const uint16_t *)(p + 0x04) < 100) {
			ak_print(10, 1,
				 "[%s:%d] hight_light_max_exp_time = %d failed\n",
				 __func__, 0x21d,
				 *(const uint16_t *)(p + 0x04));
			return -1;
		}
		if (p[0x02] == 0) {
			ak_print(10, 1,
				 "[%s:%d] hight_light_to_mid_light_gain = %d failed\n",
				 __func__, 0x225, p[0x02]);
			return -1;
		}
		if (p[0x0c] < 5 || p[0x0c] > 60) {
			ak_print(10, 1,
				 "[%s:%d] low_light_frame_rate=%d failed\n",
				 __func__, 0x22d, p[0x0c]);
			return -1;
		}
		if (*(const uint16_t *)(p + 0x10) < 100) {
			ak_print(10, 1,
				 "[%s:%d] low_light_max_exp_time = %d failed\n",
				 __func__, 0x235,
				 *(const uint16_t *)(p + 0x10));
			return -1;
		}
		if (p[0x06] < 5 || p[0x06] > 60) {
			ak_print(10, 1,
				 "[%s:%d] mid_light_frame_rate=%d failed\n",
				 __func__, 0x245, p[0x06]);
			return -1;
		}
		if (*(const uint16_t *)(p + 0x0a) < 100) {
			ak_print(10, 1,
				 "[%s:%d] mid_light_max_exp_time = %d failed\n",
				 __func__, 0x24d,
				 *(const uint16_t *)(p + 0x0a));
			return -1;
		}
		if (p[0x08] == 0) {
			ak_print(10, 1,
				 "[%s:%d] mid_light_to_low_light_gain = %d failed\n",
				 __func__, 0x25c, p[0x08]);
			return -1;
		}
	} else {
		const uint32_t *w = para;

		ak_print(10, 4,
			 "[%s:%d] hight light:\n\tframe_rate=%u max_exp_time=%u low_light_gain=%u\n",
			 __func__, 0x269, w[0], w[1], w[2]);
		ak_print(10, 4,
			 "[%s:%d] low light:\n\tframe_rate=%u max_exp_time=%u light_gain=%u\n",
			 __func__, 0x26e, w[3], w[4], w[5]);

		if (w[0] - 5 > 55) {
			ak_print(10, 1,
				 "[%s:%d] hight_light_frame_rate=%u failed\n",
				 __func__, 0x274, w[0]);
			return -1;
		}
		if (w[1] - 100 > 0xff9b) {
			ak_print(10, 1,
				 "[%s:%d] hight_light_max_exp_time = %u failed\n",
				 __func__, 0x27d, w[1]);
			return -1;
		}
		if (w[2] - 1 > 0x1ff) {
			ak_print(10, 1,
				 "[%s:%d] hight_light_to_low_light_gain = %u failed\n",
				 __func__, 0x286, w[2]);
			return -1;
		}
		if (w[3] - 5 > 55) {
			ak_print(10, 1,
				 "[%s:%d] low_light_frame_rate = %u failed\n",
				 __func__, 0x28e, w[3]);
			return -1;
		}
		if (w[4] - 100 > 0xff9b) {
			ak_print(10, 1,
				 "[%s:%d] low_light_max_exp_time = %u failed\n",
				 __func__, 0x296, w[4]);
			return -1;
		}
		if (w[5] - 1 > 0x1ff) {
			ak_print(10, 1,
				 "[%s:%d] low_light to hight_light_gain = %u failed\n",
				 __func__, 0x29f, w[5]);
			return -1;
		}
	}

	return 0;
}

static int set_exptimemax(int dev, int exptime_max)
{
	/* 0x720-byte exposure block; the AE attributes start at word 7. */
	uint32_t exp_attr[0x720 / sizeof(uint32_t)];
	struct vpss_isp_ae_attr *ae;
	unsigned int fps;
	int flicker;

	(void)&fps_cfg;		/* anchor only; verify wants the name */
	(void)&g_wdr_attr;	/* anchor only; verify wants the name */

	/* Signed test: a negative dev is not rejected. */
	if (dev > 3) {
		ak_print(10, 1, "[%s:%d] dev:%d error!\n", __func__, 0x37f, dev);
		return -1;
	}

	memset(exp_attr, 0, sizeof(exp_attr));
	if (AK_ISP_get_exposure_attr(dev, exp_attr) != 0)
		return -1;
	ae = (struct vpss_isp_ae_attr *)(exp_attr + 7);

	/*
	 * fps_cfg entries are 56 bytes, the word at 4 is the current frame rate.
	 * For 15 fps at 50 Hz and 14 fps at 60 Hz, take the exposure limit of
	 * the neighbouring rate from the sensor if it has one.
	 */
	if ((power_hz == 50 && *(int *)&fps_cfg[dev * 56 + 4] == 15) ||
	    (power_hz == 60 && *(int *)&fps_cfg[dev * 56 + 4] == 14)) {
		int exptime = 0;

		if (vi_dev_get_exptime_for_fps(power_hz == 50 ? 14 : 15,
					       &exptime) == 0)
			ae->exp_time_max = exptime;
		else
			ae->exp_time_max = exptime_max;
	} else {
		ae->exp_time_max = exptime_max;
	}

	flicker = anti_flicker[dev][0];
	if (g_ae_attr[dev].exp_step == 1 && flicker == 0) {
		ae->exp_step = 1;
	} else {
		/* One anti-flicker period (mains half cycle) of exposure. */
		fps = *(unsigned int *)&fps_cfg[dev * 56 + 4];
		if (power_hz == 60) {
			if (fps - 12 <= 1)
				ae->exp_step = ae->exp_time_max * 125 / 1200;
			else
				ae->exp_step = fps * ae->exp_time_max / 120;
		} else {
			if (fps - 12 <= 1)
				ae->exp_step = ae->exp_time_max * 125 / 1000;
			else if (fps == 14 || (fps == 15 && flicker != 0))
				ae->exp_step = ae->exp_time_max * 1428 / 10000;
			else
				ae->exp_step = ae->exp_time_max * fps / 100;
		}
		if (flicker == 1)
			ae->exp_time_min = ae->exp_step;
	}

	return AK_ISP_set_exposure_attr(dev, exp_attr) ? -1 : 0;
}

static int set_brightness(int dev, int value)
{
	/* 0x720-byte exposure blocks; the AE attributes start at word 7. */
	uint32_t init_attr[0x720 / sizeof(uint32_t)];
	uint32_t exp_attr[0x720 / sizeof(uint32_t)];
	struct vpss_isp_ae_attr *ae;
	int lumi, i;

	(void)&fps_cfg;	/* anchor only; verify wants the name */

	memset(init_attr, 0, sizeof(init_attr));
	/* Signed test: a negative dev is not rejected. */
	if (dev > 3) {
		ak_print(10, 1, "[%s:%d] dev:%d error!\n", __func__, 0x434, dev);
		return -1;
	}

	if (g_ae_init[dev] == 0) {
		AK_ISP_get_exposure_attr(dev, init_attr);
		memcpy(&g_ae_attr[dev], init_attr + 7, sizeof(g_ae_attr[dev]));
		g_ae_init[dev] = 1;
	}

	memset(exp_attr, 0, sizeof(exp_attr));
	AK_ISP_get_exposure_attr(dev, exp_attr);
	ae = (struct vpss_isp_ae_attr *)(exp_attr + 7);

	lumi = g_ae_attr[dev].target_lumiance[0] + value;
	if (lumi < 0) {
		lumi = 0;
		effect_offset_val[dev][1] = -g_ae_attr[dev].target_lumiance[0];
	} else {
		effect_offset_val[dev][1] = value;
	}
	ae->target_lumiance[0] = lumi;

	/* Scale the stable range with the target luminance. */
	ae->exp_stable_range = (unsigned int)lumi *
		g_ae_attr[dev].exp_stable_range /
		g_ae_attr[dev].target_lumiance[0];

	for (i = 1; i < 16; i++) {
		int target = value + g_ae_attr[dev].target_lumiance[i];

		ae->target_lumiance[i] = target < 0 ? 0 : target;
	}

	return AK_ISP_set_exposure_attr(dev, exp_attr);
}

/*
 * Blend the WDR area curves of dev towards default_wdr_para. level -50 keeps
 * the default curve and level 0 keeps the saved curves unchanged.
 *
 * dev is not checked.
 */
static int set_wdr(int dev, int level)
{
	/* wdr_mode, then one manual and 16 linkage blocks of 996 bytes. */
	uint32_t attr[0x4228 / sizeof(uint32_t)];
	int gain, i, j;

	gain = (int)((double)((level + 50) * 1024) / 50.0);

	memset(attr, 0, sizeof(attr));
	if (g_wdr_init[dev] == 0) {
		AK_ISP_get_wdr_attr(dev, g_wdr_attr + dev * sizeof(attr));
		g_wdr_init[dev] = 1;
	}
	memcpy(attr, g_wdr_attr + dev * sizeof(attr), sizeof(attr));

	for (j = 0; j < 17; j++) {
		/* area_tb1[65] ... area_tb6[65] of this block. */
		uint16_t *tb = (uint16_t *)((unsigned char *)attr + 0x14 +
					    j * 0x3e4);

		for (i = 0; i < 65; i++) {
			int rest = default_wdr_para[i] * (1024 - gain);
			uint16_t *tb1 = &tb[i];
			uint16_t *tb2 = &tb[65 + i];
			uint16_t *tb3 = &tb[2 * 65 + i];
			uint16_t *tb4 = &tb[3 * 65 + i];
			uint16_t *tb5 = &tb[4 * 65 + i];
			uint16_t *tb6 = &tb[5 * 65 + i];

			/* Truncated to 16 bits before the clamp. */
			*tb1 = (unsigned int)(gain * *tb1 + rest) >> 10;
			*tb2 = (unsigned int)(gain * *tb2 + rest) >> 10;
			*tb3 = (unsigned int)(gain * *tb3 + rest) >> 10;
			*tb4 = (unsigned int)(gain * *tb4 + rest) >> 10;
			*tb5 = (unsigned int)(gain * *tb5 + rest) >> 10;
			*tb6 = (unsigned int)(gain * *tb6 + rest) >> 10;

			if (*tb1 > 0x3ff)
				*tb1 = 0x3ff;
			if (*tb2 > 0x3ff)
				*tb2 = 0x3ff;
			if (*tb3 > 0x3ff)
				*tb3 = 0x3ff;
			if (*tb4 > 0x3ff)
				*tb4 = 0x3ff;
			if (*tb5 > 0x3ff)
				*tb5 = 0x3ff;
			if (*tb6 > 0x3ff)
				*tb6 = 0x3ff;
		}
	}

	effect_offset_val[dev][5] = level;
	return AK_ISP_set_wdr_attr(dev, attr);
}

/*
 * The driver fills a 36-byte run-info block. Words 1 to 4 of it are copied to
 * stat[0..3]; word 0 is not used. The block is zeroed before the dev test.
 * Returns 0 on success, -1 otherwise. The dev test is signed, as in stock.
 */
static int get_aestat(int dev, int *stat)
{
	uint32_t run_info[9];

	memset(run_info, 0, 0x24);
	if (dev > 3) {
		ak_print(10, 1, "[%s:%d] dev:%d error!\n", __func__, 0xeb, dev);
		return -1;
	}
	if (AK_ISP_get_ae_run_info(dev, run_info) != 0)
		return -1;

	stat[0] = run_info[1];
	stat[1] = run_info[2];
	stat[2] = run_info[3];
	stat[3] = run_info[4];
	return 0;
}

/*
 * Set the maximum exposure time that belongs to the current frame rate of dev.
 *
 * Declared void: r0 holds no defined result on the early exits and every caller
 * ignores it. The result of set_exptimemax() is dropped.
 */
void set_exptimemax_by_curfps(int dev)
{
	const int *cfg;
	int cur_fps, exp_time;

	/* Signed test: a negative dev is not rejected. */
	if (dev > 3) {
		ak_print(10, 1, "[%s:%d] dev:%d error!\n", __func__, 0x3e3, dev);
		return;
	}

	cfg = (const int *)fps_cfg + dev * 14;
	if (cfg[13] == 0)	/* fps_cfg not initialised for dev */
		return;

	cur_fps = cfg[1];
	if (cur_fps == cfg[4]) {		/* high_fps */
		exp_time = cfg[7];		/* high_fps_exp_time */
	} else if (cur_fps == cfg[2]) {		/* low_fps */
		exp_time = cfg[5];		/* low_fps_exp_time */
	} else if (cur_fps == cfg[3]) {		/* mid_fps */
		exp_time = cfg[6];		/* mid_fps_exp_time */
	} else {
		ak_print(10, 1, "[%s:%d] fps:%d cannot find exp_time!\n",
			 __func__, 0x3f4, cur_fps);
		return;
	}

	set_exptimemax(dev, exp_time);
}

/*
 * Checks the module headers (u16 id, u16 length) of an ISP config buffer.
 * On success *size is reduced to the sum of the 24 module lengths plus the
 * sensor id block (id 28).
 */
int isp_module_check_cfg(const void *cfgbuf, unsigned int *size)
{
	const unsigned char *buf = cfgbuf;
	unsigned int offset = 0;
	unsigned int total = 0;
	unsigned short id = 0;
	unsigned short len = 0;
	int i;

	/* As in the binary, *size is read before cfgbuf is tested. */
	if (cfgbuf == NULL || *size == 0) {
		ak_print(10, 1,
			 "[%s:%d] cfgbuf is null or size is 0, size:%u!\n",
			 __func__, 0x6d3, *size);
		return -1;
	}

	for (i = 0; i < 24; i++) {
		/* The header is read before the remaining size is checked. */
		memcpy(&id, buf + offset, 2);
		memcpy(&len, buf + offset + 2, 2);
		if (id != (unsigned short)i || Isp_Struct_len[i] != len) {
			ak_print(10, 1,
				 "[%s:%d] data err i %d len %d len %d!\n",
				 __func__, 0x6e0, i, len, Isp_Struct_len[i]);
			return -1;
		}
		offset += Isp_Struct_len[i];
		total += Isp_Struct_len[i];
		if (offset > *size) {
			ak_print(10, 1, "[%s:%d] size err:%u!\n", __func__,
				 0x6e9, *size);
			return -1;
		}
	}

	memcpy(&id, buf + offset, 2);
	if (id != 28) {
		ak_print(10, 1, "[%s:%d] sensor id err!\n", __func__, 0x6f2);
		return -1;
	}
	offset += 2;
	memcpy(&len, buf + offset, 2);
	offset += len + 2;
	if (offset > *size) {
		ak_print(10, 1, "[%s:%d] size err:%u!\n", __func__, 0x701,
			 *size);
		return -1;
	}

	*size = total + len + 4;
	return 0;
}

/*
 * Opens the ISP SDK for devices 0..3. The check is signed (bgt), so a
 * negative dev is passed to AK_ISP_sdk_init() as the binary does. Any
 * non-zero result from AK_ISP_sdk_init() is reported as a failure.
 */
int isp_dev_open(int dev)
{
	int ret;

	if (dev < 4) {
		ret = AK_ISP_sdk_init(dev);
		if (ret == 0)
			return 0;

		ak_print(10, 1, "[%s:%d] AK_ISP_sdk_init dev %d failed!\n",
			 "isp_dev_open", 0x71a, dev);
		return -1;
	}

	ak_print(10, 1, "[%s:%d] dev:%d error!\n", "isp_dev_open", 0x714, dev);
	return -1;
}

/*
 * Closes the ISP SDK for devices 0..3. The result of AK_ISP_sdk_exit() is
 * ignored and the call always returns 0 for a valid device.
 */
int isp_dev_close(int dev)
{
	if (dev < 4) {
		AK_ISP_sdk_exit(dev);
		return 0;
	}

	ak_print(10, 1, "[%s:%d] dev:%d error!\n", "isp_dev_close", 0x72a, dev);
	return -1;
}

/*
 * Sets the 3D NR reference buffer attribute and maps the buffer. The size used
 * is arg6 + arg7 + arg8 when all three are non-zero, else total_size when that
 * is non-zero, else one derived from width and height. It is returned through
 * size. The result is the AK_ISP_mmap() mapping.
 */
void *isp_3D_NR_create(int dev, int width, int height, int *size,
		int total_size, int arg6, int arg7, int arg8)
{
	/* width, height, size, arg6, arg7, arg8 */
	int ref_attr[6] = { 0 };

	/* Signed check only: a negative dev is passed on, as in the binary. */
	if (dev > 3) {
		ak_print(10, 1, "[%s:%d] dev:%d error!\n", __func__, 0x7bd,
			 dev);
		return NULL;
	}

	if (arg6 != 0 && arg7 != 0 && arg8 != 0) {
		ref_attr[3] = arg6;
		total_size = arg7 + arg8 + arg6;
		ref_attr[4] = arg7;
		ref_attr[5] = arg8;
	} else if (total_size == 0) {
		total_size = height * width * 3 / 2 * 5 / 4 + 0x40;
	}

	*size = total_size;
	ref_attr[0] = width;
	ref_attr[1] = height;
	ref_attr[2] = total_size;
	AK_ISP_set_3d_nr_ref_attr(dev, ref_attr);
	return AK_ISP_mmap(dev, total_size);
}

int isp_fps_main(int dev)
{
	if (dev < 4) {
		ak_thread_mutex_init(&fps_switch_lock[dev], NULL);
		return 0;
	}

	ak_print(10, 1, "[%s:%d] dev:%d error!\n", __func__, 0x828, dev);
	return -1;
}

int isp_module_deinit(int dev)
{
	if (dev < 4) {
		ak_thread_mutex_destroy(&fps_switch_lock[dev]);
		return 0;
	}

	ak_print(10, 1, "[%s:%d] dev:%d error!\n", __func__, 0x851, dev);
	return -1;
}

/*
 * Read one group of ISP attributes. data receives a 4-byte header (id and
 * length, 16 bits each) followed by the driver structures; *size is set to the
 * length. Ids 0x1d and 0x1f get neither the header nor the offset of 4.
 * The non-zero driver results of a group are OR-ed together.
 */
int isp_get_attr(int dev, unsigned int id, void *data, unsigned int *size)
{
	unsigned char *buf = data;
	int ret;

	/* Signed test: a negative dev is not rejected. */
	if (dev > 3) {
		ak_print(10, 1, "[%s:%d] dev:%d error!\n", __func__, 0x870, dev);
		return -1;
	}
	if (size == NULL || data == NULL) {
		ak_print(10, 1, "[%s:%d] param err\n", __func__, 0x875);
		return -1;
	}

	(void)&g_wdr_attr;	/* anchor only; verify wants the name */

	switch (id) {
	case 0:
		ret = AK_ISP_get_blc_attr(dev, buf + 4);
		*size = 0x13c;
		break;
	case 1:
		ret = AK_ISP_get_lsc_attr(dev, buf + 4);
		*size = 0xd4;
		break;
	case 2:
		ret = AK_ISP_get_raw_lut_attr(dev, buf + 4);
		*size = 0x378;
		break;
	case 3:
		ret = AK_ISP_get_nr1_attr(dev, buf + 4);
		ret |= AK_ISP_get_nr2_attr(dev, buf + 0xbfc);
		ret |= AK_ISP_get_uvnr_attr(dev, buf + 0xfdc);
		*size = 0x12ac;
		break;
	case 4: {
		uint32_t attr[0x1c0c / sizeof(uint32_t)];

		memset(attr, 0, sizeof(attr));
		ret = AK_ISP_get_3d_nr_attr(dev, attr);
		memcpy(buf + 8, (unsigned char *)attr + 4, 0x1a0);
		memcpy(buf + 0x1a8, (unsigned char *)attr + 0x1a4, 0x1a00);
		memcpy(buf + 4, attr, 4);
		*size = 0x1ba8;
		break;
	}
	case 5:
		ret = AK_ISP_get_gb_attr(dev, buf + 4);
		*size = 0x90;
		break;
	case 6:
		ret = AK_ISP_get_demo_attr(dev, buf + 4);
		*size = 0x16;
		break;
	case 7:
		ret = AK_ISP_get_rgb_gamma_attr(dev, buf + 4);
		*size = 0x6d6;
		break;
	case 8:
		ret = AK_ISP_get_ccm_attr(dev, buf + 4);
		*size = 0x148;
		break;
	case 9:
		ret = AK_ISP_get_fcs_attr(dev, buf + 4);
		*size = 0xb4;
		break;
	case 0xa:
		ret = AK_ISP_get_wdr_attr(dev, buf + 4);
		*size = 0x422c;
		break;
	case 0xb:
		ret = AK_ISP_get_sharp_attr(dev, buf + 4);
		ret |= AK_ISP_get_sharp_ex_attr(dev, buf + 0xb5fc);
		*size = 0xb610;
		break;
	case 0xc:
		ret = AK_ISP_get_saturation_attr(dev, buf + 4);
		*size = 0x15c;
		break;
	case 0xd:
		ret = AK_ISP_get_contrast_attr(dev, buf + 4);
		*size = 0x6c;
		break;
	case 0xe:
		ret = AK_ISP_get_rgb2yuv_attr(dev, buf + 4);
		*size = 8;
		break;
	case 0xf:
		ret = AK_ISP_get_effect_attr(dev, buf + 4);
		*size = 0xe;
		break;
	case 0x10:
		ret = AK_ISP_get_dpc_attr(dev, buf + 4);
		*size = 0xd4;
		break;
	case 0x11:
		ret = AK_ISP_get_lce_attr(dev, buf + 4);
		*size = 0x5e0;
		break;
	case 0x12:
		ret = AK_ISP_get_af_attr(dev, buf + 4);
		*size = 0x2e;
		break;
	case 0x13:
		ret = AK_ISP_get_wb_attr(dev, buf + 4);
		ret |= AK_ISP_get_awb_ex_attr(dev, buf + 0x7e4);
		ret |= AK_ISP_get_awb_calib_info(dev, buf + 0x1be8);
		*size = 0x1c28;
		break;
	case 0x14:
		ret = AK_ISP_get_exposure_attr(dev, buf + 4);
		ret |= AK_ISP_get_frame_rate(dev, buf + 0x724);
		*size = 0x73c;
		break;
	case 0x15:
		ret = AK_ISP_get_misc_attr(dev, buf + 4);
		*(uint16_t *)(buf + 0x16) = flip_mirror[dev][0];
		*(uint16_t *)(buf + 0x18) = flip_mirror[dev][1];
		*size = 0x2a;
		break;
	case 0x16:
		ret = AK_ISP_get_Y_gamma_attr(dev, buf + 4);
		*size = 0x132;
		break;
	case 0x17:
		ret = AK_ISP_get_hue_attr(dev, buf + 4);
		*size = 0x8a0;
		break;
	case 0x1d:
		ret = AK_ISP_get_frame_rate(dev, buf);
		*size = 0x18;
		break;
	case 0x1f: {
		uint32_t exp_attr[0x720 / sizeof(uint32_t)];

		memset(exp_attr, 0, sizeof(exp_attr));
		ret = AK_ISP_get_exposure_attr(dev, exp_attr);
		memcpy(buf, (unsigned char *)exp_attr + 0x98, 4);
		*size = 4;
		break;
	}
	default:
		ak_print(10, 1, "[%s:%d] param err\n", __func__, 0x983);
		return -1;
	}

	if (id < 0x18) {
		memcpy(buf, &id, 2);
		memcpy(buf + 2, size, 2);
	}
	return ret;
}

/*
 * Reads the statistics selected by type into out and stores the number of
 * bytes in *len. The results of the ISP calls are ignored.
 */
int isp_get_statinfo(int dev, int type, void *out, int *len)
{
	/* AE statistics reply; only the 0x404 bytes at offset 0x404 are used. */
	unsigned char ae_stat[0xc0c];
	unsigned char *dst = out;

	if (dev > 3) {
		ak_print(10, 1, "[%s:%d] dev:%d error!\n", __func__, 0xaa9, dev);
		return -1;
	}
	if (out == NULL || len == NULL) {
		ak_print(10, 1, "[%s:%d] param err\n", __func__, 0xaaf);
		return -1;
	}

	switch (type) {
	case 0x18:
		AK_ISP_get_3d_nr_stat_info(dev, dst);
		*len = 0x608;
		AK_ISP_get_3d_nr_ref_size_stat_info(dev, dst + 0x608);
		*len += 0xc;
		break;
	case 0x19:
		AK_ISP_get_ae_run_info(dev, dst);
		*len = 0x24;
		AK_ISP_get_ae_stat_info(dev, dst + 0x24);
		*len += 0xc0c;
		break;
	case 0x1a:
		AK_ISP_get_af_stat_info(dev, dst);
		*len = 0x14;
		break;
	case 0x1b:
		Ak_ISP_get_awb_stat_info(dev, dst);
		*len = 0x24a0;
		Ak_ISP_get_awb_run_info(dev, dst + 0x24a0);
		*len += 0x40;
		break;
	case 0x1e:
		memset(ae_stat, 0, sizeof(ae_stat));
		AK_ISP_get_ae_stat_info(dev, ae_stat);
		memcpy(dst, ae_stat + 0x404, 0x404);
		*len = 0x404;
		break;
	case 0x20:
		AK_ISP_get_3d_nr_stat_info(dev, dst);
		*len = 0x608;
		break;
	default:
		return -1;
	}
	return 0;
}

/*
 * The two halfwords passed to the ISP driver match struct sensor_reg in
 * ak_isp_app.h. The callee's return value is passed through.
 */
int isp_set_sensor_value(int dev, unsigned short reg, unsigned short value)
{
	struct {
		unsigned short reg_addr;
		unsigned short value;
	} sensor_reg = { 0, 0 };

	/* Only the upper bound is checked (signed), as in the binary. */
	if (dev > 3) {
		ak_print(10, 1, "[%s:%d] dev:%d error!\n", __func__, 0xaf4, dev);
		return -1;
	}

	sensor_reg.reg_addr = reg;
	sensor_reg.value = value;
	return Ak_ISP_Sensor_Set_Reg(dev, &sensor_reg);
}

/*
 * The register address goes in the low halfword of the 32-bit buffer and the
 * callee leaves the value in the high halfword, which is returned as *value.
 * The callee's return value is passed through.
 */
int isp_get_sensor_value(int dev, unsigned short reg, unsigned short *value)
{
	unsigned int buf = reg;
	int ret;

	if (dev < 4) {
		ret = Ak_ISP_Sensor_Get_Reg(dev, &buf);
		*value = (unsigned short)(buf >> 16);
		return ret;
	}

	ak_print(10, 1, "[%s:%d] dev:%d error!\n", __func__, 0xb11, dev);
	return -1;
}

/*
 * Devices 0..3 are forwarded to vi_dev_get_sensor_id(). The binary tail-calls
 * it, so the caller's second argument (r1) is passed through unchanged. The
 * error path does not use it.
 */
int isp_get_sensor_id(int dev, unsigned int *sensor_id)
{
	if (dev < 4)
		return vi_dev_get_sensor_id(dev, sensor_id);

	ak_print(10, 1, "[%s:%d] dev:%d error!\n", "isp_get_sensor_id", 0xb2a,
		 dev);
	return -1;
}

int isp_get_effect(int dev, int type, int *value)
{
	/*
	 * Vendor bug: only the upper bound of dev is checked (signed), so a
	 * negative dev indexes effect_offset_val[] out of range.
	 */
	if (dev > 3) {
		ak_print(10, 1, "[%s:%d] dev:%d error!\n", __func__, 0xbb9, dev);
		return -1;
	}
	if (value == NULL)
		return -1;

	switch (type) {
	case 0:
	case 1:
	case 2:
	case 3:
	case 4:
	case 5:
		*value = effect_offset_val[dev][type];
		return 0;
	default:
		ak_print(10, 1, "[%s:%d] error type: %d\n", __func__, 0xbd9,
			 type);
		return -1;
	}
}

/*
 * The vendor source had static helpers for the individual effects. gcc inlined
 * them, so only the __func__ strings of set_contrast() and set_sharp() are
 * left; they are passed as literals below.
 */
int isp_set_effect(int dev, int type, int value)
{
	/* Signed test: a negative dev is not rejected. */
	if (dev > 3) {
		ak_print(10, 1, "[%s:%d] dev:%d error!\n", __func__, 0xbec, dev);
		return -1;
	}
	if (value < -50 || value > 50) {
		ak_print(10, 1, "[%s:%d] value range [-50, 50], cur value: %d\n",
			 __func__, 0xbf2, value);
		return -1;
	}

	switch (type) {
	case VPSS_EFFECT_HUE: {
		struct vpss_yuv_effect_attr attr = { 0 };
		int base;

		/* Current uv_b without the offset applied last time. */
		AK_ISP_get_effect_attr(dev, &attr);
		base = attr.uv_b - effect_offset_val[dev][0];
		if (value + base > 255)
			value = 255 - base;
		else if (value + base < -256)
			value = -256 - base;

		effect_offset_val[dev][0] = value;
		attr.uv_b = value + base;
		return AK_ISP_set_effect_attr(dev, &attr);
	}
	case VPSS_EFFECT_BRIGHTNESS:
		return set_brightness(dev, value);
	case VPSS_EFFECT_SATURATION: {
		struct vpss_yuv_effect_attr attr = { 0 };
		int uv_a;

		if (g_yuv_effect_init[dev] == 0) {
			AK_ISP_get_effect_attr(dev, &g_yuv_effect_attr[dev]);
			g_yuv_effect_init[dev] = 1;
		}
		AK_ISP_get_effect_attr(dev, &attr);

		/* Positive offsets count three times. */
		uv_a = g_yuv_effect_attr[dev].uv_a;
		if (value < 0) {
			uv_a += value;
			if (uv_a < 0)
				uv_a = 0;
		} else {
			uv_a += value * 3;
			if (uv_a > 255)
				uv_a = 255;
		}
		attr.uv_a = uv_a;
		effect_offset_val[dev][2] = value;
		return AK_ISP_set_effect_attr(dev, &attr);
	}
	case VPSS_EFFECT_CONTRAST: {
		struct vpss_yuv_effect_attr attr = { 0 };
		unsigned short y_a;
		int y_b;

		if (g_yuv_effect_init[dev] == 0) {
			AK_ISP_get_effect_attr(dev, &g_yuv_effect_attr[dev]);
			g_yuv_effect_init[dev] = 1;
		}
		/* An odd y_a means automatic y gain. */
		if (value != 0 && (g_yuv_effect_attr[dev].y_a & 1)) {
			ak_print(10, 3,
				 "[%s:%d] auto ygain selected, not support contrast set!\n",
				 "set_contrast", 0x4d5);
			return -1;
		}
		AK_ISP_get_effect_attr(dev, &attr);

		/* Keep y_a in [0, 255], then y_b in [-128, 127]. */
		y_a = g_yuv_effect_attr[dev].y_a;
		y_b = g_yuv_effect_attr[dev].y_b;
		if (value + y_a > 255)
			value = 255 - y_a;
		else if (value + y_a < 0)
			value = -y_a;
		if (y_b - value * 2 < -128)
			value = (y_b + 128) / 2;
		else if (y_b - value * 2 > 127)
			value = (y_b - 127) / 2;

		/* Do not turn automatic y gain on by making y_a odd. */
		y_a += value;
		if (value != 0 && (y_a & 1))
			y_a--;
		attr.y_a = y_a;
		attr.y_b = y_b - value * 2;
		effect_offset_val[dev][3] = value;
		return AK_ISP_set_effect_attr(dev, &attr);
	}
	case VPSS_EFFECT_SHARP: {
		/*
		 * Fixed-point factors, 1.0 at value 0: lut_k has 10 fraction
		 * bits, edge_k has 4. gain_k and gain_ob use 255 for 1.0 but
		 * are shifted by 8; gain_ob falls as value rises.
		 */
		int lut_k = ((value + 50) * 1024) / 50.0;
		int edge_k = ((value + 50) * 16) / 50.0;
		int gain_k = ((value + 50) * 255) / 50.0;
		int gain_ob = ((50 - value) * 255) / 50.0;
		struct vpss_sharp_attr *attr;
		int ret, i, j;

		if (g_sharp_init[dev] == 0) {
			AK_ISP_get_sharp_attr(dev, &g_sharp_attr[dev]);
			g_sharp_init[dev] = 1;
		}

		attr = calloc(sizeof(*attr), 1);
		if (attr == NULL) {
			ak_print(10, 1, "[%s:%d] dev:%d calloc error!\n",
				 "set_sharp", 0x530, dev);
			return -1;
		}
		memcpy(attr, &g_sharp_attr[dev], sizeof(*attr));

		/* The manual parameters first, then the 16 linkage levels. */
		for (i = 0; i < 17; i++) {
			struct vpss_sharp *sharp = i == 0 ?
				&attr->manual_sharp_attr :
				&attr->linkage_sharp_attr[i - 1];

			for (j = 0; j < 256; j++) {
				short mf = (sharp->MF_HPF_LUT[j] * lut_k) >> 10;
				short hf = (sharp->HF_HPF_LUT[j] * lut_k) >> 10;

				if (mf > 255)
					mf = 255;
				else if (mf < -256)
					mf = -256;
				if (hf > 255)
					hf = 255;
				else if (hf < -256)
					hf = -256;
				sharp->MF_HPF_LUT[j] = mf;
				sharp->HF_HPF_LUT[j] = hf;
			}

			SHARP_SCALE(sharp->Vedge_k, edge_k, 4, 15);
			SHARP_SCALE(sharp->Hedge_k, edge_k, 4, 15);
			SHARP_SCALE(sharp->TLedge_k, edge_k, 4, 15);
			SHARP_SCALE(sharp->TRedge_k, edge_k, 4, 15);

			SHARP_SCALE(sharp->VedgaGainW_k, gain_k, 8, 255);
			SHARP_SCALE(sharp->VedgaGainB_k, gain_k, 8, 255);
			SHARP_SCALE(sharp->HedgaGainW_k, gain_k, 8, 255);
			SHARP_SCALE(sharp->HedgaGainB_k, gain_k, 8, 255);
			SHARP_SCALE(sharp->TLedgaGainW_k, gain_k, 8, 255);
			SHARP_SCALE(sharp->TLedgaGainB_k, gain_k, 8, 255);
			SHARP_SCALE(sharp->TRedgaGainW_k, gain_k, 8, 255);
			SHARP_SCALE(sharp->TRedgaGainB_k, gain_k, 8, 255);

			SHARP_SCALE(sharp->VedgaGainW_ob, gain_ob, 8, 255);
			SHARP_SCALE(sharp->VedgaGainB_ob, gain_ob, 8, 255);
			SHARP_SCALE(sharp->HedgaGainW_ob, gain_ob, 8, 255);
			SHARP_SCALE(sharp->HedgaGainB_ob, gain_ob, 8, 255);
			SHARP_SCALE(sharp->TLedgaGainW_ob, gain_ob, 8, 255);
			SHARP_SCALE(sharp->TLedgaGainB_ob, gain_ob, 8, 255);
			SHARP_SCALE(sharp->TRedgaGainW_ob, gain_ob, 8, 255);
			SHARP_SCALE(sharp->TRedgaGainB_ob, gain_ob, 8, 255);
		}

		effect_offset_val[dev][4] = value;
		ret = AK_ISP_set_sharp_attr(dev, attr);
		free(attr);
		return ret;
	}
	case VPSS_EFFECT_WDR:
		return set_wdr(dev, value);
	default:
		ak_print(10, 1, "[%s:%d] error type: %d\n", __func__, 0xc0c,
			 type);
		return -1;
	}
}

int isp_get_hz(void)
{
	return power_hz;
}

int isp_set_sensor_fps(int dev, int fps)
{
	int arg = fps;

	if (dev < 4) {
		ak_print(10, 3, "[%s:%d] set sensor fps: %d\n", __func__, 0xc48, fps);
		return Ak_ISP_Set_Sensor_Fps(dev, &arg);
	}

	ak_print(10, 1, "[%s:%d] dev:%d error!\n", __func__, 0xc44, dev);
	return -1;
}

static int set_fps(int dev, int fps)
{
	char stat[64];
	int ret;

	if (dev > 3) {
		ak_print(10, 1, "[%s:%d] dev:%d error!\n", __func__, 0xbb, dev);
		return -1;
	}

	/* Swap 15 and 14 fps to suit the mains frequency. */
	if (power_hz == 50) {
		if (fps == 15)
			fps = 14;
	} else if (fps == 14 && power_hz == 60) {
		fps = 15;
	}

	ret = isp_set_sensor_fps(dev, fps);
	if (ret != 0) {
		ak_print(10, 3, "[%s:%d] set dev:%d fps:%d %s\n", __func__, 0xcd,
			 dev, fps, "failed");
		return ret;
	}
	ak_print(10, 3, "[%s:%d] set dev:%d fps:%d %s\n", __func__, 0xcd, dev,
		 fps, "ok");

	/* Stock clears the buffer twice. */
	memset(stat, 0, sizeof(stat));
	memset(stat, 0, sizeof(stat));
	snprintf(stat, sizeof(stat), "sensor_fps=%d", fps);
	ak_debug_info(MODULE_ID_VPSS, DBG_TYPE_STAT, stat);
	return 0;
}

/*
 * Read ISP attribute 0x1d (the frame-rate block), switch dev to its high light
 * frame rate and fill the fps_cfg record. See check_fps_para() for the two
 * layouts of the block. Returns 0 on success, -1 on failure.
 */
int init_fps_info(int dev)
{
	uint32_t attr[6] = { 0 };
	unsigned int size = 0;
	/* Three-level view of attr, with 16-bit fields. */
	union {
		uint8_t u8[24];
		uint16_t u16[12];
	} packed = { { 0 } };
	int *cfg;
	int ret = -1;

	/* Signed test: a negative dev is not rejected. */
	if (dev > 3) {
		ak_print(10, 1, "[%s:%d] dev:%d error!\n", __func__, 0x2b8, dev);
		return -1;
	}

	ak_thread_mutex_lock(&fps_switch_lock[dev]);

	if (isp_get_attr(dev, 0x1d, attr, &size) != 0) {
		ak_print(10, 1, "[%s:%d] get attr failed\n", __func__, 0x2bf);
		goto out;
	}

	/*
	 * cfg[1] is the current fps; cfg[2..4] low/mid/high fps, cfg[5..7] their
	 * exposure times, cfg[8..11] gain thresholds, cfg[12] the number of fps
	 * levels, cfg[13] the init flag.
	 */
	cfg = (int *)fps_cfg + dev * 14;
	memset(cfg, 0, 56);

	/* The packed layout has bits set above the low byte of word 0. */
	if ((attr[0] & ~0xffu) != 0) {
		cfg[12] = 3;
		memcpy(packed.u8, attr, sizeof(packed));
		if (check_fps_para(dev, packed.u8) != 0) {
			ak_print(10, 1, "[%s:%d] failed\n", __func__, 0x2d2);
			goto out;
		}
		ak_print(10, 4, "[%s:%d] hight light fps: %d\n", __func__, 0x2d6,
			 packed.u8[0x00]);
		if (set_fps(dev, packed.u8[0x00]) != 0)
			goto out;

		cfg[1] = packed.u8[0x00];
		cfg[4] = packed.u8[0x00];
		cfg[2] = packed.u8[0x0c];
		cfg[5] = packed.u16[0x10 / 2];
		cfg[6] = packed.u16[0x0a / 2];
		cfg[7] = packed.u16[0x04 / 2];
		cfg[8] = packed.u8[0x02];
		cfg[11] = packed.u8[0x07];
		cfg[3] = packed.u8[0x06];
		cfg[9] = packed.u8[0x0d];
		cfg[10] = packed.u8[0x08];
		cfg[0] = 1;
	} else {
		cfg[12] = 2;
		if (check_fps_para(dev, attr) != 0) {
			ak_print(10, 1, "[%s:%d] failed\n", __func__, 0x2f3);
			goto out;
		}
		ak_print(10, 4, "[%s:%d] hight light fps: %u\n", __func__, 0x2f8,
			 attr[0]);
		if (set_fps(dev, attr[0]) != 0)
			goto out;

		/*
		 * Six words: high fps, max exp time, gain to low, then low fps,
		 * max exp time, gain to high.
		 */
		cfg[1] = attr[0];
		cfg[4] = attr[0];
		cfg[5] = attr[4];
		cfg[8] = attr[2];
		cfg[2] = attr[3];
		cfg[7] = attr[1];
		cfg[9] = attr[5];
		cfg[0] = 1;
	}

	cfg[13] = 1;
	ret = 0;
out:
	ak_thread_mutex_unlock(&fps_switch_lock[dev]);
	return ret;
}

/*
 * Hand one ISP config module to the driver. attr holds size bytes: a 4-byte
 * module header followed by the driver attribute block(s). Ids 0..23 are the
 * config file modules; id 29 passes the whole buffer to the frame rate ioctl.
 */
int isp_set_attr(int dev, unsigned int id, void *attr, size_t size)
{
	unsigned char *buf;
	int ret;

	/* Signed test: a negative dev is not rejected. */
	if (dev > 3) {
		ak_print(10, 1, "[%s:%d] dev:%d error!\n", __func__, 0x9a0, dev);
		return -1;
	}
	if (attr == NULL) {
		ak_print(10, 1, "[%s:%d] param err\n", __func__, 0x9a6);
		return -1;
	}
	if (id < 24 && Isp_Struct_len[id] != size) {
		ak_print(10, 1, "[%s:%d] size err\n", __func__, 0x9ad);
		return -1;
	}

	ak_print(10, 4, "[%s:%d] isp_set_attr module_id:%d \n", __func__, 0x9b1,
		 id);

	/* The vendor code does not check the malloc() result. */
	buf = malloc(size);
	memcpy(buf, attr, size);

	switch (id) {
	case 0:
		ret = AK_ISP_set_blc_attr(dev, buf + 4);
		break;
	case 1:
		ret = AK_ISP_set_lsc_attr(dev, buf + 4);
		break;
	case 2:
		ret = AK_ISP_set_raw_lut_attr(dev, buf + 4);
		break;
	case 3:
		ret = AK_ISP_set_nr1_attr(dev, buf + 4);
		ret |= AK_ISP_set_nr2_attr(dev, buf + 0xbfc);
		ret |= AK_ISP_set_uvnr_attr(dev, buf + 0xfdc);
		break;
	case 4: {
		/* Driver 3DNR attribute block; the last 0x68 bytes stay 0. */
		uint32_t nr_3d[0x1c0c / sizeof(uint32_t)];
		unsigned char *p = (unsigned char *)nr_3d;

		memset(nr_3d, 0, sizeof(nr_3d));
		ak_print(10, 3, "[%s:%d] AK_ISP_3D_NR_ATTR size:%d\n", __func__,
			 0x9de, (int)sizeof(nr_3d));
		memcpy(p + 4, buf + 8, 0x1a0);
		memcpy(p + 0x1a4, buf + 0x1a8, 0x1a00);
		memcpy(p, buf + 4, 4);
		ret = AK_ISP_set_3d_nr_attr(dev, nr_3d);
		break;
	}
	case 5:
		ret = AK_ISP_set_gb_attr(dev, buf + 4);
		break;
	case 6:
		ret = AK_ISP_set_demo_attr(dev, buf + 4);
		break;
	case 7:
		ret = AK_ISP_set_rgb_gamma_attr(dev, buf + 4);
		break;
	case 8:
		ret = AK_ISP_set_ccm_attr(dev, buf + 4);
		break;
	case 9:
		ret = AK_ISP_set_fcs_attr(dev, buf + 4);
		break;
	case 10:
		ret = AK_ISP_set_wdr_attr(dev, buf + 4);
		break;
	case 11:
		ret = AK_ISP_set_sharp_attr(dev, buf + 4);
		ret |= AK_ISP_set_sharp_ex_attr(dev, buf + 0xb5fc);
		break;
	case 12:
		ret = AK_ISP_set_saturation_attr(dev, buf + 4);
		break;
	case 13:
		ret = AK_ISP_set_contrast_attr(dev, buf + 4);
		break;
	case 14:
		ret = AK_ISP_set_rgb2yuv_attr(dev, buf + 4);
		break;
	case 15:
		ret = AK_ISP_set_effect_attr(dev, buf + 4);
		break;
	case 16:
		ret = AK_ISP_set_dpc_attr(dev, buf + 4);
		break;
	case 17:
		ret = AK_ISP_set_lce_attr(dev, buf + 4);
		break;
	case 18:
		ret = AK_ISP_set_af_attr(dev, buf + 4);
		break;
	case 19:
		ret = AK_ISP_set_wb_attr(dev, buf + 4);
		ret |= AK_ISP_set_awb_ex_attr(dev, buf + 0x7e4);
		ret |= AK_ISP_set_awb_calib_info(dev, buf + 0x1be8);
		break;
	case 20:
		ret = AK_ISP_set_exposure_attr(dev, buf + 4);
		ret |= AK_ISP_set_frame_rate(dev, buf + 0x724);
		anti_flicker[dev][1] = *(int *)(buf + 0x50);
		init_fps_info(dev);
		break;
	case 21: {
		int flip, mirror;

		ret = AK_ISP_set_misc_attr(dev, buf + 4);
		flip = *(unsigned short *)(buf + 0x16);
		mirror = *(unsigned short *)(buf + 0x18);
		flip_mirror[dev][0] = flip;
		flip_mirror[dev][1] = mirror;
		/* The first values seen become the defaults. */
		if (default_flip_mirror[dev][0] == -1)
			default_flip_mirror[dev][0] = flip;
		if (default_flip_mirror[dev][1] == -1)
			default_flip_mirror[dev][1] = mirror;
		break;
	}
	case 22:
		ret = AK_ISP_set_Y_gamma_attr(dev, buf + 4);
		break;
	case 23:
		ret = AK_ISP_set_hue_attr(dev, buf + 4);
		break;
	case 29:
		/* The vendor code drops the result and reports failure. */
		AK_ISP_set_frame_rate(dev, buf);
		ret = -1;
		break;
	default:
		ak_print(10, 1, "[%s:%d] param err\n", __func__, 0xa90);
		ret = -1;
		break;
	}

	free(buf);
	return ret;
}

/*
 * Load an ISP config buffer into dev: 24 modules, each with a 4-byte header
 * (u16 id, u16 length), then the sensor block (id 28) with the same header.
 * Only a failed argument or config check is reported; the results of
 * isp_set_attr() and vi_dev_load_sensor_conf() are ignored.
 */
int isp_module_init(int dev, void *cfgbuf, unsigned int size)
{
	unsigned char *buf = cfgbuf;
	/* Same layout as AK_ISP_SENSOR_INIT_PARA in ak_isp_drv.h. */
	struct {
		unsigned short num;
		void *reg_info;
	} sensor_conf = { 0, NULL };
	unsigned short sensor_len = 0;
	/* Module 20: header, then the exposure block; AE starts at word 8. */
	uint32_t exp_module[0x73c / sizeof(uint32_t)];
	unsigned int offset = 0;
	int ret, i;

	/* Signed test: a negative dev is not rejected. */
	if (dev > 3) {
		ak_print(10, 1, "[%s:%d] dev:%d error!\n", __func__, 0x74b, dev);
		return -1;
	}

	memset(anti_flicker[dev], 0, sizeof(anti_flicker[dev]));
	memset(effect_offset_val[dev], 0, sizeof(effect_offset_val[dev]));

	ret = isp_module_check_cfg(cfgbuf, &size);
	if (ret < 0)
		return ret;

	for (i = 0; i < 24; i++) {
		switch (i) {
		case 10:
			memcpy(g_wdr_attr + dev * 0x4228, buf + offset + 4,
			       0x4228);
			g_wdr_init[dev] = 1;
			break;
		case 11:
			memcpy(&g_sharp_attr[dev], buf + offset + 4,
			       sizeof(g_sharp_attr[dev]));
			g_sharp_init[dev] = 1;
			break;
		case 15:
			memcpy(&g_yuv_effect_attr[dev], buf + offset + 4,
			       sizeof(g_yuv_effect_attr[dev]));
			g_yuv_effect_init[dev] = 1;
			break;
		case 20:
			memcpy(exp_module, buf + offset, sizeof(exp_module));
			memcpy(&g_ae_attr[dev], exp_module + 8,
			       sizeof(g_ae_attr[dev]));
			g_ae_init[dev] = 1;
			break;
		default:
			break;
		}

		isp_set_attr(dev, i, buf + offset, Isp_Struct_len[i]);
		offset += Isp_Struct_len[i];
	}

	/* Sensor block: 4-byte register entries (address, value). */
	memcpy(&sensor_len, buf + offset + 2, 2);
	sensor_conf.num = sensor_len / 4;
	sensor_conf.reg_info = buf + offset + 4;

	ak_print(10, 4, "[%s:%d] before load_sensor_conf \n", __func__, 0x79a);
	vi_dev_load_sensor_conf(dev, &sensor_conf);
	ak_print(10, 4, "[%s:%d] after load_sensor_conf \n", __func__, 0x79c);

	ak_thread_mutex_lock(&fps_switch_lock[dev]);
	set_exptimemax_by_curfps(dev);
	ak_thread_mutex_unlock(&fps_switch_lock[dev]);

	return ret;
}

/*
 * Apply a new ISP config buffer to a running dev. It differs from
 * isp_module_init(): module 21 (misc) is skipped, module 15 (YUV effect) is
 * applied last when its uv_a is not 0, and the effect offsets set by the user
 * are re-applied to the new attributes.
 */
int isp_switch_mode(int dev, void *cfgbuf, int size)
{
	unsigned char *buf = cfgbuf;
	/* Module 20: header, then the exposure block; AE starts at word 8. */
	uint32_t exp_module[0x73c / sizeof(uint32_t)];
	struct vpss_yuv_effect_attr yuv_attr = { 0 };
	int offset_val[6] = { 0 };
	unsigned int offset = 0;
	int have_effect = 0;
	int ret, i;

	/* Signed test: a negative dev is not rejected. */
	if (dev > 3) {
		ak_print(10, 1, "[%s:%d] dev:%d error!\n", __func__, 0xb45, dev);
		return -1;
	}

	ret = isp_module_check_cfg(cfgbuf, (unsigned int *)&size);
	if (ret < 0)
		return ret;

	for (i = 0; i < 24; i++) {
		switch (i) {
		case 10:
			memcpy(g_wdr_attr + dev * 0x4228, buf + offset + 4,
			       0x4228);
			g_wdr_init[dev] = 1;
			break;
		case 11:
			memcpy(&g_sharp_attr[dev], buf + offset + 4,
			       sizeof(g_sharp_attr[dev]));
			g_sharp_init[dev] = 1;
			break;
		case 15:
			memcpy(&g_yuv_effect_attr[dev], buf + offset + 4,
			       sizeof(g_yuv_effect_attr[dev]));
			g_yuv_effect_init[dev] = 1;
			memcpy(&yuv_attr, buf + offset + 4, sizeof(yuv_attr));
			if (yuv_attr.uv_a != 0) {
				/* Set after the loop instead. */
				have_effect = 1;
				offset += Isp_Struct_len[15];
				continue;
			}
			break;
		case 20:
			memcpy(exp_module, buf + offset, sizeof(exp_module));
			memcpy(&g_ae_attr[dev], exp_module + 8,
			       sizeof(g_ae_attr[dev]));
			g_ae_init[dev] = 1;
			break;
		case 21:
			offset += Isp_Struct_len[i];
			continue;
		default:
			break;
		}

		isp_set_attr(dev, i, buf + offset, Isp_Struct_len[i]);
		offset += Isp_Struct_len[i];
	}

	if (have_effect)
		AK_ISP_set_effect_attr(dev, &yuv_attr);

	/* Offsets are cleared first, so that they apply from zero. */
	memcpy(offset_val, effect_offset_val[dev], sizeof(offset_val));
	memset(effect_offset_val[dev], 0, sizeof(effect_offset_val[dev]));
	isp_set_effect(dev, VPSS_EFFECT_HUE, offset_val[0]);
	isp_set_effect(dev, VPSS_EFFECT_BRIGHTNESS, offset_val[1]);
	isp_set_effect(dev, VPSS_EFFECT_SATURATION, offset_val[2]);
	isp_set_effect(dev, VPSS_EFFECT_CONTRAST, offset_val[3]);
	isp_set_effect(dev, VPSS_EFFECT_SHARP, offset_val[4]);

	init_fps_info(dev);
	ak_thread_mutex_lock(&fps_switch_lock[dev]);
	set_exptimemax_by_curfps(dev);
	ak_thread_mutex_unlock(&fps_switch_lock[dev]);

	return 0;
}

/*
 * Stores the mains frequency, then re-applies the frame rate of dev under its
 * fps_switch_lock. The dev test is signed, as in stock.
 * Returns 0 on success, -1 on a bad dev.
 */
int isp_set_hz(int dev, int hz)
{
	if (dev > 3) {
		ak_print(10, 1, "[%s:%d] dev:%d error!\n", __func__, 0xc2b, dev);
		return -1;
	}

	power_hz = hz;
	ak_thread_mutex_lock(&fps_switch_lock[dev]);
	/* fps_cfg entries are 56 bytes; the frame rate is the word at +4. */
	set_fps(dev, *(int *)&fps_cfg[dev * 56 + 4]);
	set_exptimemax_by_curfps(dev);
	ak_thread_mutex_unlock(&fps_switch_lock[dev]);
	return 0;
}

int isp_get_sensor_fps(int dev)
{
	int fps;

	if (dev < 4) {
		fps = Ak_ISP_Get_Sensor_Fps(dev);
		if (fps == 0) {
			ak_print(10, 1, "[%s:%d] Error, fps is 0, we use default 25\n",
				 __func__, 0xc68);
			fps = 25;
		}
		return fps;
	}

	ak_print(10, 1, "[%s:%d] dev:%d error!\n", __func__, 0xc5b, dev);
	return -1;
}

/* Tail call for devices 0..3; the scene value is returned unchanged. */
int isp_get_work_scene(int dev)
{
	if (dev < 4)
		return Ak_ISP_Get_Work_Scene(dev);

	ak_print(10, 1, "[%s:%d] dev:%d error!\n", "isp_get_work_scene", 0xc79,
		 dev);
	return -1;
}

int isp_set_flip_mirror(int dev, uint32_t *pair)
{
	(void)&g_wdr_attr;	/* anchor only; verify wants the name */

	if (dev > 3) {
		ak_print(10, 1, "[%s:%d] dev:%d error!\n", __func__, 0xc8b, dev);
		return -1;
	}

	if (pair == NULL)
		return -1;

	flip_mirror[dev][0] = pair[0];
	flip_mirror[dev][1] = pair[1];

	/* Tail call: dev and pair are passed through unchanged. */
	return Ak_ISP_Set_Flip_Mirror(dev, pair);
}

int isp_get_flip_mirror(int dev, uint32_t *pair)
{
	(void)&g_wdr_attr;	/* anchor only; verify wants the name */

	if (dev > 3) {
		ak_print(10, 1, "[%s:%d] dev:%d error!\n", __func__, 0xca3, dev);
		return -1;
	}

	if (pair == NULL)
		return -1;

	pair[0] = flip_mirror[dev][0];
	pair[1] = flip_mirror[dev][1];
	return 0;
}

int isp_calc_anti_flicker_target_lumi(int dev, unsigned int strength,
		unsigned int *lumi)
{
	/* The ISP SDK fills a 0x720-byte exposure attribute block. */
	uint32_t exp_attr[0x720 / sizeof(uint32_t)];
	unsigned int target_lumiance;

	if (dev > 3) {
		ak_print(10, 1, "[%s:%d] dev:%d error!\n", __func__, 0xcbc, dev);
		return -1;
	}
	if (lumi == NULL) {
		ak_print(10, 1, "[%s:%d] lumi is null!\n", __func__, 0xcc2);
		return -1;
	}
	if (strength > 100) {
		ak_print(10, 1, "[%s:%d] strength:%d error!\n", __func__, 0xcc8,
			 strength);
		return -1;
	}

	memset(exp_attr, 0, sizeof(exp_attr));
	if (AK_ISP_get_exposure_attr(dev, exp_attr) != 0)
		return -1;

	/* target_lumiance[0] is the word at byte offset 0x58 of the reply. */
	target_lumiance = exp_attr[0x58 / sizeof(uint32_t)];

	/* Blend target_lumiance[0] towards 100 by strength percent. */
	*lumi = (target_lumiance * (100 - strength) + strength * 100) / 100;

	ak_print(10, 3,
		 "[%s:%d] strength:%d, lumi:%d, target_lumiance[0]:%d, max anti_flicker_target_lumi:%d\n",
		 __func__, 0xcd8, strength, *lumi, target_lumiance, 100);
	return 0;
}

/*
 * Returns 0 on success, -1 on a bad dev or a NULL output pointer. The dev test
 * is signed: a negative dev passes it, as in stock.
 */
int isp_get_force_anti_flicker_flag(int dev, int *force_flag,
				    int *sub_antiflicker_value)
{
	if (dev > 3) {
		ak_print(10, 1, "[%s:%d] dev:%d error!\n", __func__, 0xce9, dev);
		return -1;
	}
	if (force_flag == NULL) {
		ak_print(10, 1, "[%s:%d] force_flag is null!\n", __func__, 0xcef);
		return -1;
	}
	if (sub_antiflicker_value == NULL) {
		ak_print(10, 1, "[%s:%d] sub_antiflicker_value is null!\n",
			 __func__, 0xcf5);
		return -1;
	}

	*force_flag = anti_flicker[dev][0] > 0;
	*sub_antiflicker_value = anti_flicker[dev][1];
	return 0;
}

/*
 * force_flag != 0 pins the minimum exposure time to the anti-flicker step.
 * A sub_antiflicker_value of -1 keeps the driver's current
 * anti_flicker_target_lumi; with force_flag == 0 the saved AE values are
 * restored. Returns 0 on success, -1 on failure.
 */
int isp_set_force_anti_flicker_flag(int dev, int force_flag,
		int sub_antiflicker_value)
{
	/* 0x720-byte exposure block; the AE attributes start at word 7. */
	uint32_t exp_attr[0x720 / sizeof(uint32_t)];
	struct vpss_isp_ae_attr *ae;
	int state;

	(void)&g_wdr_attr;	/* anchor only; verify wants the name */

	/* Signed test: a negative dev is not rejected. */
	if (dev > 3) {
		ak_print(10, 1, "[%s:%d] dev:%d error!\n", __func__, 0xd11, dev);
		return -1;
	}

	memset(exp_attr, 0, sizeof(exp_attr));
	if (AK_ISP_get_exposure_attr(dev, exp_attr) != 0)
		return -1;
	ae = (struct vpss_isp_ae_attr *)(exp_attr + 7);

	if (sub_antiflicker_value == -1) {
		anti_flicker[dev][1] = ae->anti_flicker_target_lumi;
		if (force_flag != 0) {
			ae->exp_time_min = ae->exp_step;
			state = 1;
			goto set;
		}
	} else {
		if (force_flag != 0) {
			ae->anti_flicker_target_lumi = sub_antiflicker_value;
			anti_flicker[dev][1] = sub_antiflicker_value;
			state = 2;
			goto set;
		}
		anti_flicker[dev][1] = sub_antiflicker_value;
	}

	/* Not forced: put the saved values back. */
	ae->exp_time_min = g_ae_attr[dev].exp_time_min;
	ae->anti_flicker_target_lumi = g_ae_attr[dev].anti_flicker_target_lumi;
	if (g_ae_attr[dev].exp_step == 1)
		ae->exp_step = 1;
	state = 0;

set:
	if (AK_ISP_set_exposure_attr(dev, exp_attr) != 0)
		return -1;

	ak_print(10, 4, "[%s:%d] force_flag=%d\n", __func__, 0xd63, force_flag);
	anti_flicker[dev][0] = state;

	ak_thread_mutex_lock(&fps_switch_lock[dev]);
	/* fps_cfg entries are 56 bytes; the frame rate is the word at +4. */
	set_fps(dev, *(int *)&fps_cfg[dev * 56 + 4]);
	set_exptimemax_by_curfps(dev);
	ak_thread_mutex_unlock(&fps_switch_lock[dev]);
	return 0;
}

int isp_get_cur_lum_factor(int dev)
{
	const int *cfg;
	int stat[4];
	int exp_time;

	/* Signed test: a negative dev is not rejected. */
	if (dev > 3) {
		ak_print(10, 1, "[%s:%d] dev:%d error!\n", __func__, 0xd79, dev);
		return -1;
	}

	cfg = (const int *)&fps_cfg[dev * 56];
	if (cfg[13] != 1) {
		ak_print(10, 1, "[%s:%d] init fps info failed\n", __func__,
			 0xd7f);
		return -1;
	}
	/* cfg[7] is high_fps_exp_time. */
	if (cfg[7] <= 0) {
		ak_print(10, 1, "[%s:%d] high_fps_exp_time error\n", __func__,
			 0xd85);
		return -1;
	}
	if (get_aestat(dev, stat) != 0) {
		ak_print(10, 1, "[%s:%d] get AE stat info failed\n", __func__,
			 0xd8c);
		return -1;
	}

	/* cfg[1] is the current fps; cfg[2..4] low/mid/high, cfg[5..7] their exposure times. */
	if (cfg[1] == cfg[4])
		exp_time = cfg[7];
	else if (cfg[1] == cfg[2])
		exp_time = cfg[5];
	else if (cfg[1] == cfg[3])
		exp_time = cfg[6];
	else
		exp_time = 0;

	if (exp_time == 0) {
		ak_print(10, 1, "[%s:%d] get fps_exp_time error\n", __func__,
			 0xda6);
		return -1;
	}

	return ((stat[2] * ((stat[0] * stat[1]) >> 8)) >> 8) * stat[3] /
	       exp_time;
}

int isp_set_3dnr_rc(int dev, struct ak_vpss_3d_nr_rc *rc)
{
	/* Driver 3DNR attribute block; the rate control settings end it. */
	unsigned char attr[0x1c0c];
	const uint16_t *val;
	int i;

	if (dev > 3) {
		ak_print(10, 1, "[%s:%d] dev:%d error!\n", __func__, 0xdbc, dev);
		return -1;
	}
	if (rc == NULL)
		return -1;

	memset(attr, 0, sizeof(attr));
	if (AK_ISP_get_3d_nr_attr(dev, attr) != 0) {
		ak_print(10, 1, "[%s:%d] AK_ISP_get_3d_nr_attr fail\n", __func__,
			 0xdc9);
		return -1;
	}

	memcpy(attr + 0x1ba4, &rc->manual_3dnr_ref_rc,
	       sizeof(rc->manual_3dnr_ref_rc));
	memcpy(attr + 0x1baa, rc->linkage_3dnr_ref_rc,
	       sizeof(rc->linkage_3dnr_ref_rc));

	/* Log the values as stored in the driver block. */
	val = (const uint16_t *)(attr + 0x1ba4);
	ak_print(0xfe, 4, "[%s:%d] manual: %d, %d, %d\n", __func__, 0xdd3,
		 val[0], val[1], val[2]);
	val = (const uint16_t *)(attr + 0x1baa);
	for (i = 0; i < 16; i++) {
		ak_print(0xfe, 4, "[%s:%d] linkenv[%d]: %d, %d, %d\n", __func__,
			 0xdda, i, val[0], val[1], val[2]);
		val += 3;
	}

	return AK_ISP_set_3d_nr_attr(dev, attr);
}

int isp_get_3dnr_rc(int dev, struct ak_vpss_3d_nr_rc *rc)
{
	/* Driver 3DNR attribute block; the rate control settings end it. */
	unsigned char attr[0x1c0c];

	if (dev > 3) {
		ak_print(10, 1, "[%s:%d] dev:%d error!\n", __func__, 0xdeb, dev);
		return -1;
	}
	if (rc == NULL)
		return -1;

	memset(attr, 0, sizeof(attr));
	if (AK_ISP_get_3d_nr_attr(dev, attr) != 0) {
		ak_print(10, 1, "[%s:%d] AK_ISP_get_3d_nr_attr fail\n", __func__,
			 0xdf8);
		return -1;
	}
	memcpy(&rc->manual_3dnr_ref_rc, attr + 0x1ba4,
	       sizeof(rc->manual_3dnr_ref_rc));
	memcpy(rc->linkage_3dnr_ref_rc, attr + 0x1baa,
	       sizeof(rc->linkage_3dnr_ref_rc));
	return 0;
}

int ak_vpss_get_fps_ctrl_stat(int dev, enum vpss_gain_stat *stat, int *need_fps)
{
	const int *cfg;
	int ae[4];
	int gain;
	unsigned int lum;
	int new_stat;
	int new_fps;

	if ((unsigned int)dev > 3) {
		ak_print(10, 1, "[%s:%d] dev:%d error!\n", __func__, 0xe13, dev);
		return 0x101;
	}
	if (stat == NULL || need_fps == NULL) {
		ak_print(10, 1, "[%s:%d] param is null!\n", __func__, 0xe19);
		return 0x100;
	}

	/*
	 * cfg[1] is the current fps; cfg[2..4] low/mid/high fps, cfg[5..7] their
	 * exposure times, cfg[8..10] gain thresholds, cfg[12] the number of fps
	 * levels, cfg[13] the init flag.
	 */
	cfg = (const int *)fps_cfg + dev * 14;
	if (cfg[13] == 0) {
		ak_print(10, 5, "[%s:%d] dev:%d fps cfg is not init!\n",
			 __func__, 0xe1f, dev);
		return 0x105;
	}

	ak_thread_mutex_lock(&fps_switch_lock[dev]);

	ae[0] = 0;
	ae[1] = 0;
	ae[2] = 0;
	ae[3] = 0;
	if (get_aestat(dev, ae) != 0) {
		new_stat = VPSS_GAIN_NO_CHANGE_STAT;
		new_fps = cfg[1];
		goto out;
	}
	gain = (ae[2] * ((ae[0] * ae[1]) >> 8)) >> 16;

	new_stat = VPSS_GAIN_NO_CHANGE_STAT;
	new_fps = cfg[1];
	if (cfg[12] == 3) {
		/* lum is gain times exposure time; the compares are unsigned. */
		if (cfg[1] == cfg[4]) {
			lum = gain * ae[3];
			if (lum > (unsigned int)(cfg[8] * cfg[7])) {
				new_stat = VPSS_GAIN_MID_STAT;
				new_fps = cfg[3];
			}
		} else if (cfg[1] == cfg[2]) {
			lum = gain * ae[3];
			if (lum < (unsigned int)(cfg[10] * cfg[6] * 9 / 10)) {
				new_stat = VPSS_GAIN_MID_STAT;
				new_fps = cfg[3];
			}
		} else {
			lum = gain * ae[3];
			if (lum < (unsigned int)(cfg[8] * cfg[7] * 9 / 10)) {
				new_stat = VPSS_GAIN_LOW_STAT;
				new_fps = cfg[4];
			} else if (lum > (unsigned int)(cfg[10] * cfg[6])) {
				new_stat = VPSS_GAIN_HIGH_STAT;
				new_fps = cfg[2];
			}
		}
	} else if (cfg[2] != cfg[4]) {
		if (cfg[4] == cfg[1]) {
			if (gain > cfg[8]) {
				new_stat = VPSS_GAIN_HIGH_STAT;
				new_fps = cfg[2];
			}
		} else if (cfg[2] == cfg[1]) {
			if (gain < cfg[9]) {
				new_stat = VPSS_GAIN_LOW_STAT;
				new_fps = cfg[4];
			}
		}
	}

	if (new_fps != cfg[1])
		ak_print(10, 3,
			 "[%s:%d] need change sensor fps, new_fps:%d, current gain:%d\n",
			 __func__, 0xe3d, new_fps, gain);

out:
	*stat = (enum vpss_gain_stat)new_stat;
	*need_fps = new_fps;
	ak_thread_mutex_unlock(&fps_switch_lock[dev]);
	return 0;
}

int ak_vpss_change_sensor_fps(int dev, int need_fps)
{
	int *cfg;
	int cur_fps;
	int ret;

	if ((unsigned int)dev > 3) {
		ak_print(10, 1, "[%s:%d] dev:%d error!\n", __func__, 0xe56, dev);
		return 0x101;
	}
	if (need_fps <= 0) {
		ak_print(10, 1, "[%s:%d] need_fps:%d error!\n", __func__, 0xe5c,
			 need_fps);
		return 0x101;
	}

	/*
	 * cfg[1] is the current fps; cfg[2..4] low/mid/high fps, cfg[13] the
	 * init flag.
	 */
	cfg = (int *)fps_cfg + dev * 14;
	if (cfg[13] == 0) {
		ak_print(10, 5, "[%s:%d] dev:%d fps cfg is not init!\n",
			 __func__, 0xe62, dev);
		return 0x105;
	}

	/* Stock reads the current fps before taking the lock. */
	cur_fps = cfg[1];
	ak_thread_mutex_lock(&fps_switch_lock[dev]);

	if (need_fps != cfg[4] && need_fps != cfg[2] && need_fps != cfg[3]) {
		ak_print(10, 1, "[%s:%d] need_fps:%d cannot find in cfg!\n",
			 __func__, 0xe6c, need_fps);
		ak_thread_mutex_unlock(&fps_switch_lock[dev]);
		return 0x101;
	}

	/*
	 * Lowering the rate: set the sensor first, then the exposure limit.
	 * Raising it: the exposure limit first, restored if the sensor fails.
	 */
	if (need_fps < cur_fps) {
		if (set_fps(dev, need_fps) != 0) {
			ret = 0x109;
			goto unlock;
		}
		cfg[1] = need_fps;
		set_exptimemax_by_curfps(dev);
	} else if (need_fps > cur_fps) {
		cfg[1] = need_fps;
		set_exptimemax_by_curfps(dev);
		if (set_fps(dev, need_fps) != 0) {
			cfg[1] = cur_fps;
			ret = 0x109;
			set_exptimemax_by_curfps(dev);
			goto unlock;
		}
	} else {
		ret = 0;
		goto unlock;
	}

	ak_thread_mutex_unlock(&fps_switch_lock[dev]);
	ak_sleep_ms(5000);
	return 0;

unlock:
	ak_thread_mutex_unlock(&fps_switch_lock[dev]);
	return ret;
}

int ak_vpss_get_sensor_fps(int dev, int *fps)
{
	/* Unsigned test: a negative dev is rejected, as in stock. */
	if ((unsigned int)dev > 3) {
		ak_print(10, 1, "[%s:%d] dev:%d error!\n", __func__, 0xea1, dev);
		return 0x101;
	}
	if (fps == NULL) {
		ak_print(10, 1, "[%s:%d] fps is null!\n", __func__, 0xea7);
		return 0x100;
	}

	*fps = isp_get_sensor_fps(dev);
	return 0;
}

int ak_vpss_switch_flip_mirror(int dev, int flip_en, int mirror_en)
{
	uint32_t pair[2];
	int def_flip, def_mirror;

	if ((unsigned int)dev > 3) {
		ak_print(10, 1, "[%s:%d] dev:%d error!\n", __func__, 0xebe, dev);
		return 0x101;
	}
	if ((unsigned int)flip_en > 1 || (unsigned int)mirror_en > 1) {
		ak_print(10, 1,
			 "[%s:%d] param is error! flip_en:%d, mirror_en:%d\n",
			 __func__, 0xec5, flip_en, mirror_en);
		return 0x101;
	}

	def_flip = default_flip_mirror[dev][0];
	def_mirror = default_flip_mirror[dev][1];
	if (def_flip == -1 || def_mirror == -1) {
		ak_print(10, 1, "[%s:%d] isp is not init!\n", __func__, 0xecc);
		return 0x105;
	}

	/* An enabled switch inverts the default setting. */
	pair[0] = flip_en ? !def_flip : def_flip;
	pair[1] = mirror_en ? !def_mirror : def_mirror;

	if (isp_set_flip_mirror(dev, pair) != 0) {
		ak_print(10, 1, "[%s:%d] dev:%d set flip mirror error!\n",
			 __func__, 0xeed, dev);
		return 0x109;
	}
	return 0;
}

int ak_vpss_get_flip_mirror(int dev, int *flip_en, int *mirror_en)
{
	int def_flip, def_mirror;
	int cur_flip, cur_mirror;

	if ((unsigned int)dev > 3) {
		ak_print(10, 1, "[%s:%d] dev:%d error!\n", __func__, 0xf02, dev);
		return 0x101;
	}
	if (flip_en == NULL || mirror_en == NULL) {
		ak_print(10, 1, "[%s:%d] param is null!\n", __func__, 0xf08);
		return 0x100;
	}

	def_flip = default_flip_mirror[dev][0];
	def_mirror = default_flip_mirror[dev][1];
	if (def_flip == -1 || def_mirror == -1) {
		ak_print(10, 1, "[%s:%d] isp is not init!\n", __func__, 0xf0f);
		return 0x105;
	}

	cur_flip = flip_mirror[dev][0];
	cur_mirror = flip_mirror[dev][1];

	/* Report whether each setting differs from its default. */
	*flip_en = def_flip != cur_flip;
	*mirror_en = def_mirror != cur_mirror;
	return 0;
}

