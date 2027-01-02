// SPDX-License-Identifier: MIT
/* libplat_vpss/ak_vpss.c: reconstructed from the machine code of Anyka's AK3918AV130
 * libplat_vpss, which is published without its source.
 */
#include "ak_vpss.h"
#include <string.h>
#include "ak_log.h"
#include <stddef.h>
#include "ak_common.h"
#include "ak_thread.h"
#include <stdint.h>
#include <stdlib.h>

static int night_mode_cmp_awb(int dev);
static int day_mode_cmp_awb(int dev);
static void *soft_ps_ctrl_th(void *arg);
const char *ak_vpss_get_version(void);
const char *ak_vpss_get_ispsdk_version(void);
int ak_vpss_osd_set_param(int dev, int arg2, void *param);
int ak_vpss_effect_set(int dev, enum vpss_effect_type type, const int value);
int ak_vpss_effect_get(int dev, enum vpss_effect_type type, int *value);
int calc_cur_lumi(int dev);
int save_soft_ir_info(int dev);
int night_status_change(int dev);
int ak_vpss_get_cur_lumi(int dev, int *lumi);
int ak_vpss_set_auto_day_night_param(int dev, struct ak_auto_day_night_threshold *param);
int ak_vpss_get_auto_day_night_level(int dev, int pre_ir_level, int *new_ir_level);
int ak_vpss_set_force_anti_flicker_flag(int dev, int force_flag);
int ak_vpss_get_force_anti_flicker_flag(int dev, int *force_flag);
int ak_vpss_set_force_anti_flicker_flag_ex(int dev, int force_flag, int sub_antiflicker_value);
int ak_vpss_get_force_anti_flicker_flag_ex(int dev, int *force_flag, int *sub_antiflicker_value);
int ak_vpss_set_anti_flicker_strength(int dev, int strength);
int ak_vpss_get_anti_flicker_strength(int dev, int *strength);
int ak_vpss_wait_exp_stable(int dev, unsigned int exp_stable_check_frame_num, unsigned int timeout_ms);
int ak_vpss_set_soft_ps_param(int dev, struct ak_soft_ps_attr *param);
int ak_vpss_get_ev(int dev, unsigned int *ev);
int day_mode_check(int dev, int *new_ir_level);
int white_led_night_mode_check(int dev, int *new_ir_level);
int ak_vpss_get_soft_wh_level(int dev, int pre_ir_level, int *new_ir_level);
int ak_vpss_get_rgb_dis(int dev, unsigned int gain_r, int offset_r, unsigned int gain_b, int offset_b, int *dis);
int night_mode_check(int dev, int *new_ir_level);
int ak_vpss_get_soft_ps_level(int dev, int pre_ir_level, int *new_ir_level);

extern int Ak_ISP_get_awb_stat_info(int arg1, void *arg2);
static struct ak_auto_day_night_threshold auto_day_night_threshold;
static int g_soft_ps_ctrl[36];
static int g_soft_ps_param[23];
static const char vpss_version[];
extern const char *AK_ISP_get_version(void);
extern int Ak_ISP_Set_OSD_Params(int index, int arg2, void *arg);
static int osd_enable;
static unsigned char local_param[264];
extern int isp_set_effect(int dev, int type, int value);
extern int isp_cfg_file_set_style_id(unsigned char style_id);
extern int isp_set_hz(int dev, int hz);
extern int isp_set_flip_mirror(int dev, uint32_t *pair);
extern int isp_get_effect(int dev, int type, int *value);
extern int isp_get_flip_mirror(int dev, uint32_t *flip_mirror);
extern int isp_get_hz(void);
extern unsigned char isp_cfg_file_get_style_id(void);
extern int AK_ISP_get_ae_run_info(int index, void *arg);
extern int isp_get_cur_lum_factor(int dev);
extern int calc_cur_lumi(int dev);
static int soft_ir_info[17];
static int g_soft_ps_init_flag;
static int night_mode_cmp_awb(int dev);
static int day_mode_cmp_awb(int dev);
extern int save_soft_ir_info(int dev);
extern int night_status_change(int dev);
extern int isp_set_force_anti_flicker_flag(int dev, int force_flag,
		int sub_antiflicker_value);
static unsigned int g_anti_flicker_mode[4];
extern int isp_get_force_anti_flicker_flag(int dev, int *force_flag,
		int *sub_antiflicker_value);
extern int isp_calc_anti_flicker_target_lumi(int dev, unsigned int strength,
		unsigned int *lumi);
static unsigned int g_anti_flicker_strength[4];
static void *soft_ps_ctrl_th(void *arg);
extern int day_mode_check(int dev, int *new_ir_level);
extern int white_led_night_mode_check(int dev, int *new_ir_level);
extern int night_mode_check(int dev, int *new_ir_level);

/* SDK ak_vpss.o .rodata+0x38 (21 bytes). */
static const char vpss_version[21] = "libplat_vpss V3.1.03";
/* SDK ak_vpss.o .bss, in stock order. */
static struct ak_auto_day_night_threshold auto_day_night_threshold;
static int g_soft_ps_ctrl[36];
/* one 9-word record per device */
static int g_soft_ps_param[23];
/* a struct ak_soft_ps_attr */
static int osd_enable;
static unsigned char local_param[264] __attribute__((aligned(4)));
static int soft_ir_info[17];
static int g_soft_ps_init_flag;
static unsigned int g_anti_flicker_mode[4];
static unsigned int g_anti_flicker_strength[4];

/*
 * Averages total_cnt[] of two consecutive AWB statistics reads and compares
 * it with the night_cnt[] thresholds. Returns 1 ("day") if any of the first
 * five colour temperatures exceeds its threshold, 0 ("night") if none does,
 * and -1 if the statistics cannot be read.
 */
static int night_mode_cmp_awb(int dev)
{
	struct vpss_isp_awb_stat_info info1;
	struct vpss_isp_awb_stat_info info2;
	unsigned long cnt[NIGHT_ARRAY_NUM];
	int day;
	int i;

	memset(&info1, 0, sizeof(info1));
	memset(&info2, 0, sizeof(info2));
	memset(cnt, 0, sizeof(cnt));

	if (Ak_ISP_get_awb_stat_info(dev, &info1) != 0) {
		ak_print(10, 1, "[%s:%d] get awb info failed \n", __func__,
			 0x1e6);
		return -1;
	}
	if (Ak_ISP_get_awb_stat_info(dev, &info2) != 0) {
		ak_print(10, 1, "[%s:%d] get awb info failed \n", __func__,
			 0x1eb);
		return -1;
	}

	for (i = 0; i < NIGHT_ARRAY_NUM; i++)
		cnt[i] = (info1.total_cnt[i] + info2.total_cnt[i]) / 2;

	ak_print(10, 4,
		 "[%s:%d] \n----[0]%ld--[1]%ld--[2]%ld--[3]%ld--[4]%ld-----\n",
		 __func__, 0x1f7, cnt[0], cnt[1], cnt[2], cnt[3], cnt[4]);

	day = 0;
	for (i = 0; i < NIGHT_ARRAY_NUM; i++) {
		/* Unsigned comparison, as in the binary. */
		if (cnt[i] > auto_day_night_threshold.night_cnt[i]) {
			day = 1;
			break;
		}
	}

	ak_print(10, 4, "[%s:%d] awb_day_night=%s\n", __func__, 0x207,
		 day ? "day" : "night");
	return day;
}

/*
 * Averages total_cnt[] of two consecutive AWB statistics reads and compares
 * it with the day_cnt[] thresholds. Returns 1 ("day") if any colour
 * temperature exceeds its threshold, 0 ("night") if none does, and -1 if the
 * statistics cannot be read.
 */
static int day_mode_cmp_awb(int dev)
{
	struct vpss_isp_awb_stat_info info1;
	struct vpss_isp_awb_stat_info info2;
	unsigned long cnt[DAY_ARRAY_NUM];
	int day;
	int i;

	memset(&info1, 0, sizeof(info1));
	memset(&info2, 0, sizeof(info2));
	memset(cnt, 0, sizeof(cnt));

	if (Ak_ISP_get_awb_stat_info(dev, &info1) != 0) {
		ak_print(10, 1, "[%s:%d]  get awb info failed \n", __func__,
			 0x1b0);
		return -1;
	}
	if (Ak_ISP_get_awb_stat_info(dev, &info2) != 0) {
		ak_print(10, 1, "[%s:%d]  get awb info failed \n", __func__,
			 0x1b5);
		return -1;
	}

	for (i = 0; i < DAY_ARRAY_NUM; i++)
		cnt[i] = (info1.total_cnt[i] + info2.total_cnt[i]) / 2;

	ak_print(10, 4,
		 "[%s:%d] \n----[0]%ld--[1]%ld--[2]%ld--[3]%ld--[4]%ld--[5]%ld--[6]%ld--[7]%ld--[8]%ld--[9]%ld-----\n",
		 __func__, 0x1c5, cnt[0], cnt[1], cnt[2], cnt[3], cnt[4],
		 cnt[5], cnt[6], cnt[7], cnt[8], cnt[9]);

	day = 0;
	for (i = 0; i < DAY_ARRAY_NUM; i++) {
		/* Unsigned comparison, as in the binary. */
		if (cnt[i] > auto_day_night_threshold.day_cnt[i]) {
			day = 1;
			break;
		}
	}

	ak_print(10, 4, "[%s:%d] awb_day_night=%s\n", __func__, 0x1d5,
		 day ? "day" : "night");
	return day;
}

static void *soft_ps_ctrl_th(void *arg)
{
	long int tid = ak_thread_get_tid();
	int dev = *(int *)arg;
	int *ctrl = &g_soft_ps_ctrl[dev * 9];

	ak_print(0xfe, 4, "[%s:%d] Thread start, id: %ld\n", __func__, 0x710, tid);
	ak_thread_set_name("soft_ps_ctrl");

	/* ctrl[1]: run flag, ctrl[3]: need lock, ctrl[5]: switch count */
	while (ctrl[1] != 0) {
		ak_print(10, 3, "[%s:%d] switch cnt: %d , cnt_th :%d!\n",
			 __func__, 0x716, ctrl[5], g_soft_ps_param[20]);
		if ((unsigned int)ctrl[5] >= (unsigned int)g_soft_ps_param[20]) {
			ak_print(10, 3, "[%s:%d] switch cnt %d >= %d, need lock!\n",
				 __func__, 0x71a, ctrl[5], g_soft_ps_param[20]);
			ctrl[3] = 1;
		} else {
			ak_print(10, 3, "[%s:%d] no need lock!\n", __func__, 0x71f);
			ctrl[3] = 0;
		}
		ctrl[5] = 0;
		ak_sleep_ms(120000);
	}

	ak_print(0xfe, 4, "[%s:%d] Thread exit, id: %ld\n", __func__, 0x727, tid);
	ak_thread_exit();
	return NULL;
}

const char *ak_vpss_get_version(void)
{
	return vpss_version;
}

/* Tail call: the ISP SDK version string is returned unchanged. */
const char *ak_vpss_get_ispsdk_version(void)
{
	return AK_ISP_get_version();
}

/*
 * The first word of param is a request type (1..5). It is replaced in the
 * caller's buffer by the matching command value before the block is passed to
 * the driver. Other values are passed through unchanged. Types 2..5 also save
 * the first 0x84 bytes (with the original type) in local_param.
 */
int ak_vpss_osd_set_param(int dev, int arg2, void *param)
{
	uint32_t *type = param;

	if ((unsigned int)dev > 3) {
		ak_print(10, 1, "[%s:%d] dev:%d error!\n", __func__, 0x8e, dev);
		return 0x101;
	}
	if (param == NULL) {
		ak_print(10, 1, "[%s:%d] param is null\n", __func__, 0x94);
		return 0x100;
	}

	switch (*type) {
	case 1:
		*type = 0x4005490a;
		break;
	case 2:
		osd_enable = 1;
		memcpy(local_param, param, 0x84);
		*type = 0x40045003;
		break;
	case 3:
		if (osd_enable == 0)
			return 0;
		memcpy(local_param, param, 0x84);
		*type = 0x80045006;
		break;
	case 4:
		if (osd_enable == 0)
			return 0;
		memcpy(local_param, param, 0x84);
		*type = 0x80045005;
		break;
	case 5:
		if (osd_enable == 0)
			return 0;
		memcpy(local_param, param, 0x84);
		*type = 0x40045004;
		break;
	}

	if (Ak_ISP_Set_OSD_Params(dev, arg2, param) != 0)
		return 0x109;
	return 0;
}

int ak_vpss_effect_set(int dev, enum vpss_effect_type type, const int value)
{
	uint32_t pair[2];
	int ret;

	if ((unsigned int)dev > 3) {
		ak_print(10, 1, "[%s:%d] dev:%d error!\n", __func__, 0xe6, dev);
		return 0x101;
	}

	switch (type) {
	case VPSS_EFFECT_HUE:
	case VPSS_EFFECT_BRIGHTNESS:
	case VPSS_EFFECT_SATURATION:
	case VPSS_EFFECT_CONTRAST:
	case VPSS_EFFECT_SHARP:
	case VPSS_EFFECT_WDR:
		if (value < -50 || value > 50) {
			ak_print(10, 1,
				 "[%s:%d] value range [-50, 50], cur value: %d\n",
				 __func__, 0xef, value);
			return 0x101;
		}
		ret = isp_set_effect(dev, type, value);
		break;
	case VPSS_POWER_HZ:
		if (value != 50 && value != 60) {
			ak_print(10, 1,
				 "[%s:%d] value must be 50 or 60, cur value: %d\n",
				 __func__, 0x107, value);
			return 0x101;
		}
		ret = isp_set_hz(dev, value);
		break;
	case VPSS_FLIP_MIRROR:
		/* pair[0] is flip, pair[1] is mirror. */
		pair[0] = 0;
		pair[1] = 0;
		if ((unsigned int)value > 3) {
			ak_print(10, 1,
				 "[%s:%d] value range [0, 3], cur value: %d\n",
				 __func__, 0x118, value);
			return 0x101;
		}
		pair[0] = value & 1;
		pair[1] = (value & 2) >> 1;
		ret = isp_set_flip_mirror(dev, pair);
		break;
	case VPSS_STYLE_ID:
		/* The style id is global; dev is not used. */
		ret = isp_cfg_file_set_style_id(value);
		break;
	default:
		ak_print(10, 1, "[%s:%d] error type: %d\n", __func__, 0x12e,
			 type);
		return 0x101;
	}

	return ret != 0 ? 0x109 : 0;
}

int ak_vpss_effect_get(int dev, enum vpss_effect_type type, int *value)
{
	if ((unsigned int)dev > 3) {
		ak_print(10, 1, "[%s:%d] dev:%d error!\n", __func__, 0x141, dev);
		return 0x101;
	}
	if (value == NULL) {
		ak_print(10, 1, "[%s:%d] value is null\n", __func__, 0x147);
		return 0x100;
	}

	switch (type) {
	case VPSS_EFFECT_HUE:
	case VPSS_EFFECT_BRIGHTNESS:
	case VPSS_EFFECT_SATURATION:
	case VPSS_EFFECT_CONTRAST:
	case VPSS_EFFECT_SHARP:
	case VPSS_EFFECT_WDR:
		if (isp_get_effect(dev, type, value) != 0)
			return 0x101;
		return 0;
	case VPSS_POWER_HZ:
		*value = isp_get_hz();
		return 0;
	case VPSS_FLIP_MIRROR: {
		uint32_t flip_mirror[2] = { 0, 0 };

		/* The return value is not checked. */
		isp_get_flip_mirror(dev, flip_mirror);
		*value = flip_mirror[0] | (flip_mirror[1] << 1);
		return 0;
	}
	case VPSS_STYLE_ID:
		*value = isp_cfg_file_get_style_id();
		return 0;
	default:
		ak_print(10, 1, "[%s:%d] error type: %d\n", __func__, 0x166,
			 type);
		return 0x101;
	}
}

int calc_cur_lumi(int dev)
{
	/* 40 bytes on the stack; the binary clears the first 36. */
	unsigned char run_info[40];
	int lum_avg;
	int cur_lum;
	int res;

	memset(run_info, 0, 36);
	if (AK_ISP_get_ae_run_info(dev, run_info) == 0) {
		/* First byte of the AE run info is the current calculated average lumi. */
		lum_avg = run_info[0];
		if (lum_avg == 0)
			lum_avg = 40;
	} else {
		ak_print(10, 1, "[%s:%d] get lum avg error\n", __func__, 0x245);
		lum_avg = 40;
	}
	cur_lum = isp_get_cur_lum_factor(dev);
	res = cur_lum * 40 / lum_avg;
	ak_print(10, 5, "[%s:%d] cur_lum =%d, lum_avg = %d, res_lum=%d\n",
		 __func__, 0x250, cur_lum, lum_avg, res);
	return res;
}

int save_soft_ir_info(int dev)
{
	unsigned char run_info[36];
	/* 0x24c8 bytes on the stack */
	struct vpss_isp_awb_stat_info awb_stat_info;
	int i;

	memset(run_info, 0, sizeof(run_info));
	if (AK_ISP_get_ae_run_info(dev, run_info) != 0) {
		ak_print(10, 1, "[%s:%d] get lum avg error\n", __func__, 0x25f);
		return -1;
	}
	/* First byte of the AE run info is the current calculated average lumi. */
	soft_ir_info[1] = run_info[0];
	soft_ir_info[0] = isp_get_cur_lum_factor(dev);
	soft_ir_info[2] = calc_cur_lumi(dev);

	memset(&awb_stat_info, 0, sizeof(awb_stat_info));
	if (Ak_ISP_get_awb_stat_info(dev, &awb_stat_info) != 0) {
		ak_print(10, 1, "[%s:%d]  get awb info failed \n", __func__,
			 0x26c);
		return -1;
	}
	for (i = 0; i < 10; i++)
		soft_ir_info[3 + i] = awb_stat_info.total_cnt[i];

	ak_get_ostime((struct ak_timeval *)&soft_ir_info[15]);
	return 0;
}

/*
 * Compares the current scene with the one saved in soft_ir_info. Returns 1 if
 * it changed, 0 if not (or nothing was saved), -1 if AWB info is unavailable.
 */
int night_status_change(int dev)
{
	/* 0x24c8 bytes on the stack */
	struct vpss_isp_awb_stat_info awb_stat_info;
	int total_cnt[10];
	int cur_lum;
	int diff;
	int i;

	(void)&auto_day_night_threshold; /* stock anchors the .bss accesses here */

	cur_lum = calc_cur_lumi(dev);

	memset(&awb_stat_info, 0, sizeof(awb_stat_info));
	memset(total_cnt, 0, sizeof(total_cnt));
	if (Ak_ISP_get_awb_stat_info(dev, &awb_stat_info) != 0) {
		ak_print(10, 1, "[%s:%d]  get awb info failed \n", __func__,
			 0x28b);
		return -1;
	}

	for (i = 0; i < 10; i++)
		total_cnt[i] = awb_stat_info.total_cnt[i];

	if (soft_ir_info[2] == 0)
		return 0;

	/* A luminance change of 30% or more. */
	if (abs(cur_lum - soft_ir_info[2]) * 100 / soft_ir_info[2] >= 30)
		return 1;

	/* A colour temperature count changed by 30% or more and by > 10000. */
	for (i = 0; i < 10; i++) {
		diff = abs(total_cnt[i] - soft_ir_info[3 + i]);
		if (diff * 100 / (soft_ir_info[3 + i] + 1) >= 30 &&
		    diff > 10000)
			return 1;
	}
	return 0;
}

int ak_vpss_get_cur_lumi(int dev, int *lumi)
{
	int factor;

	/* The binary compares dev unsigned (bhi), so negative values are rejected too. */
	if ((unsigned int)dev > 3) {
		ak_print(10, 1, "[%s:%d] dev:%d error!\n", __func__, 0x2b5, dev);
		return 0x101;
	}
	if (lumi == NULL) {
		ak_print(10, 1, "[%s:%d] lumi is null\n", __func__, 0x2bb);
		return 0x100;
	}
	/* dev is still in r0 here; the binary passes it straight through. */
	factor = isp_get_cur_lum_factor(dev);
	if (factor < 0) {
		ak_print(10, 1, "[%s:%d] get lumi failed.\n", __func__, 0x2c3);
		return 0x109;
	}
	*lumi = factor;
	return 0;
}

int ak_vpss_set_auto_day_night_param(int dev,
		struct ak_auto_day_night_threshold *param)
{
	int i;

	if ((unsigned int)dev > 3) {
		ak_print(10, 1, "[%s:%d] dev:%d error!\n", __func__, 0x2d7, dev);
		return 0x101;
	}
	if (param == NULL) {
		ak_print(10, 1, "[%s:%d] param is null!\n", __func__, 0x2dd);
		return 0x100;
	}
	if (g_soft_ps_init_flag != 0) {
		ak_print(10, 1,
			 "[%s:%d] using ak_vpss_set_soft_ps_param function ,not support this function!\n",
			 __func__, 0x2e3);
		return 0x104;
	}
	if (soft_ir_info[14] != 0) {
		ak_print(10, 2,
			 "[%s:%d] auto_day_night param have set already\n",
			 __func__, 0x2e9);
		return 0x105;
	}

	memcpy(&auto_day_night_threshold, param,
	       sizeof(auto_day_night_threshold));

	/*
	 * The rest is the inlined set_auto_day_night_param(), which logs
	 * under its own name.
	 */
	auto_day_night_threshold.quick_switch_mode = 0;
	ak_print(10, 4,
		 "[%s:%d] (switch day_night) D_to_N=%d ,N_to_D=%d,lock_time=%d\n",
		 "set_auto_day_night_param", 0x199,
		 auto_day_night_threshold.day_to_night_lum,
		 auto_day_night_threshold.night_to_day_lum,
		 auto_day_night_threshold.lock_time);
	for (i = 0; i < NIGHT_ARRAY_NUM; i++)
		ak_print(10, 4, "[%s:%d] %d--%d\n", "set_auto_day_night_param",
			 0x19c, i, auto_day_night_threshold.night_cnt[i]);
	for (i = 0; i < DAY_ARRAY_NUM; i++)
		ak_print(10, 4, "[%s:%d] %d--%d\n", "set_auto_day_night_param",
			 0x19f, i, auto_day_night_threshold.day_cnt[i]);

	soft_ir_info[14] = 1;
	return 0;
}

/* Level 0 is day, 1 is night. */
int ak_vpss_get_auto_day_night_level(int dev, int pre_ir_level,
		int *new_ir_level)
{
	struct ak_timeval now;
	int day_to_night_lum, night_to_day_lum;
	int high, low, mid;
	int daycount, nightcount;
	int level;
	int lum;
	long diff_time;
	int i;

	if ((unsigned int)dev > 3) {
		ak_print(10, 1, "[%s:%d] dev:%d error!\n", __func__, 0x2fd, dev);
		return 0x101;
	}
	if (new_ir_level == NULL) {
		ak_print(10, 1, "[%s:%d] new_level is null!\n", __func__,
			 0x303);
		return 0x100;
	}
	if (soft_ir_info[14] == 0) {
		ak_print(10, 1,
			 "[%s:%d] not init,set ak_vpss_set_auto_day_night_param first\n",
			 __func__, 0x30d);
		return 0x100;
	}
	if ((unsigned int)pre_ir_level > 1) {
		ak_print(10, 1, "[%s:%d] wrong input parameter\n", __func__,
			 0x313);
		return 0x101;
	}

	if (auto_day_night_threshold.day2night_sleep_time == 0)
		auto_day_night_threshold.day2night_sleep_time = 500;
	if (auto_day_night_threshold.night2day_sleep_time == 0)
		auto_day_night_threshold.night2day_sleep_time = 500;

	day_to_night_lum = auto_day_night_threshold.day_to_night_lum;
	night_to_day_lum = auto_day_night_threshold.night_to_day_lum;
	ak_sleep_ms(500);

	/*
	 * Inlined wait_move_stable(): loop until three samples in a row fall
	 * into the same range. It has no timeout.
	 */
	high = 0;
	low = 0;
	mid = 0;
	for (;;) {
		lum = isp_get_cur_lum_factor(dev);
		if (lum > day_to_night_lum)
			high++;
		else if (lum < night_to_day_lum)
			low++;
		else
			mid++;

		if (high > 2 || low > 2 || mid > 2) {
			int total = high + low + mid;

			high = 0;
			low = 0;
			mid = 0;
			if (total == 3)
				break;
			ak_print(10, 2, "[%s:%d] not stable\n",
				 "wait_move_stable", 0x22e);
		}
		ak_sleep_ms(500);
	}

	ak_print(10, 5, "[%s:%d] lock time=%d, lock=%d\n", __func__, 0x32c,
		 auto_day_night_threshold.lock_time, soft_ir_info[13]);

	if (pre_ir_level == 0) {
		if (soft_ir_info[13] == 1) {
			ak_print(10, 5, "[%s:%d] 1----lock= 0\n", __func__,
				 0x332);
			soft_ir_info[13] = 0;
		}
	} else if (soft_ir_info[13] == 1) {
		ak_get_ostime(&now);
		diff_time = ak_diff_ms_time(&now,
				(struct ak_timeval *)&soft_ir_info[15]);
		if (diff_time > auto_day_night_threshold.lock_time ||
		    night_status_change(dev) == 1) {
			ak_print(10, 5,
				 "[%s:%d] 2----lock= 0, diff_time=%ld\n",
				 __func__, 0x33e, diff_time);
			soft_ir_info[13] = 0;
			memset(&soft_ir_info[15], 0, sizeof(struct ak_timeval));
		}
		/* Stays at night for this call, even if just unlocked. */
		nightcount = 0;
		daycount = 0;
		level = 1;
		goto out;
	}

	/* daycount counts votes for day, nightcount votes for night. */
	nightcount = 0;
	daycount = 0;
	level = pre_ir_level;
	for (i = 3; i != 0; i--) {
		lum = calc_cur_lumi(dev);
		if (pre_ir_level == 0) {
			ak_print(10, 5, "[%s:%d]  pre lum=%s--cur_lum=%d\n",
				 __func__, 0x34a, "Day", lum);
			if (lum > auto_day_night_threshold.day_to_night_lum &&
			    day_mode_cmp_awb(dev) == 0) {
				nightcount++;
				level = 1;
			}
			ak_sleep_ms(auto_day_night_threshold.day2night_sleep_time);
		} else {
			ak_print(10, 5, "[%s:%d]  pre lum=%s--cur_lum=%d\n",
				 __func__, 0x34a, "night", lum);
			if (lum < auto_day_night_threshold.night_to_day_lum &&
			    night_mode_cmp_awb(dev) == 1) {
				daycount++;
				level = 0;
			}
			ak_sleep_ms(auto_day_night_threshold.night2day_sleep_time);
		}
	}

	if ((unsigned int)(daycount - 1) <= 1 ||
	    (unsigned int)(nightcount - 1) <= 1) {
		/* Not unanimous: keep the previous level. */
		level = pre_ir_level;
	} else if (((level ^ 1) & pre_ir_level) != 0) {
		/* Night to day. */
		ak_get_ostime(&now);
		diff_time = ak_diff_ms_time(&now,
				(struct ak_timeval *)&soft_ir_info[15]);
		save_soft_ir_info(dev);
		/*
		 * Within 15 s of the previously saved sample, lock to night.
		 */
		if ((unsigned long)diff_time > 14999) {
			ak_print(10, 5, "[%s:%d] 3----lock= 0\n", __func__,
				 0x37a);
			level = 0;
			soft_ir_info[13] = 0;
		} else {
			level = 1;
			soft_ir_info[13] = 1;
		}
	} else if ((pre_ir_level | level) == 0) {
		/* Day stays day. */
		memset(&soft_ir_info[15], 0, sizeof(struct ak_timeval));
		/* The message says 0 but the state stored is 2. */
		ak_print(10, 5, "[%s:%d] 4----lock= 0\n", __func__, 0x381);
		soft_ir_info[13] = 2;
		level = 0;
	}

out:
	*new_ir_level = level;
	ak_print(10, 5,
		 "[%s:%d] (switch day_night) end check-daycount=%d,nightcount=%d \n\n",
		 __func__, 0x38b, daycount, nightcount);
	return 0;
}

int ak_vpss_set_force_anti_flicker_flag(int dev, int force_flag)
{
	if ((unsigned int)dev > 3) {
		ak_print(10, 1, "[%s:%d] dev:%d error!\n", __func__, 0x39b, dev);
		return 0x101;
	}
	if ((unsigned int)force_flag > 1) {
		ak_print(10, 1, "[%s:%d] force_flag:%d error!\n", __func__, 0x3a1,
			 force_flag);
		return 0x101;
	}
	if (g_anti_flicker_mode[dev] > 1) {
		ak_print(10, 1,
			 "[%s:%d] using other function %d now, not support this function!\n",
			 __func__, 0x3ad, g_anti_flicker_mode[dev]);
		return 0x104;
	}

	if (isp_set_force_anti_flicker_flag(dev, force_flag, -1) != 0) {
		ak_print(10, 1, "[%s:%d] set force_flag failed.\n", __func__,
			 0x3b3);
		return 0x109;
	}

	if (force_flag != 0)
		g_anti_flicker_mode[dev] = 1;
	else
		g_anti_flicker_mode[dev] = 0;
	return 0;
}

int ak_vpss_get_force_anti_flicker_flag(int dev, int *force_flag)
{
	int sub_antiflicker_value;

	if ((unsigned int)dev > 3) {
		ak_print(10, 1, "[%s:%d] dev:%d error!\n", __func__, 0x3cf, dev);
		return 0x101;
	}
	if (force_flag == NULL) {
		ak_print(10, 1, "[%s:%d] force_flag is null\n", __func__, 0x3d5);
		return 0x100;
	}
	if (g_anti_flicker_mode[dev] > 1) {
		ak_print(10, 1,
			 "[%s:%d] using other function %d now, not support this function!\n",
			 __func__, 0x3e1, g_anti_flicker_mode[dev]);
		return 0x104;
	}

	sub_antiflicker_value = 0;
	if (isp_get_force_anti_flicker_flag(dev, force_flag,
					    &sub_antiflicker_value) < 0) {
		ak_print(10, 1, "[%s:%d] get force_flag failed.\n", __func__,
			 0x3ec);
		return 0x109;
	}
	return 0;
}

int ak_vpss_set_force_anti_flicker_flag_ex(int dev, int force_flag,
		int sub_antiflicker_value)
{
	if ((unsigned int)dev > 3) {
		ak_print(10, 1, "[%s:%d] dev:%d error!\n", __func__, 0x400, dev);
		return 0x101;
	}
	/* Valid range is 1..65535. */
	if ((unsigned int)(sub_antiflicker_value - 1) > 0xfffe) {
		ak_print(10, 1, "[%s:%d] sub_antiflicker_value:%d error!\n",
			 __func__, 0x406, sub_antiflicker_value);
		return 0x101;
	}
	if ((unsigned int)force_flag > 1) {
		ak_print(10, 1, "[%s:%d] force_flag:%d error!\n", __func__,
			 0x40c, force_flag);
		return 0x101;
	}
	/* Only modes 0 and 2 are accepted here. */
	if ((g_anti_flicker_mode[dev] & ~2u) != 0) {
		ak_print(10, 1,
			 "[%s:%d] using other function %d now, not support this function!\n",
			 __func__, 0x418, g_anti_flicker_mode[dev]);
		return 0x104;
	}

	if (isp_set_force_anti_flicker_flag(dev, force_flag,
					    sub_antiflicker_value) != 0) {
		ak_print(10, 1, "[%s:%d] set force_flag failed.\n", __func__,
			 0x41e);
		return 0x109;
	}

	if (force_flag != 0)
		g_anti_flicker_mode[dev] = 2;
	else
		g_anti_flicker_mode[dev] = 0;
	return 0;
}

int ak_vpss_get_force_anti_flicker_flag_ex(int dev, int *force_flag,
		int *sub_antiflicker_value)
{
	if ((unsigned int)dev > 3) {
		ak_print(10, 1, "[%s:%d] dev:%d error!\n", __func__, 0x43c, dev);
		return 0x101;
	}
	if (force_flag == NULL) {
		ak_print(10, 1, "[%s:%d] force_flag is null\n", __func__, 0x442);
		return 0x100;
	}
	/* Only modes 0 and 2 are accepted here. */
	if ((g_anti_flicker_mode[dev] & ~2u) != 0) {
		ak_print(10, 1,
			 "[%s:%d] using other function %d now, not support this function!\n",
			 __func__, 0x44e, g_anti_flicker_mode[dev]);
		return 0x104;
	}

	if (isp_get_force_anti_flicker_flag(dev, force_flag,
					    sub_antiflicker_value) < 0) {
		ak_print(10, 1, "[%s:%d] get force_flag failed.\n", __func__,
			 0x458);
		return 0x109;
	}
	return 0;
}

int ak_vpss_set_anti_flicker_strength(int dev, int strength)
{
	unsigned int lumi = 0;
	int mode;

	if ((unsigned int)dev > 3) {
		ak_print(10, 1, "[%s:%d] dev:%d error!\n", __func__, 0x46c, dev);
		return 0x101;
	}
	if ((unsigned int)strength > 100) {
		ak_print(10, 1, "[%s:%d] strength:%d error!\n", __func__, 0x472,
			 strength);
		return 0x101;
	}

	mode = g_anti_flicker_mode[dev];
	if (mode != 0 && mode != 3) {
		ak_print(10, 1, "[%s:%d] using other function %d now, not support this function!\n",
			 __func__, 0x47e, mode);
		return 0x104;
	}

	if (isp_calc_anti_flicker_target_lumi(dev, strength, &lumi) != 0)
		return 0x109;

	if (strength == 0) {
		if (isp_set_force_anti_flicker_flag(dev, 0, lumi) == 0) {
			g_anti_flicker_strength[dev] = 0;
			g_anti_flicker_mode[dev] = 0;
			return 0;
		}
	} else {
		if (isp_set_force_anti_flicker_flag(dev, 1, lumi) == 0) {
			g_anti_flicker_strength[dev] = strength;
			g_anti_flicker_mode[dev] = 3;
			return 0;
		}
	}

	ak_print(10, 1, "[%s:%d] set force_flag failed.\n", __func__, 0x48e);
	return 0x109;
}

int ak_vpss_get_anti_flicker_strength(int dev, int *strength)
{
	int mode;

	if ((unsigned int)dev > 3) {
		ak_print(10, 1, "[%s:%d] dev:%d error!\n", __func__, 0x4ac, dev);
		return 0x101;
	}
	if (strength == NULL) {
		ak_print(10, 1, "[%s:%d] strength is null\n", __func__, 0x4b2);
		return 0x100;
	}

	mode = g_anti_flicker_mode[dev];
	if (mode != 0 && mode != 3) {
		ak_print(10, 1, "[%s:%d] using other function %d now, not support this function!\n",
			 __func__, 0x4be, mode);
		return 0x104;
	}
	*strength = g_anti_flicker_strength[dev];
	return 0;
}

/*
 * Polls the AE state once per sensor frame until it reports stable, or until
 * it sits at its upper or lower limit for exp_stable_check_frame_num reads in
 * a row. Returns 0 when stable and 0x119 on timeout.
 */
int ak_vpss_wait_exp_stable(int dev, unsigned int exp_stable_check_frame_num,
			    unsigned int timeout_ms)
{
	int fps = 0;
	struct vpss_isp_ae_run_info run_info;
	struct vpss_isp_ae_attr ae_attr;
	unsigned int cnt_max, cnt_min;
	unsigned int i;
	int interval;
	int count;

	memset(&run_info, 0, sizeof(run_info));
	memset(&ae_attr, 0, sizeof(ae_attr));

	if ((unsigned int)dev > 3) {
		ak_print(10, 1, "[%s:%d] dev:%d error!\n", __func__, 0x4db,
			 dev);
		return 0x101;
	}
	if (exp_stable_check_frame_num == 0) {
		ak_print(10, 1,
			 "[%s:%d] exp_stable_check_frame_num is error %u\n",
			 __func__, 0x4e1, exp_stable_check_frame_num);
		return 0x100;
	}

	ak_vpss_get_sensor_fps(dev, &fps);
	if (fps == 0) {
		interval = 100;
		fps = 10;
	} else {
		interval = 1000 / fps;
	}
	count = timeout_ms / (unsigned int)interval + 1;

	/*
	 * is_stable is also tested here: when the last read of the inner loop
	 * set it, the function ends as a timeout (vendor behaviour).
	 */
	while (!run_info.is_stable && count-- > 0) {
		if (ak_vpss_get_ae_run_info(dev, &run_info) != 0) {
			ak_print(10, 1, "[%s:%d] can not get ae run info!\n",
				 __func__, 0x4f2);
			return 0x109;
		}
		if (run_info.is_stable) {
			ak_print(10, 5, "[%s:%d] is_stable!\n", __func__,
				 0x4fb);
			return 0;
		}
		if (ak_vpss_get_ae_attr(dev, &ae_attr) != 0) {
			ak_print(10, 1, "[%s:%d] can not get ae attr!\n",
				 __func__, 0x503);
			return 0x109;
		}
		ak_print(10, 6,
			 "[%s:%d] 0 current_exp_time:%d, exp_time_max:%d, exp_step:%d, cur gain:%d, %d, %d!\n",
			 __func__, 0x50f, run_info.current_exp_time,
			 ae_attr.exp_time_max, ae_attr.exp_step,
			 run_info.current_a_gain, run_info.current_d_gain,
			 run_info.current_isp_d_gain);

		/* Exposure and all gains strictly inside their ranges. */
		if ((unsigned int)run_info.current_exp_time >
		    ae_attr.exp_time_min &&
		    (unsigned int)run_info.current_exp_time <
		    ae_attr.exp_step *
		    (ae_attr.exp_time_max / ae_attr.exp_step) &&
		    (unsigned int)run_info.current_a_gain >
		    ae_attr.a_gain_min &&
		    (unsigned int)run_info.current_a_gain <
		    ae_attr.a_gain_max &&
		    (unsigned int)run_info.current_d_gain >
		    ae_attr.d_gain_min &&
		    (unsigned int)run_info.current_d_gain <
		    ae_attr.d_gain_max &&
		    (unsigned int)run_info.current_isp_d_gain >
		    ae_attr.isp_d_gain_min &&
		    (unsigned int)run_info.current_isp_d_gain <
		    ae_attr.isp_d_gain_max) {
			ak_print(10, 5, "[%s:%d] 0 exp is not stable!\n",
				 __func__, 0x51a);
			ak_sleep_ms(interval);
			continue;
		}

		cnt_max = 0;
		cnt_min = 0;
		for (i = 0; i < exp_stable_check_frame_num; i++) {
			if (ak_vpss_get_ae_run_info(dev, &run_info) != 0) {
				ak_print(10, 1,
					 "[%s:%d] can not get ae run info!\n",
					 __func__, 0x52c);
				return 0x109;
			}
			if (ak_vpss_get_ae_attr(dev, &ae_attr) != 0) {
				ak_print(10, 1,
					 "[%s:%d] can not get ae attr!\n",
					 __func__, 0x534);
				return 0x109;
			}
			ak_print(10, 6,
				 "[%s:%d] 1 current_exp_time:%d, exp_time_max:%d, exp_step:%d, cur gain:%d, %d, %d!\n",
				 __func__, 0x540, run_info.current_exp_time,
				 ae_attr.exp_time_max, ae_attr.exp_step,
				 run_info.current_a_gain,
				 run_info.current_d_gain,
				 run_info.current_isp_d_gain);

			if ((unsigned int)run_info.current_exp_time >=
			    ae_attr.exp_step *
			    (ae_attr.exp_time_max / ae_attr.exp_step) &&
			    (unsigned int)run_info.current_a_gain ==
			    ae_attr.a_gain_max &&
			    (unsigned int)run_info.current_d_gain ==
			    ae_attr.d_gain_max &&
			    (unsigned int)run_info.current_isp_d_gain ==
			    ae_attr.isp_d_gain_max) {
				cnt_max++;
				ak_print(10, 5, "[%s:%d] cnt_max : %d!\n",
					 __func__, 0x54b, cnt_max);
			} else if ((unsigned int)run_info.current_exp_time ==
				   ae_attr.exp_time_min &&
				   (unsigned int)run_info.current_a_gain ==
				   ae_attr.a_gain_min &&
				   (unsigned int)run_info.current_d_gain ==
				   ae_attr.d_gain_min &&
				   (unsigned int)run_info.current_isp_d_gain ==
				   ae_attr.isp_d_gain_min) {
				cnt_min++;
				ak_print(10, 5, "[%s:%d] cnt_min : %d!\n",
					 __func__, 0x556, cnt_min);
			}
			count--;
			ak_sleep_ms(interval);
		}

		if (cnt_min == exp_stable_check_frame_num ||
		    cnt_max == exp_stable_check_frame_num) {
			ak_print(10, 5,
				 "[%s:%d] is_stable! cnt_max : %d, cnt_min : %d\n",
				 __func__, 0x55f, cnt_max, cnt_min);
			return 0;
		}
		ak_print(10, 5, "[%s:%d] 1 exp is not stable!\n", __func__,
			 0x564);
		ak_sleep_ms(interval);
	}

	ak_print(10, 5, "[%s:%d] timeout, ae is busy!\n", __func__, 0x56a);
	return 0x119;
}

int ak_vpss_set_soft_ps_param(int dev, struct ak_soft_ps_attr *param)
{
	int *ctrl;

	(void)&auto_day_night_threshold; /* stock anchors the .bss accesses here */

	if (soft_ir_info[14] != 0) {
		ak_print(10, 1,
			 "[%s:%d] using ak_vpss_set_auto_day_night_param function ,not support this function!\n",
			 __func__, 0x73b);
		return 0x104;
	}
	if ((unsigned int)dev > 3) {
		ak_print(10, 1, "[%s:%d] dev:%d error!\n", __func__, 0x744, dev);
		return 0x101;
	}
	if (param == NULL) {
		ak_print(10, 1, "[%s:%d] param is NULL\n", __func__, 0x74a);
		return 0x100;
	}
	if (param->day_to_night_lum == 0) {
		ak_print(10, 1, "[%s:%d] day_to_night_lum is 0\n", __func__,
			 0x750);
		return 0x101;
	}
	if (param->night_to_day_lum == 0) {
		ak_print(10, 1, "[%s:%d] night_to_day_lum is 0\n", __func__,
			 0x756);
		return 0x101;
	}
	if (param->awb_night_dis_max == 0) {
		ak_print(10, 1, "[%s:%d] awb_night_dis_max is 0\n", __func__,
			 0x75c);
		return 0x101;
	}
	if (param->day_check_frame_num == 0) {
		ak_print(10, 1, "[%s:%d] day_check_frame_num is 0\n", __func__,
			 0x762);
		return 0x101;
	}
	if (param->night_check_frame_num == 0) {
		ak_print(10, 1, "[%s:%d] night_check_frame_num is 0\n",
			 __func__, 0x768);
		return 0x101;
	}
	if (param->exp_stable_check_frame_num == 0) {
		ak_print(10, 1, "[%s:%d] exp_stable_check_frame_num is 0\n",
			 __func__, 0x76e);
		return 0x101;
	}
	if (param->gain_r == 0) {
		ak_print(10, 1, "[%s:%d] gain_r is 0\n", __func__, 0x774);
		return 0x101;
	}
	if (param->gain_b == 0) {
		ak_print(10, 1, "[%s:%d] gain_b is 0\n", __func__, 0x77a);
		return 0x101;
	}

	/* Out of range values are replaced in the caller's structure. */
	if (param->gain_rb == 0) {
		ak_print(10, 1,
			 "[%s:%d] gain_rb is 0, use default value 1024.\n",
			 __func__, 0x780);
		param->gain_rb = 1024;
	}
	if (param->blk_check_flag > 1) {
		ak_print(10, 1,
			 "[%s:%d] blk_check_flag is error, use default value 0.\n",
			 __func__, 0x786);
		param->blk_check_flag = 0;
	}
	if (param->low_lumi_th > 255) {
		ak_print(10, 1,
			 "[%s:%d] low_lumi_th error, use default value 12.\n",
			 __func__, 0x78c);
		param->low_lumi_th = 12;
	}
	if (param->high_lumi_th < 1 || param->high_lumi_th > 255) {
		ak_print(10, 1,
			 "[%s:%d] high_lumi_th error, use default value 252.\n",
			 __func__, 0x792);
		param->high_lumi_th = 252;
	}
	if (param->non_infrared_ratio_th < 1 ||
	    param->non_infrared_ratio_th > 99) {
		ak_print(10, 1,
			 "[%s:%d] non_infrared_ratio_th error, use default value 35.\n",
			 __func__, 0x798);
		param->non_infrared_ratio_th = 35;
	}
	if (param->highlight_lumi_th < 1 || param->highlight_lumi_th > 254) {
		ak_print(10, 3,
			 "[%s:%d] highlight_lumi_th error, use default value 170.\n",
			 __func__, 0x79e);
		param->highlight_lumi_th = 170;
	}
	if (param->highlight_blk_cnt_max < 1 ||
	    param->highlight_blk_cnt_max > 768) {
		ak_print(10, 1,
			 "[%s:%d] highlight_blk_cnt_max error, use default value 45.\n",
			 __func__, 0x7a4);
		param->highlight_blk_cnt_max = 45;
	}
	if (param->revised_dis_max_ratio > 1024) {
		ak_print(10, 1,
			 "[%s:%d] revised_dis_max_ratio error, use default value 5.\n",
			 __func__, 0x7aa);
		param->revised_dis_max_ratio = 5;
	}

	/* ctrl[0]: dev, ctrl[1]: run flag, ctrl[4]: thread id */
	if (param->lock_cnt_th == 0 || param->lock_time_ms == 0) {
		ctrl = &g_soft_ps_ctrl[dev * 9];
		if (ctrl[1] != 0) {
			ctrl[1] = 0;
			ak_thread_join((ak_pthread_t)ctrl[4]);
		}
	} else {
		ctrl = &g_soft_ps_ctrl[dev * 9];
		if (ctrl[1] == 0) {
			ctrl[1] = 1;
			ak_print(10, 3, "[%s:%d] enable lock function.\n",
				 __func__, 0x7b6);
			ctrl[0] = dev;
			/* Logs on success; a failure leaves the run flag set. */
			if (ak_thread_create((ak_pthread_t *)&ctrl[4],
					     soft_ps_ctrl_th, ctrl,
					     100 * 1024, -1) == 0)
				ak_print(10, 3,
					 "[%s:%d] create lock thread.\n",
					 __func__, 0x7bb);
		}
	}

	memcpy(g_soft_ps_param, param, sizeof(*param));
	g_soft_ps_init_flag = 1;
	return 0;
}

int ak_vpss_get_ev(int dev, unsigned int *ev)
{
	struct vpss_isp_ae_run_info run_info;
	struct vpss_isp_ae_attr ae_attr;

	memset(&run_info, 0, sizeof(run_info));
	memset(&ae_attr, 0, sizeof(ae_attr));

	if ((unsigned int)dev > 3) {
		ak_print(10, 1, "[%s:%d] dev:%d error!\n", __func__, 0x87b, dev);
		return 0x101;
	}
	if (ev == NULL) {
		ak_print(10, 1, "[%s:%d] ev is NULL\n", __func__, 0x881);
		return 0x100;
	}
	if (ak_vpss_get_ae_run_info(dev, &run_info) != 0) {
		ak_print(10, 1, "[%s:%d] can not get ae run info!\n", __func__,
			 0x88c);
		return 0x109;
	}

	/* The gains are 8.8 fixed point. */
	*ev = run_info.current_exp_time *
	      ((((run_info.current_a_gain * run_info.current_d_gain) >> 8) *
		run_info.current_isp_d_gain) >> 8);

	ak_vpss_get_ae_attr(dev, &ae_attr);

	/* Both gains at their limit: scale ev by the luminance error. */
	if ((unsigned int)run_info.current_isp_d_gain >= ae_attr.isp_d_gain_max &&
	    (unsigned int)run_info.current_a_gain >= ae_attr.a_gain_max) {
		unsigned int diff, limit;

		diff = abs(run_info.current_calc_avg_compensation_lumi -
			   run_info.current_target_lumi);
		ak_print(10, 5,
			 "[%s:%d] try fix env ,compensation_lumi = %d,target_lumi= %d !\n",
			 __func__, 0x89c,
			 run_info.current_calc_avg_compensation_lumi,
			 run_info.current_target_lumi);

		/* Split the percentage so that ev * diff cannot overflow. */
		limit = 0xffffffffu / *ev;
		if (limit < diff)
			*ev = *ev + limit * *ev / 100 +
			      *ev * (diff - limit) / 100;
		else
			*ev = *ev + *ev * diff / 100;
	}

	ak_print(10, 5, "[%s:%d] EV : %d, avg_lumi : %d, target_lumi : %d!\n",
		 __func__, 0x8a7, *ev,
		 run_info.current_calc_avg_compensation_lumi,
		 run_info.current_target_lumi);
	return 0;
}

/*
 * Samples EV once per frame for day_check_frame_num frames. *new_ir_level is
 * set to 1 (night) only if every sample was above day_to_night_lum, otherwise to 0.
 */
int day_mode_check(int dev, int *new_ir_level)
{
	unsigned int ev = 0;
	int fps = 0;
	int sleep_ms;
	unsigned int i;
	unsigned int night_cnt;
	int ret;

	(void)&auto_day_night_threshold; /* stock anchors the .bss accesses here */

	if ((unsigned int)dev > 3) {
		ak_print(10, 1, "[%s:%d] dev:%d error!\n", __func__, 0x57f, dev);
		return 0x101;
	}
	if (new_ir_level == NULL) {
		ak_print(10, 1, "[%s:%d] new_ir_level is NULL\n", __func__,
			 0x585);
		return 0x100;
	}

	ak_vpss_get_sensor_fps(dev, &fps);
	if (fps == 0)
		fps = 10;
	sleep_ms = 1000 / fps;

	/* g_soft_ps_param[4] is day_check_frame_num, [0] is day_to_night_lum. */
	night_cnt = 0;
	for (i = 0; i < (unsigned int)g_soft_ps_param[4];) {
		ret = ak_vpss_get_ev(dev, &ev);
		i++;
		if (ret != 0) {
			ak_print(10, 1, "[%s:%d] can not get ev!\n", __func__,
				 0x595);
			return ret;
		}
		ak_print(10, 5, "[%s:%d] EV : %d!\n", __func__, 0x599, ev);
		if ((unsigned int)g_soft_ps_param[0] < ev) {
			night_cnt++;
			ak_print(10, 5, "[%s:%d] night_cnt : %d!\n", __func__,
				 0x5a1, night_cnt);
		}
		ak_sleep_ms(sleep_ms);
	}

	/* A frame number of 0 also ends up as 1 here. */
	if ((unsigned int)g_soft_ps_param[4] == night_cnt)
		*new_ir_level = 1;
	else
		*new_ir_level = 0;
	return 0;
}

/*
 * Night-mode check used with a white LED. Samples EV and the block luminance
 * once per frame for night_check_frame_num frames. *new_ir_level is set to 1
 * (night) unless every sample counted as day, and stays 1 while the night lock
 * is held.
 */
int white_led_night_mode_check(int dev, int *new_ir_level)
{
	unsigned int ev = 0;
	struct vpss_blk_lumi_attr blk_lumi;
	int fps;
	struct ak_timeval cur_time;
	int sleep_ms;
	unsigned int i;
	unsigned int day_cnt;
	unsigned int highlight_cnt;
	unsigned long diff_time;
	unsigned int lock_ev;
	int *ctrl;
	int row, col;
	int ret;

	memset(&blk_lumi, 0, sizeof(blk_lumi));
	fps = 0;
	cur_time.sec = 0;
	cur_time.usec = 0;

	(void)&auto_day_night_threshold; /* stock anchors the .bss accesses here */

	if ((unsigned int)dev > 3) {
		ak_print(10, 1, "[%s:%d] dev:%d error!\n", __func__, 0x682, dev);
		return 0x101;
	}
	if (new_ir_level == NULL) {
		ak_print(10, 1, "[%s:%d] new_ir_level is NULL\n", __func__,
			 0x688);
		return 0x100;
	}

	ak_vpss_get_sensor_fps(dev, &fps);
	if (fps == 0) {
		sleep_ms = 100;
		fps = 10;
	} else {
		sleep_ms = 1000 / fps;
	}

	/*
	 * g_soft_ps_param words: [1] night_to_day_lum,
	 * [5] night_check_frame_num, [18] highlight_lumi_th,
	 * [19] highlight_blk_cnt_max, [21] lock_time_ms.
	 */
	day_cnt = 0;
	for (i = 0; i < (unsigned int)g_soft_ps_param[5]; i++) {
		ret = ak_vpss_get_ev(dev, &ev);
		if (ret != 0) {
			ak_print(10, 1, "[%s:%d] can not get ev!\n", __func__,
				 0x69c);
			return ret;
		}
		ret = ak_vpss_get_blk_lumi(dev, &blk_lumi);
		if (ret != 0) {
			ak_print(10, 1, "[%s:%d] can not get blk  lumi !\n",
				 __func__, 0x6a7);
			return ret;
		}

		/*
		 * Only the first 16 rows and columns of the 24x32 blocks are
		 * counted (suspected vendor bug).
		 */
		highlight_cnt = 0;
		for (row = 0; row < 16; row++) {
			for (col = 0; col < 16; col++) {
				if ((unsigned int)g_soft_ps_param[18] <
				    (unsigned int)blk_lumi.blk_lumi[row][col])
					highlight_cnt++;
			}
		}
		/* "hightlingt_cnt" is the vendor's spelling. */
		ak_print(10, 5, "[%s:%d] EV : %d, hightlingt_cnt : %d \n",
			 __func__, 0x6b4, ev, highlight_cnt);

		if (ev < (unsigned int)g_soft_ps_param[1] &&
		    highlight_cnt < (unsigned int)g_soft_ps_param[19]) {
			day_cnt++;
			ak_print(10, 5, "[%s:%d] day_cnt : %d \n", __func__,
				 0x6bc, day_cnt);
		}
		ak_sleep_ms(sleep_ms);
	}

	/*
	 * ctrl[2]: night lock held, ctrl[3]: night lock requested,
	 * ctrl[5]: cleared on unlock, ctrl[6]: EV saved for the lock,
	 * ctrl[7..8]: lock start time (struct ak_timeval).
	 */
	ctrl = &g_soft_ps_ctrl[dev * 9];
	if (ctrl[3] != 0) {
		ctrl[3] = 0;
		ctrl[2] = 1;
		ak_get_ostime((struct ak_timeval *)&ctrl[7]);
		ak_print(10, 3, "[%s:%d] start lock in night...\n", __func__,
			 0x6ca);
	}

	if (day_cnt != (unsigned int)g_soft_ps_param[5]) {
		*new_ir_level = 1;
		return 0;
	}

	if (ctrl[2] == 0) {
		*new_ir_level = 0;
	} else {
		ak_get_ostime(&cur_time);
		diff_time = ak_diff_ms_time(&cur_time,
					    (struct ak_timeval *)&ctrl[7]);
		ak_print(10, 4, "[%s:%d] diff_time : %lu.\n", __func__, 0x6dd,
			 diff_time);
		if (ctrl[6] == 0)
			ctrl[6] = ev;

		if (diff_time >= (unsigned int)g_soft_ps_param[21]) {
			ak_print(10, 4, "[%s:%d] unlock by time.\n", __func__,
				 0x6e7);
			ctrl[2] = 0;
			ctrl[5] = 0;
			*new_ir_level = 0;
		} else {
			/* Unlock when EV moved by 10% or more. */
			lock_ev = ctrl[6];
			if ((unsigned int)(abs((int)(lock_ev - ev)) * 100) /
			    lock_ev >= 10) {
				ak_print(10, 4, "[%s:%d] unlock by EV.\n",
					 __func__, 0x6f1);
				ctrl[2] = 0;
				ctrl[5] = 0;
				*new_ir_level = 0;
			} else {
				ak_print(10, 5,
					 "[%s:%d] locking in night...\n",
					 __func__, 0x6fb);
				*new_ir_level = 1;
			}
		}
	}

	ctrl[6] = ev;
	return 0;
}

int ak_vpss_get_soft_wh_level(int dev, int pre_ir_level, int *new_ir_level)
{
	int *ctrl;
	int ret;

	(void)&auto_day_night_threshold; /* stock anchors the .bss accesses here */

	if ((unsigned int)dev > 3) {
		ak_print(10, 1, "[%s:%d] dev:%d error!\n", __func__, 0x82c, dev);
		return 0x101;
	}
	if (new_ir_level == NULL) {
		ak_print(10, 1, "[%s:%d] new_level is null!\n", __func__,
			 0x832);
		return 0x100;
	}
	if (g_soft_ps_init_flag == 0) {
		ak_print(10, 1,
			 "[%s:%d] not init,set ak_vpss_set_soft_wh_param first! \n",
			 __func__, 0x83c);
		return 0x105;
	}
	if ((unsigned int)pre_ir_level > 1) {
		ak_print(10, 1, "[%s:%d] wrong input parameter\n", __func__,
			 0x842);
		return 0x101;
	}

	ak_print(10, 5, "[%s:%d] wait_exp_stable!\n", __func__, 0x849);
	/* [6] exp_stable_check_frame_num, [7] stable_wait_timeout_ms */
	ret = ak_vpss_wait_exp_stable(dev, g_soft_ps_param[6],
				      g_soft_ps_param[7]);
	/* Logged whether or not the wait succeeded. */
	ak_print(10, 5, "[%s:%d] wait_exp_stable is stable!\n", __func__,
		 0x84b);
	if (ret != 0) {
		ak_print(10, 1, "[%s:%d] exp stable error!\n", __func__, 0x84f);
		return ret;
	}

	if (pre_ir_level == 0)
		ret = day_mode_check(dev, new_ir_level);
	else
		ret = white_led_night_mode_check(dev, new_ir_level);

	/* *new_ir_level is read even if the check failed. */
	if (pre_ir_level != *new_ir_level) {
		ctrl = &g_soft_ps_ctrl[dev * 9];
		ctrl[5]++;
		ak_print(10, 5, "[%s:%d] cnt = %d!\n", __func__, 0x866,
			 ctrl[5]);
	}
	return ret;
}

/*
 * Weighted white balance distance, computed from colour temperature entry 9
 * of the AWB statistics. The offsets and gains are scaled by 1/1024.
 */
int ak_vpss_get_rgb_dis(int dev, unsigned int gain_r, int offset_r,
			unsigned int gain_b, int offset_b, int *dis)
{
	struct vpss_isp_awb_stat_info stat;
	double r, g, b;
	double diff_rb, diff_rg, diff_gb;
	double err_r, err_b;

	memset(&stat, 0, sizeof(stat));

	if ((unsigned int)dev > 3) {
		ak_print(10, 1, "[%s:%d] dev:%d error!\n", __func__, 0x8c2,
			 dev);
		return 0x101;
	}
	if (dis == NULL) {
		ak_print(10, 1, "[%s:%d] dis is NULL\n", __func__, 0x8c8);
		return 0x100;
	}
	if (gain_r == 0) {
		ak_print(10, 1, "[%s:%d] gain_r is 0\n", __func__, 0x8ce);
		return 0x101;
	}
	if (gain_b == 0) {
		ak_print(10, 1, "[%s:%d] gain_b is 0\n", __func__, 0x8d4);
		return 0x101;
	}
	if (ak_vpss_get_awb_stat_info(dev, &stat) != 0) {
		ak_print(10, 1, "[%s:%d] can not get awb stat info!\n",
			 __func__, 0x8df);
		return 0x109;
	}

	if (stat.total_cnt[9] != 0) {
		r = (double)stat.total_R[9] / (double)stat.total_cnt[9];
		g = (double)stat.total_G[9] / (double)stat.total_cnt[9];
		b = (double)stat.total_B[9] / (double)stat.total_cnt[9];
	} else {
		r = 1.0;
		g = 1.0;
		b = 1.0;
	}

	diff_rb = r >= b ? r - b : b - r;
	diff_rg = r >= g ? r - g : g - r;
	diff_gb = g <= b ? b - g : g - b;

	err_r = diff_rg - offset_r * (1.0 / 1024);
	err_r = err_r >= 0 ? err_r : -err_r;
	err_b = diff_gb - offset_b * (1.0 / 1024);
	err_b = err_b >= 0 ? err_b : -err_b;

	*dis = (int)((diff_rb + err_r * gain_r * (1.0 / 1024) +
		      err_b * gain_b * (1.0 / 1024)) * 100.0);

	ak_print(10, 5, "[%s:%d] dis : %d!\n", __func__, 0x91f, *dis);
	return 0;
}

/*
 * Night-mode check. Samples EV and either the AWB colour distance or, with
 * blk_check_flag set, the non-infrared block ratio once per frame for
 * night_check_frame_num frames. *new_ir_level is set to 1 (night) unless every
 * sample counted as day, and stays 1 while the night lock is held.
 */
int night_mode_check(int dev, int *new_ir_level)
{
	unsigned int ev = 0;
	int fps;
	int dis;
	unsigned int non_infrared_ratio;
	struct ak_timeval cur_time;
	struct ak_non_infrared_ratio_attr nir_attr;
	int sleep_ms;
	unsigned int i;
	unsigned int day_cnt;
	unsigned long diff_time;
	unsigned int lock_ev;
	int *ctrl;
	int ret;

	fps = 0;
	dis = 0;
	non_infrared_ratio = 0;
	memset(&nir_attr, 0, sizeof(nir_attr));
	cur_time.sec = 0;
	cur_time.usec = 0;

	(void)&auto_day_night_threshold; /* stock anchors the .bss accesses here */

	if ((unsigned int)dev > 3) {
		ak_print(10, 1, "[%s:%d] dev:%d error!\n", __func__, 0x5c8, dev);
		return 0x101;
	}
	if (new_ir_level == NULL) {
		ak_print(10, 1, "[%s:%d] new_ir_level is NULL\n", __func__,
			 0x5ce);
		return 0x100;
	}

	ak_vpss_get_sensor_fps(dev, &fps);
	if (fps == 0) {
		sleep_ms = 100;
		fps = 10;
	} else {
		sleep_ms = 1000 / fps;
	}

	/*
	 * g_soft_ps_param words: [1] night_to_day_lum, [3] awb_night_dis_max,
	 * [5] night_check_frame_num, [8] gain_r, [9] offset_r, [10] gain_b,
	 * [11] offset_b, [12] gain_rb, [13] offset_rb, [14] blk_check_flag,
	 * [15] low_lumi_th, [16] high_lumi_th, [17] non_infrared_ratio_th,
	 * [21] lock_time_ms, [22] revised_dis_max_ratio.
	 */
	day_cnt = 0;
	for (i = 0; i < (unsigned int)g_soft_ps_param[5]; i++) {
		ret = ak_vpss_get_ev(dev, &ev);
		if (ret != 0) {
			ak_print(10, 1, "[%s:%d] can not get ev!\n", __func__,
				 0x5e2);
			return ret;
		}

		if (g_soft_ps_param[14] == 0) {
			ret = ak_vpss_get_rgb_dis(dev, g_soft_ps_param[8],
						  g_soft_ps_param[9],
						  g_soft_ps_param[10],
						  g_soft_ps_param[11], &dis);
			if (ret != 0) {
				ak_print(10, 1,
					 "[%s:%d] can not get rgb dis!\n",
					 __func__, 0x5f1);
				return ret;
			}
			ak_print(10, 5, "[%s:%d] EV : %d, dis : %d!\n",
				 __func__, 0x5f5, ev, dis);
			if (ev < (unsigned int)g_soft_ps_param[1] &&
			    (unsigned int)g_soft_ps_param[3] <
			    (unsigned int)dis) {
				day_cnt++;
				ak_print(10, 5, "[%s:%d] day_cnt : %d!\n",
					 __func__, 0x5fd, day_cnt);
			}
		} else {
			nir_attr.awb_night_dis_max = g_soft_ps_param[3];
			nir_attr.gain_r = g_soft_ps_param[8];
			nir_attr.offset_r = g_soft_ps_param[9];
			nir_attr.gain_b = g_soft_ps_param[10];
			nir_attr.offset_b = g_soft_ps_param[11];
			nir_attr.gain_rb = g_soft_ps_param[12];
			nir_attr.offset_rb = g_soft_ps_param[13];
			nir_attr.low_lumi_th = g_soft_ps_param[15];
			nir_attr.high_lumi_th = g_soft_ps_param[16];
			nir_attr.non_infrared_ratio_th = g_soft_ps_param[17];
			nir_attr.revised_dis_max_ratio = g_soft_ps_param[22];

			ret = ak_vpss_get_non_infrared_ratio(dev, &nir_attr,
					&non_infrared_ratio);
			if (ret != 0) {
				ak_print(10, 1,
					 "[%s:%d] can not get non_infrared_ratio!\n",
					 __func__, 0x612);
				return ret;
			}
			ak_print(10, 5,
				 "[%s:%d] EV : %d, non_infrared_ratio : %d!\n",
				 __func__, 0x616, ev, non_infrared_ratio);
			if (ev < (unsigned int)g_soft_ps_param[1] &&
			    nir_attr.non_infrared_ratio_th <
			    non_infrared_ratio) {
				day_cnt++;
				ak_print(10, 5, "[%s:%d] day_cnt : %d!\n",
					 __func__, 0x61e, day_cnt);
			}
		}
		ak_sleep_ms(sleep_ms);
	}

	/*
	 * ctrl[2]: night lock held, ctrl[3]: night lock requested,
	 * ctrl[5]: cleared on unlock, ctrl[6]: EV saved for the lock,
	 * ctrl[7..8]: lock start time (struct ak_timeval).
	 */
	ctrl = &g_soft_ps_ctrl[dev * 9];
	if (ctrl[3] != 0) {
		ctrl[3] = 0;
		ctrl[2] = 1;
		ak_get_ostime((struct ak_timeval *)&ctrl[7]);
		ak_print(10, 3, "[%s:%d] start lock in night...\n", __func__,
			 0x62d);
	}

	if (day_cnt != (unsigned int)g_soft_ps_param[5]) {
		*new_ir_level = 1;
		return 0;
	}

	if (ctrl[2] == 0) {
		*new_ir_level = 0;
	} else {
		ak_get_ostime(&cur_time);
		diff_time = ak_diff_ms_time(&cur_time,
					    (struct ak_timeval *)&ctrl[7]);
		ak_print(10, 4, "[%s:%d] diff_time : %lu.\n", __func__, 0x640,
			 diff_time);
		if (ctrl[6] == 0)
			ctrl[6] = ev;

		if (diff_time >= (unsigned int)g_soft_ps_param[21]) {
			ak_print(10, 4, "[%s:%d] unlock by time.\n", __func__,
				 0x64a);
			ctrl[2] = 0;
			ctrl[5] = 0;
			*new_ir_level = 0;
		} else {
			/* Unlock when EV moved by 10% or more. */
			lock_ev = ctrl[6];
			if ((unsigned int)(abs((int)(lock_ev - ev)) * 100) /
			    lock_ev >= 10) {
				ak_print(10, 4, "[%s:%d] unlock by EV.\n",
					 __func__, 0x654);
				ctrl[2] = 0;
				ctrl[5] = 0;
				*new_ir_level = 0;
			} else {
				ak_print(10, 5,
					 "[%s:%d] locking in night...\n",
					 __func__, 0x65e);
				*new_ir_level = 1;
			}
		}
	}

	ctrl[6] = ev;
	return 0;
}

int ak_vpss_get_soft_ps_level(int dev, int pre_ir_level, int *new_ir_level)
{
	int *ctrl;
	int ret;

	(void)&auto_day_night_threshold; /* stock anchors the .bss accesses here */

	if ((unsigned int)dev > 3) {
		ak_print(10, 1, "[%s:%d] dev:%d error!\n", __func__, 0x7df, dev);
		return 0x101;
	}
	if (new_ir_level == NULL) {
		ak_print(10, 1, "[%s:%d] new_level is null!\n", __func__,
			 0x7e5);
		return 0x100;
	}
	if (g_soft_ps_init_flag == 0) {
		ak_print(10, 1,
			 "[%s:%d] not init,set ak_vpss_set_soft_ps_param first! \n",
			 __func__, 0x7ef);
		return 0x105;
	}
	if ((unsigned int)pre_ir_level > 1) {
		ak_print(10, 1, "[%s:%d] wrong input parameter\n", __func__,
			 0x7f5);
		return 0x101;
	}

	ak_print(10, 5, "[%s:%d] wait_exp_stable!\n", __func__, 0x7fc);
	/* [6] exp_stable_check_frame_num, [7] stable_wait_timeout_ms */
	ret = ak_vpss_wait_exp_stable(dev, g_soft_ps_param[6],
				      g_soft_ps_param[7]);
	ak_print(10, 5, "[%s:%d] wait_exp_stable is over!\n", __func__, 0x7fe);
	if (ret != 0) {
		/* Level 5 here, not the error level. */
		ak_print(10, 5, "[%s:%d] exp stable error!\n", __func__, 0x802);
		return ret;
	}

	if (pre_ir_level == 0)
		ret = day_mode_check(dev, new_ir_level);
	else
		ret = night_mode_check(dev, new_ir_level);

	/* *new_ir_level is read even if the check failed. */
	if (pre_ir_level != *new_ir_level) {
		ctrl = &g_soft_ps_ctrl[dev * 9];
		ctrl[5]++;
		ak_print(10, 5, "[%s:%d] cnt = %d!\n", __func__, 0x819,
			 ctrl[5]);
	}
	return ret;
}

