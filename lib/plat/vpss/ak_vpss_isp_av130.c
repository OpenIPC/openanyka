// SPDX-License-Identifier: MIT
/* libplat_vpss/ak_vpss_isp_av130.c: reconstructed from the machine code of Anyka's AK3918AV130
 * libplat_vpss, which is published without its source.
 */
#include "ak_thread.h"
#include "ak_vpss.h"
#include <string.h>
#include "ak_log.h"
#include <stdio.h>
#include "ak_common.h"
#include "ak_dbg.h"
#include <stddef.h>
#include "ak_mem.h"
#include <stdint.h>
#include "ak_vi.h"
#include <math.h>

/* An inline comparison in stock (__aeabi_dcmpge), unlike the fabs() call. */
#define ABS(x)	((x) >= 0 ? (x) : -(x))

static int ak_vpss_get_awb_stat_info_00010000(int dev, struct vpss_isp_awb_stat_info *awb_stat_info);
int isp_open(int dev);
int isp_close(int dev);
int isp_match_sensor_cfgfile(int dev, const char *path, int mode);
int isp_switch(int dev, int mode);
int isp_set_main_mask_area(int dev, const struct vpss_mask_area_info *area);
int isp_get_main_mask_area(int dev, struct vpss_mask_area_info *area);
int isp_set_sub_mask_area(int dev, const void *mask_area);
int isp_get_sub_mask_area(int dev, void *mask_area);
int isp_set_mask_color(int dev, void *yuv_color);
int isp_get_mask_color(int dev, void *dst);
int isp_set_draw_color_table(int dev, const void *draw_color_table);
int isp_set_main_draw_param(int dev, void *param);
int isp_set_sub_draw_param(int dev, void *param);
int ak_vpss_mask_set_area(int dev, const struct vpss_mask_area_info *area);
int ak_vpss_mask_get_area(int dev, struct vpss_mask_area_info *area);
int ak_vpss_mask_set_color(int dev, const struct vpss_mask_color_info *color);
int ak_vpss_mask_get_color(int dev, struct vpss_mask_color_info *color);
int ak_vpss_md_get_stat(int dev, struct vpss_md_info *md);
int ak_vpss_od_get(int dev, struct vpss_od_info *od);
int ak_vpss_af_get_stat(int dev, struct vpss_af_stat_info *af_stat);
int ak_vpss_af_set_attr(int dev, struct vpss_af_attr *af_attr);
int ak_vpss_af_get_attr(int dev, struct vpss_af_attr *af_attr);
int ak_vpss_get_ae_run_info(int dev, struct vpss_isp_ae_run_info *ae_run_info);
int ak_vpss_set_ae_init_info(int dev, struct vpss_isp_ae_init_info *ae_init_info);
int ak_vpss_get_sensor_ae_info(int dev, struct vpss_isp_ae_init_info *ae_init_info);
int ak_vpss_get_ae_attr(int dev, struct vpss_isp_ae_attr *ae_attr);
int ak_vpss_set_ae_attr(int dev, const struct vpss_isp_ae_attr *ae_attr);
int ak_vpss_set_ae_convergence_rate(int dev, unsigned long value);
int ak_vpss_get_ae_convergence_rate(int dev, unsigned long *value);
int ak_vpss_check_ae_stable(int dev, int *stable);
int ak_vpss_get_me_attr(int dev, struct vpss_isp_me_attr *me_attr);
int ak_vpss_set_me_attr(int dev, const struct vpss_isp_me_attr *me_attr);
int ak_vpss_set_ae_suspend(int dev, int ae_suspend_flag);
int ak_vpss_get_awb_stat_info(int dev, struct vpss_isp_awb_stat_info *awb_stat_info);
int ak_vpss_get_wdr_attr(int dev, struct vpss_wdr_attr *p_wdr);
int check_wdr_params(struct vpss_isp_wdr *attr, int group_id);
int ak_vpss_set_wdr_attr(int dev, struct vpss_wdr_attr *p_wdr);
int ak_vpss_get_weight_attr(int dev, struct vpss_isp_weight_attr *weight_attr);
int ak_vpss_set_weight_attr(int dev, struct vpss_isp_weight_attr *weight_attr);
int ak_vpss_get_rgb_average(int dev, unsigned int *r_avr, unsigned int *g_avr, unsigned int *b_avr);
int ak_vpss_get_wb_type(int dev, struct vpss_isp_wb_type_attr *wb_type);
int ak_vpss_set_wb_type(int dev, const struct vpss_isp_wb_type_attr *wb_type);
int ak_vpss_get_3d_nr_attr(int dev, struct vpss_isp_3d_nr_attr *nr_3d_attr);
int check_3dnr_params(const struct vpss_isp_3d_nr *attr, unsigned int group_id);
int ak_vpss_set_3d_nr_attr(int dev, const struct vpss_isp_3d_nr_attr *nr_3d_attr);
int ak_vpss_get_3dnr_rc_all(int dev, struct ak_vpss_3d_nr_rc *rc_all);
int ak_vpss_set_3dnr_rc(int dev, enum vpss_isp_grp grp, struct vpss_isp_3d_nr_rc *rc);
int ak_vpss_get_mwb_attr(int dev, struct vpss_isp_mwb_attr *mwb_attr);
int ak_vpss_set_mwb_attr(int dev, const struct vpss_isp_mwb_attr *mwb_attr);
int ak_vpss_get_awb_attr(int dev, struct vpss_isp_awb_attr *awb_attr);
int ak_vpss_set_awb_attr(int dev, const struct vpss_isp_awb_attr *awb_attr);
int ak_vpss_get_exp_type(int dev, struct vpss_isp_exp_type *exp_type);
int ak_vpss_set_exp_type(int dev, const struct vpss_isp_exp_type *exp_type);
int ak_vpss_get_sensor_reg(int dev, struct vpss_isp_sensor_reg_info *sensor_reg_info);
int ak_vpss_get_lsc_attr(int dev, struct vpss_lsc_attr *lsc);
int ak_vpss_set_lsc_attr(int dev, const struct vpss_lsc_attr *lsc);
int ak_vpss_get_ex_zweight_attr(int dev, struct vpss_isp_ex_zweight_attr *ex_zweight);
int ak_vpss_set_ex_zweight_attr(int dev, struct vpss_isp_ex_zweight_attr *ex_zweight);
int ak_vpss_set_yuv_effect_attr(int dev, const struct vpss_yuv_effect_attr *yuv_effect);
int ak_vpss_get_yuv_effect_attr(int dev, struct vpss_yuv_effect_attr *yuv_effect);
int ak_vpss_set_rgb_gamma_attr(int dev, const struct vpss_rgb_gamma_attr *rgb_gamma);
int ak_vpss_get_rgb_gamma_attr(int dev, struct vpss_rgb_gamma_attr *rgb_gamma);
int ak_vpss_set_raw_lut_attr(int dev, struct vpss_raw_lut_attr *raw_lut);
int ak_vpss_get_raw_lut_attr(int dev, struct vpss_raw_lut_attr *raw_lut);
int ak_vpss_set_contrast_attr(int dev, const struct vpss_contrast_attr *contrast);
int ak_vpss_get_contrast_attr(int dev, struct vpss_contrast_attr *contrast);
int check_lce_params(struct vpss_lce *attr, int group_id);
int ak_vpss_set_lce_attr(int dev, const struct vpss_lce_attr *lce);
int ak_vpss_get_lce_attr(int dev, struct vpss_lce_attr *lce);
int ak_vpss_set_y_gamma_attr(int dev, const struct vpss_y_gamma_attr *y_gamma);
int ak_vpss_get_y_gamma_attr(int dev, struct vpss_y_gamma_attr *y_gamma);
int ak_vpss_set_ccm_attr(int dev, struct vpss_ccm_attr *ccm_attr);
int ak_vpss_get_ccm_attr(int dev, struct vpss_ccm_attr *ccm_attr);
int ak_vpss_set_hue_attr(int dev, struct vpss_hue_attr *hue_attr);
int ak_vpss_get_hue_attr(int dev, struct vpss_hue_attr *hue_attr);
int ak_vpss_set_gb_attr(int dev, struct vpss_gb_attr *gb_attr);
int ak_vpss_get_gb_attr(int dev, struct vpss_gb_attr *gb_attr);
int ak_vpss_set_ddpc_attr(int dev, struct vpss_ddpc_attr *ddpc_attr);
int ak_vpss_get_ddpc_attr(int dev, struct vpss_ddpc_attr *ddpc_attr);
int ak_vpss_set_nr1_attr(int dev, struct vpss_nr1_attr *nr1_attr);
int ak_vpss_get_nr1_attr(int dev, struct vpss_nr1_attr *nr1_attr);
int ak_vpss_set_nr2_attr(int dev, struct vpss_nr2_attr *nr2_attr);
int ak_vpss_get_nr2_attr(int dev, struct vpss_nr2_attr *nr2_attr);
int ak_vpss_set_uvnr_attr(int dev, struct vpss_uvnr_attr *uvnr_attr);
int ak_vpss_get_uvnr_attr(int dev, struct vpss_uvnr_attr *uvnr_attr);
int ak_vpss_set_sharp_attr(int dev, struct vpss_sharp_attr *sharp_attr);
int ak_vpss_get_sharp_attr(int dev, struct vpss_sharp_attr *sharp_attr);
int ak_vpss_set_fcs_attr(int dev, struct vpss_fcs_attr *fcs_attr);
int ak_vpss_get_fcs_attr(int dev, struct vpss_fcs_attr *fcs_attr);
int ak_vpss_set_saturation_attr(int dev, struct vpss_saturation_attr *sat_attr);
int ak_vpss_get_saturation_attr(int dev, struct vpss_saturation_attr *sat_attr);
int ak_vpss_set_sharp_reduce_factor(int dev, struct vpss_sharp_reduce_factor_attr *attr);
int ak_vpss_get_sharp_reduce_factor(int dev, struct vpss_sharp_reduce_factor_attr *attr);
int ak_vpss_get_3d_nr_ref_size_stat(int dev, struct vpss_3d_nr_ref_size_stat_info *ref_size);
int ak_vpss_get_blk_lumi(int dev, struct vpss_blk_lumi_attr *blk_lumi);
int ak_vpss_get_non_infrared_ratio(int dev, struct ak_non_infrared_ratio_attr *nir_attr, unsigned int *pnon_infrared_ratio);
int ak_vpss_set_fps_level(int dev, struct vpss_fps_level *fps_level);
int ak_vpss_get_fps_level(int dev, struct vpss_fps_level *fps_level);

extern int Ak_ISP_get_awb_stat_info(int arg1, void *arg2);
extern int Ak_ISP_get_awb_run_info(int arg1, void *arg2);
static int open_flag[4];
static ak_mutex_t cfglock[4];
extern int isp_dev_open(int dev);
extern const char *AK_ISP_get_version(void);
extern int isp_dev_close(int dev);
extern int isp_module_deinit(int dev);
static char mode_str[5][32];
extern int isp_open(int dev);
extern int isp_close(int dev);
extern void isp_cfg_file_set_path(int dev, const char *path);
extern int isp_cfg_file_load(int dev, unsigned int mode, void *data,
			     unsigned int *size);
extern int isp_module_init(int dev, void *cfgbuf, unsigned int size);
extern int isp_switch_mode(int dev, void *data, int size);
extern int AK_ISP_set_main_chan_mask_area(int index, void *arg);
extern int AK_ISP_get_main_chan_mask_area(int index, void *arg);
extern int AK_ISP_set_sub_chan_mask_area(int index, void *arg);
extern int AK_ISP_get_sub_chan_mask_area(int index, void *arg);
extern int Ak_ISP_Set_User_Params(int index, void *arg);
extern int AK_ISP_set_main_mask_color(int index, void *arg);
extern int AK_ISP_set_sub_mask_color(int index, void *arg);
static unsigned char g_mask_color[40];
extern int AK_ISP_set_main_chan_draw_area(int index, void *arg);
extern int AK_ISP_set_main_chan_draw_info(int index, void *arg);
extern int AK_ISP_set_sub_chan_draw_area(int index, void *arg);
extern int AK_ISP_set_sub_chan_draw_info(int index, void *arg);
extern int isp_set_main_mask_area(int dev,
				  const struct vpss_mask_area_info *area);
extern int isp_set_sub_mask_area(int dev, const void *mask_area);
static struct vpss_mask_area_info g_mask_area[4];
extern int isp_set_mask_color(int dev, void *yuv_color);
extern int isp_get_mask_color(int dev, void *dst);
extern int isp_get_statinfo(int dev, int type, void *out, int *len);
extern int AK_ISP_set_af_attr(int arg1, void *arg2);
extern int AK_ISP_get_af_attr(int arg1, void *arg2);
extern int AK_ISP_get_ae_run_info(int index, void *arg);
extern int AK_ISP_set_ae_init_info(int index, void *arg);
extern int AK_ISP_get_sensor_ae_info(int index, void *arg);
extern int AK_ISP_get_exposure_attr(int index, void *arg);
extern int AK_ISP_set_exposure_attr(int index, void *arg);
extern struct vpss_isp_ae_attr g_ae_attr[4];
extern int g_ae_init[4];
extern int Ak_ISP_Set_Ae_Suspend(int index, int flag);
static int ak_vpss_get_awb_stat_info_00010000(int dev,
		struct vpss_isp_awb_stat_info *awb_stat_info);
extern int AK_ISP_get_wdr_attr(int index, void *arg);
extern int AK_ISP_set_wdr_attr(int index, void *arg);
extern int check_wdr_params(struct vpss_isp_wdr *attr, int group_id);
extern unsigned char g_wdr_attr[];
extern int g_wdr_init[4];
extern int AK_ISP_get_wb_attr(int index, void *arg);
extern int AK_ISP_set_wb_attr(int index, void *arg);
extern int AK_ISP_get_3d_nr_attr(int index, void *arg);
extern int AK_ISP_set_3d_nr_attr(int index, void *arg);
extern int check_3dnr_params(const struct vpss_isp_3d_nr *attr,
			     unsigned int group_id);
extern int isp_get_3dnr_rc(int dev, struct ak_vpss_3d_nr_rc *rc);
extern int isp_set_3dnr_rc(int dev, struct ak_vpss_3d_nr_rc *rc);
extern int Ak_ISP_Sensor_Get_Reg(int index, void *arg);
extern int AK_ISP_get_lsc_attr(int index, void *arg);
extern int AK_ISP_set_lsc_attr(int index, void *arg);
extern int AK_ISP_get_ex_zweight_attr(int index, void *arg);
extern int AK_ISP_set_ex_zweight_attr(int index, void *arg);
extern int AK_ISP_set_effect_attr(int index, void *arg);
extern struct vpss_yuv_effect_attr g_yuv_effect_attr[4];
extern int g_yuv_effect_init[4];
extern int AK_ISP_get_effect_attr(int index, void *arg);
extern int AK_ISP_set_rgb_gamma_attr(int index, void *arg);
extern int AK_ISP_get_rgb_gamma_attr(int index, void *arg);
extern int AK_ISP_set_raw_lut_attr(int index, void *arg);
extern int AK_ISP_get_raw_lut_attr(int index, void *arg);
extern int AK_ISP_set_contrast_attr(int index, void *arg);
extern int AK_ISP_get_contrast_attr(int index, void *arg);
extern int AK_ISP_set_lce_attr(int index, void *arg);
extern int check_lce_params(struct vpss_lce *attr, int group_id);
extern int AK_ISP_get_lce_attr(int index, void *arg);
extern int AK_ISP_set_Y_gamma_attr(int index, void *arg);
extern int AK_ISP_get_Y_gamma_attr(int index, void *arg);
extern int AK_ISP_set_ccm_attr(int index, void *arg);
extern int AK_ISP_get_ccm_attr(int index, void *arg);
extern int AK_ISP_set_hue_attr(int index, void *arg);
extern int AK_ISP_get_hue_attr(int index, void *arg);
extern int AK_ISP_set_gb_attr(int index, void *arg);
extern int AK_ISP_get_gb_attr(int index, void *arg);
extern int AK_ISP_set_dpc_attr(int index, void *arg);
extern int AK_ISP_get_dpc_attr(int index, void *arg);
extern int AK_ISP_set_nr1_attr(int index, void *arg);
extern int AK_ISP_get_nr1_attr(int index, void *arg);
extern int AK_ISP_set_nr2_attr(int index, void *arg);
extern int AK_ISP_get_nr2_attr(int index, void *arg);
extern int AK_ISP_set_uvnr_attr(int index, void *arg);
extern int AK_ISP_get_uvnr_attr(int index, void *arg);
extern int AK_ISP_set_sharp_attr(int index, void *arg);
extern int AK_ISP_get_sharp_attr(int index, void *arg);
extern int AK_ISP_set_fcs_attr(int index, void *arg);
extern int AK_ISP_get_fcs_attr(int index, void *arg);
extern int AK_ISP_set_saturation_attr(int index, void *arg);
extern int AK_ISP_get_saturation_attr(int index, void *arg);
extern int AK_ISP_get_3d_nr_ref_size_stat_info(int index, void *arg);
extern ak_mutex_t fps_switch_lock[4];
extern int isp_set_attr(int index, unsigned int id, void *attr, size_t size);
extern int init_fps_info(int dev);
extern void set_exptimemax_by_curfps(int dev);
extern int fps_cfg[4][14];

/* SDK ak_vpss_isp_av130.o .data: mode names, indexed by mode. */
static char mode_str[5][32] __attribute__((aligned(4))) = {
	"day", "night", "usr_define_1", "usr_define_2", "usr_define_3",
};
/* SDK ak_vpss_isp_av130.o .bss, in stock order; one entry per device. */
static int open_flag[4];
static ak_mutex_t cfglock[4];
static unsigned char g_mask_color[40] __attribute__((aligned(4)));
/* 10 bytes per device */
static struct vpss_mask_area_info g_mask_area[4];

/* Compiler clone: ak_vpss_get_awb_stat_info.part.4 (__func__ is the parent). */
static int ak_vpss_get_awb_stat_info_00010000(int dev,
		struct vpss_isp_awb_stat_info *awb_stat_info)
{
	/* Driver payload: everything in the public struct before run_info. */
	unsigned char stat_info[0x24a0];
	/* The driver fills 0x40 bytes; only the public run_info is copied out. */
	unsigned char run_info[0x40];

	memset(stat_info, 0, sizeof(stat_info));
	if (Ak_ISP_get_awb_stat_info(dev, stat_info) != 0) {
		ak_print(10, 1, "[%s:%d] get awb_stat_info failed.\n",
			 "ak_vpss_get_awb_stat_info", 0x801);
		return 0x109;
	}
	memcpy(awb_stat_info, stat_info, sizeof(stat_info));

	memset(run_info, 0, sizeof(run_info));
	if (Ak_ISP_get_awb_run_info(dev, run_info) != 0) {
		ak_print(10, 1, "[%s:%d] get awb_run_info failed.\n",
			 "ak_vpss_get_awb_stat_info", 0x80c);
		return 0x109;
	}
	memcpy(&awb_stat_info->run_info, run_info,
	       sizeof(awb_stat_info->run_info));
	return 0;
}

int isp_open(int dev)
{
	char version[64];

	/*
	 * Vendor bug: only the upper bound is checked (signed bgt). A negative dev
	 * passes this test and indexes open_flag[] and cfglock[] out of range.
	 */
	if (dev > 3) {
		ak_print(10, 1, "[%s:%d] dev:%d error!\n", __func__, 0x3b, dev);
		return -1;
	}
	if (open_flag[dev] == 1) {
		ak_print(10, 4, "[%s:%d] dev:%d already opened!\n", __func__,
			 0x41, dev);
		return 0;
	}
	if (isp_dev_open(dev) != 0) {
		ak_print(10, 1, "[%s:%d] isp_dev_open dev %d failed!\n",
			 __func__, 0x48, dev);
		return -1;
	}

	ak_thread_mutex_init(&cfglock[dev], NULL);
	open_flag[dev] = 1;

	/* The buffer is cleared twice before the first use, as in the binary. */
	memset(version, 0, sizeof(version));
	memset(version, 0, sizeof(version));
	snprintf(version, sizeof(version), "vpss_version=%s",
		 ak_vpss_get_version());
	ak_debug_info(MODULE_ID_VPSS, DBG_TYPE_STAT, version);

	memset(version, 0, sizeof(version));
	snprintf(version, sizeof(version), "ispsdk_version=%s",
		 AK_ISP_get_version());
	ak_debug_info(MODULE_ID_VPSS, DBG_TYPE_STAT, version);
	return 0;
}

int isp_close(int dev)
{
	/*
	 * Vendor bug: only the upper bound is checked (signed bgt). A negative dev
	 * passes this test and indexes open_flag[] and cfglock[] out of range.
	 */
	if (dev > 3) {
		ak_print(10, 1, "[%s:%d] dev:%d error!\n", __func__, 0x69, dev);
		return -1;
	}
	if (open_flag[dev] == 0) {
		ak_print(10, 1, "[%s:%d] dev:%d is not opened!\n", __func__, 0x6f, dev);
		return -1;
	}
	isp_dev_close(dev);
	ak_thread_mutex_destroy(&cfglock[dev]);
	isp_module_deinit(dev);
	open_flag[dev] = 0;
	return 0;
}

int isp_match_sensor_cfgfile(int dev, const char *path, int mode)
{
	char stat[64];
	void *cfg_data;
	unsigned int size = 0x7d000;

	/*
	 * Vendor bug: only the upper bound is checked (signed bgt), so a
	 * negative dev is not rejected here.
	 */
	if (dev > 3) {
		ak_print(10, 1, "[%s:%d] dev:%d error!\n", __func__, 0x8d, dev);
		return 0x101;
	}
	if (path == NULL) {
		ak_print(10, 1, "[%s:%d] invalid argument\n", __func__, 0x93);
		return 0x100;
	}
	if (isp_open(dev) != 0) {
		ak_print(10, 1, "[%s:%d] isp_open dev %d failed!\n", __func__,
			 0x9a, dev);
		return 0x107;
	}

	cfg_data = ak_mem_alloc(MODULE_ID_VPSS, 0x7d000);
	if (cfg_data == NULL) {
		isp_close(dev);
		ak_print(10, 1, "[%s:%d] calloc failed, size: %d\n", __func__,
			 0xa2, 0x7d000);
		return 0x102;
	}

	isp_cfg_file_set_path(dev, path);
	if (isp_cfg_file_load(dev, mode, cfg_data, &size) != 0) {
		isp_close(dev);
		ak_mem_free(cfg_data);
		return 0x10f;
	}
	if (isp_module_init(dev, cfg_data, size) != 0) {
		isp_close(dev);
		ak_mem_free(cfg_data);
		return 0x108;
	}
	ak_mem_free(cfg_data);

	/* The buffer is cleared twice, as in the binary. */
	memset(stat, 0, sizeof(stat));
	memset(stat, 0, sizeof(stat));
	/* The binary always reports the first name, whatever mode was passed. */
	snprintf(stat, sizeof(stat), "mode=%s", mode_str[0]);
	ak_debug_info(MODULE_ID_VPSS, DBG_TYPE_STAT, stat);
	return 0;
}

int isp_switch(int dev, int mode)
{
	char stat[64];
	void *cfg_data;
	unsigned int size = 0x7d000;
	int ret;

	/*
	 * Vendor bug: only the upper bound is checked (signed bgt), so a
	 * negative dev indexes cfglock[] out of range.
	 */
	if (dev > 3) {
		ak_print(10, 1, "[%s:%d] dev:%d error!\n", __func__, 0xdf, dev);
		return 0x101;
	}
	if ((unsigned int)mode > 4) {
		ak_print(10, 1, "[%s:%d] mode err:%d\n", __func__, 0xe5, mode);
		return 0x101;
	}

	cfg_data = ak_mem_alloc(MODULE_ID_VPSS, 0x7d000);
	if (cfg_data == NULL) {
		ak_print(10, 1, "[%s:%d] calloc cfg_data failed\n", __func__,
			 0xed);
		return 0x102;
	}
	ak_print(10, 4, "[%s:%d] switching isp mode -> %s\n", __func__, 0xf1,
		 mode_str[mode]);

	ak_thread_mutex_lock(&cfglock[dev]);
	if (isp_cfg_file_load(dev, mode, cfg_data, &size) < 0) {
		ak_print(10, 1, "[%s:%d] file load failed\n", __func__, 0xf7);
		ret = 0x10f;
	} else if (isp_switch_mode(dev, cfg_data, size) != 0) {
		/* The binary prints a constant -1, not the callee's result. */
		ak_print(10, 1, "[%s:%d] switch failed, ret: %d\n", __func__,
			 0xff, -1);
		ret = 0x10f;
	} else {
		/* The buffer is cleared twice, as in the binary. */
		memset(stat, 0, sizeof(stat));
		memset(stat, 0, sizeof(stat));
		snprintf(stat, sizeof(stat), "mode=%s", mode_str[mode]);
		ak_debug_info(MODULE_ID_VPSS, DBG_TYPE_STAT, stat);
		ret = 0;
	}
	ak_thread_mutex_unlock(&cfglock[dev]);
	ak_mem_free(cfg_data);
	return ret;
}

int isp_set_main_mask_area(int dev, const struct vpss_mask_area_info *area)
{
	unsigned char isp_attr[0xa0];
	int ret;

	if (dev > 3) {
		ak_print(10, 1, "[%s:%d] dev:%d error!\n", __func__, 0x12a, dev);
		return -1;
	}
	if (area == NULL)
		return -1;

	memset(isp_attr, 0, 0xa0);
	memcpy(isp_attr, area, 0x28);
	ret = AK_ISP_set_main_chan_mask_area(dev, isp_attr);
	return ret != 0 ? -1 : 0;
}

int isp_get_main_mask_area(int dev, struct vpss_mask_area_info *area)
{
	unsigned char isp_attr[0xa0];
	int ret;
	int rc;

	if (dev > 3) {
		ak_print(10, 1, "[%s:%d] dev:%d error!\n", __func__, 0x146, dev);
		return -1;
	}
	if (area == NULL)
		return -1;

	memset(isp_attr, 0, 0xa0);
	ret = AK_ISP_get_main_chan_mask_area(dev, isp_attr);
	rc = ret != 0 ? -1 : 0;
	/* Stock copies the 0x28 bytes out even when the ISP call failed. */
	memcpy(area, isp_attr, 0x28);
	return rc;
}

/*
 * Copies the 40-byte sub channel mask area into a zeroed 160-byte buffer and
 * passes that buffer to the driver. Returns 0 on success, -1 otherwise.
 *
 * The dev test is signed: a negative dev passes it, as in stock.
 */
int isp_set_sub_mask_area(int dev, const void *mask_area)
{
	unsigned char buf[0xa0];

	if (dev > 3) {
		ak_print(10, 1, "[%s:%d] dev:%d error!\n", __func__, 0x163, dev);
		return -1;
	}
	if (mask_area == NULL)
		return -1;

	memset(buf, 0, sizeof(buf));
	memcpy(buf, mask_area, 0x28);
	if (AK_ISP_set_sub_chan_mask_area(dev, buf) != 0)
		return -1;
	return 0;
}

/*
 * The driver fills a 160-byte buffer, of which only the first 40 bytes are
 * copied out. The copy happens even when the driver reports an error.
 * Returns 0 on success, -1 otherwise.
 *
 * The dev test is signed: a negative dev passes it, as in stock.
 */
int isp_get_sub_mask_area(int dev, void *mask_area)
{
	unsigned char buf[0xa0];
	int ret;

	if (dev > 3) {
		ak_print(10, 1, "[%s:%d] dev:%d error!\n", __func__, 0x17f, dev);
		return -1;
	}
	if (mask_area == NULL)
		return -1;

	memset(buf, 0, sizeof(buf));
	ret = AK_ISP_get_sub_chan_mask_area(dev, buf);
	memcpy(mask_area, buf, 0x28);
	return ret != 0 ? -1 : 0;
}

/* The colour fields of yuv_color hold Y, U and V instead of R, G and B. */
int isp_set_mask_color(int dev, void *yuv_color)
{
	const struct vpss_mask_color_info *color;
	/* struct isp_mask_draw_info of the driver headers. */
	struct {
		struct {
			unsigned char color_type;
			unsigned short fgc_cfg;
			unsigned short aux_cfg;
		} isp_mask_draw_config[16];
		struct vpss_mask_masic_attr mask_masic_attr;
		int draw_rect_frame_num;
	} draw;
	/* AK_ISP_USER_PARAM of the driver headers. */
	struct {
		int id;
		unsigned char data[128];
	} param;
	/*
	 * struct isp_osd_color_table_attr of the driver headers:
	 * osd_color_table[16], draw_color_table[3] at +0x40,
	 * mask_color_table at +0x4c, color_table_region at +0x50.
	 */
	uint32_t attr[0x54 / 4];
	int ret;
	int i;

	/* Signed compare: a negative dev gets through and indexes g_mask_color. */
	if (dev > 3) {
		ak_print(10, 1, "[%s:%d] dev:%d error!\n", __func__, 0x19c, dev);
		return -1;
	}
	if (yuv_color == NULL)
		return -1;
	color = yuv_color;

	memset(&draw, 0, sizeof(draw));
	if (color->color_type == 0) {
		for (i = 0; i < 4; i++) {
			draw.isp_mask_draw_config[i].color_type = 2;
			draw.isp_mask_draw_config[i].fgc_cfg = 19;
		}

		memset(&param, 0, sizeof(param));
		memset(attr, 0, sizeof(attr));
		attr[0x4c / 4] = (uint32_t)color->mk_alpha << 24 |
				 (uint32_t)color->r_mk_color << 16 |
				 (uint32_t)color->g_mk_color << 8 |
				 color->b_mk_color;
		attr[0x50 / 4] = 2;	/* COLOR_TABLE_MASK_REGION */
		param.id = 0x4005490a;	/* AK_ISP_USER_CID_SET_OSD_COLOR_TABLE_ATTR */
		memcpy(param.data, attr, sizeof(attr));
		if (Ak_ISP_Set_User_Params(dev, &param) != 0) {
			ak_print(10, 1,
				 "[%s:%d] dev %d, Ak_ISP_Set_User_Params error!\n",
				 __func__, 0x1c1, dev);
			return -1;
		}
	} else if (color->color_type == 1) {
		for (i = 0; i < 4; i++) {
			draw.isp_mask_draw_config[i].color_type = 1;
			draw.isp_mask_draw_config[i].fgc_cfg =
				color->mk_alpha <= 19 ? color->mk_alpha : 19;
		}
		draw.mask_masic_attr.mosai_size_hor =
			color->masic_attr.mosai_size_hor;
		draw.mask_masic_attr.mosai_size_vec =
			color->masic_attr.mosai_size_vec;
	} else {
		/* Only logged: the zeroed configuration is still applied. */
		ak_print(10, 1, "[%s:%d] p_mask->color_type:%d error!\n",
			 __func__, 0x1d6, color->color_type);
	}

	draw.draw_rect_frame_num = -1;
	ret = AK_ISP_set_main_mask_color(dev, &draw) != 0 ? -1 : 0;
	/* The sub channel result is ignored. */
	AK_ISP_set_sub_mask_color(dev, &draw);
	memcpy(g_mask_color + dev * 10, color, 10);
	return ret;
}

int isp_get_mask_color(int dev, void *dst)
{
	if (dev > 3) {
		ak_print(10, 1, "[%s:%d] dev:%d error!\n", __func__, 0x1f1, dev);
		return -1;
	}
	if (dst == NULL)
		return -1;

	memcpy(dst, g_mask_color + dev * 10, 10);
	return 0;
}

int isp_set_draw_color_table(int dev, const void *draw_color_table)
{
	/* AK_ISP_USER_PARAM of the driver headers. */
	struct {
		int id;
		unsigned char data[128];
	} param;
	/*
	 * struct isp_osd_color_table_attr of the driver headers:
	 * osd_color_table[16], draw_color_table[3] at +0x40,
	 * mask_color_table at +0x4c, color_table_region at +0x50.
	 */
	uint32_t attr[0x54 / 4];

	if (dev > 3) {
		ak_print(10, 1, "[%s:%d] dev:%d error!\n", __func__, 0x208, dev);
		return -1;
	}
	if (draw_color_table == NULL)
		return -1;

	memset(&param, 0, sizeof(param));
	memset(attr, 0, sizeof(attr));
	attr[0x50 / 4] = 1;		/* COLOR_TABLE_DRAW_REGION */
	param.id = 0x4005490a;		/* AK_ISP_USER_CID_SET_OSD_COLOR_TABLE_ATTR */
	memcpy(&attr[0x40 / 4], draw_color_table, 3 * sizeof(uint32_t));
	memcpy(param.data, attr, sizeof(attr));
	return Ak_ISP_Set_User_Params(dev, &param);
}

/*
 * param is a 0x90-byte block built by the caller:
 *   0x00  10 draw areas of 10 bytes each
 *   0x64  10 pairs of 16-bit values (copied to fgc_cfg and aux_cfg below)
 *   0x8c  32-bit value (copied to draw_rect_frame_num below)
 * The field names follow the driver's struct isp_mask_draw_info.
 */
int isp_set_main_draw_param(int dev, void *param)
{
	/* 16 draw areas of 10 bytes; only the first 10 come from param. */
	unsigned char draw_area[0xa0];
	/*
	 * 16 entries of 6 bytes (color_type, fgc_cfg at +2, aux_cfg at +4),
	 * then the mosaic attribute at 0x60 and draw_rect_frame_num at 0x64.
	 */
	uint32_t draw_info[0x68 / sizeof(uint32_t)];
	const unsigned char *src = param;
	unsigned char *info = (unsigned char *)draw_info;
	int i;

	if (dev > 3) {
		ak_print(10, 1, "[%s:%d] dev:%d error!\n", __func__, 0x22a, dev);
		return -1;
	}
	if (param == NULL)
		return -1;

	memset(draw_area, 0, sizeof(draw_area));
	memcpy(draw_area, param, 100);
	if (AK_ISP_set_main_chan_draw_area(dev, draw_area) != 0) {
		ak_print(10, 1,
			 "[%s:%d] dev:%d AK_ISP_set_main_chan_draw_area error!\n",
			 __func__, 0x239, dev);
		return -1;
	}

	memset(draw_info, 0, sizeof(draw_info));
	for (i = 0; i < 10; i++) {
		info[i * 6] = 3;	/* color_type */
		*(uint16_t *)(info + i * 6 + 2) =
			*(const uint16_t *)(src + 0x64 + i * 4) + 0x10;
		*(uint16_t *)(info + i * 6 + 4) =
			*(const uint16_t *)(src + 0x66 + i * 4);
	}
	draw_info[0x64 / sizeof(uint32_t)] = *(const uint32_t *)(src + 0x8c);

	if (AK_ISP_set_main_chan_draw_info(dev, draw_info) != 0) {
		ak_print(10, 1,
			 "[%s:%d] dev:%d AK_ISP_set_main_chan_draw_info error!\n",
			 __func__, 0x24c, dev);
		return -1;
	}
	return 0;
}

/*
 * param is a 0x90-byte block built by the caller:
 *   0x00  10 draw areas of 10 bytes each
 *   0x64  10 pairs of 16-bit values (copied to fgc_cfg and aux_cfg below)
 *   0x8c  32-bit value (copied to draw_rect_frame_num below)
 * The field names follow the driver's struct isp_mask_draw_info.
 */
int isp_set_sub_draw_param(int dev, void *param)
{
	/* 16 draw areas of 10 bytes; only the first 10 come from param. */
	unsigned char draw_area[0xa0];
	/*
	 * 16 entries of 6 bytes (color_type, fgc_cfg at +2, aux_cfg at +4),
	 * then the mosaic attribute at 0x60 and draw_rect_frame_num at 0x64.
	 */
	uint32_t draw_info[0x68 / sizeof(uint32_t)];
	const unsigned char *src = param;
	unsigned char *info = (unsigned char *)draw_info;
	int i;

	if (dev > 3) {
		ak_print(10, 1, "[%s:%d] dev:%d error!\n", __func__, 0x25e, dev);
		return -1;
	}
	if (param == NULL)
		return -1;

	memset(draw_area, 0, sizeof(draw_area));
	memcpy(draw_area, param, 100);
	if (AK_ISP_set_sub_chan_draw_area(dev, draw_area) != 0) {
		ak_print(10, 1,
			 "[%s:%d] dev:%d AK_ISP_set_sub_chan_draw_area error!\n",
			 __func__, 0x26d, dev);
		return -1;
	}

	memset(draw_info, 0, sizeof(draw_info));
	for (i = 0; i < 10; i++) {
		info[i * 6] = 3;	/* color_type */
		*(uint16_t *)(info + i * 6 + 2) =
			*(const uint16_t *)(src + 0x64 + i * 4) + 0x10;
		*(uint16_t *)(info + i * 6 + 4) =
			*(const uint16_t *)(src + 0x66 + i * 4);
	}
	draw_info[0x64 / sizeof(uint32_t)] = *(const uint32_t *)(src + 0x8c);

	if (AK_ISP_set_sub_chan_draw_info(dev, draw_info) != 0) {
		ak_print(10, 1,
			 "[%s:%d] dev:%d AK_ISP_set_sub_chan_draw_info error!\n",
			 __func__, 0x280, dev);
		return -1;
	}
	return 0;
}

/*
 * Checks the areas against the main channel resolution, sets the enabled ones
 * on the main channel and scales all four to the sub channel resolution.
 */
int ak_vpss_mask_set_area(int dev, const struct vpss_mask_area_info *area)
{
	VI_CHN_ATTR chn_attr;
	struct vpss_mask_area_info main_area;
	struct vpss_mask_area_info sub_area;
	int main_width, main_height;
	int sub_width, sub_height;
	int i;

	if ((unsigned int)dev > 3) {
		ak_print(10, 1, "[%s:%d] dev:%d error!\n", __func__, 0x293, dev);
		return 0x101;
	}
	if (area == NULL) {
		ak_print(10, 1, "[%s:%d] area is null\n", __func__, 0x299);
		return 0x100;
	}

	/*
	 * The channels are 0 and 1 whatever dev is, and the results are not
	 * checked.
	 */
	memset(&chn_attr, 0, sizeof(chn_attr));
	ak_vi_get_chn_attr(0, &chn_attr);
	main_width = chn_attr.res.width;
	main_height = chn_attr.res.height;
	ak_vi_get_chn_attr(1, &chn_attr);
	sub_width = chn_attr.res.width;
	sub_height = chn_attr.res.height;

	for (i = 0; i < VPSS_MASK_AREA_MAX; i++) {
		const struct vpss_mask_area *mask = &area->main_mask[i];

		if (mask->enable > 1) {
			ak_print(10, 1,
				 "[%s:%d] area->main_mask[%d].enable:%d error!\n",
				 __func__, 0x2b1, i, mask->enable);
			return 0x101;
		}
		if (mask->enable == 0)
			continue;

		if (mask->start_xpos >= main_width ||
		    mask->end_xpos >= main_width ||
		    mask->start_ypos >= main_height ||
		    mask->end_ypos >= main_height ||
		    mask->start_ypos >= mask->end_ypos ||
		    mask->start_xpos >= mask->end_xpos) {
			ak_print(10, 1,
				 "[%s:%d] main_mask[%d] param error, start x:%d, end x:%d, start y:%d, end y:%d\n",
				 __func__, 0x2c3, i, mask->start_xpos,
				 mask->end_xpos, mask->start_ypos,
				 mask->end_ypos);
			return 0x101;
		}
	}

	memset(&main_area, 0, sizeof(main_area));
	for (i = 0; i < VPSS_MASK_AREA_MAX; i++) {
		if (area->main_mask[i].enable != 0)
			memcpy(&main_area.main_mask[i], &area->main_mask[i],
			       sizeof(struct vpss_mask_area));
	}

	if (isp_set_main_mask_area(dev, &main_area) != 0) {
		ak_print(10, 1, "[%s:%d] set isp main mask failed\n", __func__,
			 0x2d7);
		return 0x109;
	}

	memset(&sub_area, 0, sizeof(sub_area));
	for (i = 0; i < VPSS_MASK_AREA_MAX; i++) {
		sub_area.main_mask[i].enable = main_area.main_mask[i].enable;
		sub_area.main_mask[i].start_xpos =
			sub_width * main_area.main_mask[i].start_xpos /
			main_width;
		sub_area.main_mask[i].end_xpos =
			sub_width * main_area.main_mask[i].end_xpos /
			main_width;
		sub_area.main_mask[i].start_ypos =
			sub_height * main_area.main_mask[i].start_ypos /
			main_height;
		sub_area.main_mask[i].end_ypos =
			sub_height * main_area.main_mask[i].end_ypos /
			main_height;
	}

	if (isp_set_sub_mask_area(dev, &sub_area) != 0) {
		ak_print(10, 1, "[%s:%d] set isp sub mask failed\n", __func__,
			 0x2ea);
		return 0x109;
	}

	memcpy(&g_mask_area[dev], area, sizeof(struct vpss_mask_area_info));
	return 0;
}

int ak_vpss_mask_get_area(int dev, struct vpss_mask_area_info *area)
{
	if ((unsigned int)dev > 3) {
		ak_print(10, 1, "[%s:%d] dev:%d error!\n", __func__, 0x300, dev);
		return 0x101;
	}

	if (area == NULL) {
		ak_print(10, 1, "[%s:%d] area is null\n", __func__, 0x306);
		return 0x100;
	}

	memcpy(area, &g_mask_area[dev], sizeof(struct vpss_mask_area_info));
	return 0;
}

int ak_vpss_mask_set_color(int dev, const struct vpss_mask_color_info *color)
{
	struct vpss_mask_color_info yuv_color = { 0 };
	int r, g, b;
	int y, u, v;

	if ((unsigned int)dev > 3) {
		ak_print(10, 1, "[%s:%d] dev:%d error!\n", __func__, 0x320, dev);
		return 0x101;
	}
	if (color == NULL) {
		ak_print(10, 1, "[%s:%d] color is null\n", __func__, 0x326);
		return 0x100;
	}
	if (color->color_type > 1) {
		ak_print(10, 1,
			 "[%s:%d] color_type %d is error, must be [%d, %d]\n",
			 __func__, 0x32e, color->color_type, 0, 1);
		return 0x101;
	}
	/* Checked for both colour types; mosai_size_vec is never checked. */
	if (color->masic_attr.mosai_size_hor > 7) {
		ak_print(10, 1,
			 "[%s:%d] mosai_size_hor %d is error, must be [0, 7]\n",
			 __func__, 0x336, color->masic_attr.mosai_size_hor);
		return 0x101;
	}

	r = color->r_mk_color;
	g = color->g_mk_color;
	b = color->b_mk_color;
	yuv_color.color_type = color->color_type;
	yuv_color.mk_alpha = color->mk_alpha;
	ak_print(10, 4, "[%s:%d] color rgb:[%d, %d, %d]\n", __func__, 0x342,
		 r, g, b);

	/*
	 * RGB to full-range YUV, coefficients scaled by 1024. For 8-bit inputs
	 * the results already lie in [0, 255], so the clamps change nothing.
	 */
	y = (306 * r + 601 * g + 117 * b) >> 10;
	y = y < 0 ? 0 : (y > 255 ? 255 : y);
	u = ((-173 * r - 339 * g + 512 * b) >> 10) + 128;
	u = u < 0 ? 0 : (u > 255 ? 255 : u);
	v = ((512 * r - 429 * g - 83 * b) >> 10) + 128;
	v = v < 0 ? 0 : (v > 255 ? 255 : v);

	yuv_color.r_mk_color = y;
	yuv_color.g_mk_color = u;
	yuv_color.b_mk_color = v;
	yuv_color.masic_attr.mosai_size_hor = color->masic_attr.mosai_size_hor;
	yuv_color.masic_attr.mosai_size_vec = color->masic_attr.mosai_size_vec;
	ak_print(10, 4, "[%s:%d] color yuv:[%d, %d, %d]\n", __func__, 0x34f,
		 y, u, v);

	if (isp_set_mask_color(dev, &yuv_color) != 0) {
		ak_print(10, 1, "[%s:%d] set mask color failed\n", __func__,
			 0x353);
		return 0x109;
	}
	return 0;
}

int ak_vpss_mask_get_color(int dev, struct vpss_mask_color_info *color)
{
	/*
	 * The stored record has the public layout, but its three colour bytes
	 * (r_mk_color, g_mk_color, b_mk_color) hold Y, U and V.
	 */
	struct vpss_mask_color_info yuv;
	int y, u, v;
	double r, g, b;

	if ((unsigned int)dev > 3) {
		ak_print(10, 1, "[%s:%d] dev:%d error!\n", __func__, 0x365, dev);
		return 0x101;
	}
	if (color == NULL) {
		ak_print(10, 1, "[%s:%d] color is null\n", __func__, 0x36b);
		return 0x100;
	}

	memset(&yuv, 0, sizeof(yuv));
	if (isp_get_mask_color(dev, &yuv) != 0) {
		ak_print(10, 1, "[%s:%d] get mask color failed\n", __func__,
			 0x373);
		return 0x109;
	}

	color->masic_attr.mosai_size_hor = yuv.masic_attr.mosai_size_hor;
	color->masic_attr.mosai_size_vec = yuv.masic_attr.mosai_size_vec;
	color->color_type = yuv.color_type;
	color->mk_alpha = yuv.mk_alpha;

	y = yuv.r_mk_color;
	u = yuv.g_mk_color - 128;
	v = yuv.b_mk_color - 128;

	r = y + v * 1.4;
	color->r_mk_color = r > 0 ? (r < 255 ? (unsigned char)r : 255) : 0;
	g = y - u * 0.34 - v * 0.71;
	color->g_mk_color = g > 0 ? (g < 255 ? (unsigned char)g : 255) : 0;
	b = y + u * 1.732;
	color->b_mk_color = b > 0 ? (b < 255 ? (unsigned char)b : 255) : 0;
	return 0;
}

int ak_vpss_md_get_stat(int dev, struct vpss_md_info *md)
{
	unsigned char stat_buf[0x608];
	int size = 0;
	int ret;

	if ((unsigned int)dev > 3) {
		ak_print(10, 1, "[%s:%d] dev:%d error!\n", __func__, 0x39c, dev);
		return 0x101;
	}
	if (md == NULL) {
		ak_print(10, 1, "[%s:%d] md is null\n", __func__, 0x3a2);
		return 0x100;
	}

	memset(stat_buf, 0, 0x608);
	ret = isp_get_statinfo(dev, 0x20, stat_buf, &size);
	if (ret != 0) {
		ak_print(10, 1, "[%s:%d] get 3d nr stat info fail\n", __func__, 0x3ac);
		return 0x109;
	}
	/* Stock copies from stat_buf + 2: the first two bytes of the reply are not copied. */
	memcpy(md, stat_buf + 2, 0x600);
	return 0;
}

int ak_vpss_od_get(int dev, struct vpss_od_info *od)
{
	/* Reply to stat type 0x1e: 0x404 bytes. */
	struct {
		unsigned int rgb_total;
		unsigned int rgb_hist[256];
	} rgb_stat;
	int size;
	int ret;

	if ((unsigned int)dev > 3) {
		ak_print(10, 1, "[%s:%d] dev:%d error!\n", __func__, 0x3c5, dev);
		return 0x101;
	}
	if (od == NULL) {
		ak_print(10, 1, "[%s:%d] od is null\n", __func__, 0x3cb);
		return 0x100;
	}

	size = 0;
	memset(&rgb_stat, 0, sizeof(rgb_stat));

	/* The AF statistics are written straight to the start of *od. */
	ret = isp_get_statinfo(dev, 0x1a, od, &size);
	if (ret != 0) {
		ak_print(10, 1, "[%s:%d] get af nr stat info fail\n", __func__,
			 0x3d7);
		return 0x109;
	}

	ret = isp_get_statinfo(dev, 0x1e, &rgb_stat, &size);
	if (ret != 0) {
		ak_print(10, 1, "[%s:%d] get 3d nr stat info fail\n", __func__,
			 0x3e0);
		return 0x109;
	}

	od->rgb_total = rgb_stat.rgb_total;
	memcpy(od->rgb_hist, rgb_stat.rgb_hist, 0x400);
	return 0;
}

int ak_vpss_af_get_stat(int dev, struct vpss_af_stat_info *af_stat)
{
	int size = 0;
	int ret;

	if ((unsigned int)dev > 3) {
		ak_print(10, 1, "[%s:%d] dev:%d error!\n", __func__, 0x3f8, dev);
		return 0x101;
	}
	if (af_stat == NULL) {
		ak_print(10, 1, "[%s:%d] af_stat is null\n", __func__, 0x3fe);
		return 0x100;
	}

	ret = isp_get_statinfo(dev, 0x1a, af_stat, &size);
	if (ret != 0) {
		ak_print(10, 1, "[%s:%d] get af stat info fail\n", __func__, 0x407);
		return 0x109;
	}
	return 0;
}

/* Window edges are limited to 4095, the AF threshold to 128. */
int ak_vpss_af_set_attr(int dev, struct vpss_af_attr *af_attr)
{
	if ((unsigned int)dev > 3) {
		ak_print(10, 1, "[%s:%d] dev:%d error!\n", __func__, 0x41a,
			 dev);
		return 0x101;
	}
	if (af_attr == NULL) {
		ak_print(10, 1, "[%s:%d] af_attr is null\n", __func__, 0x420);
		return 0x100;
	}

	if (af_attr->af_win0_left > 4095) {
		ak_print(10, 1, "[%s:%d] af_attr->af_win0_left:%d error!\n",
			 __func__, 0x42a, af_attr->af_win0_left);
		return 0x101;
	}
	if (af_attr->af_win0_right > 4095) {
		ak_print(10, 1, "[%s:%d] af_attr->af_win0_right:%d error!\n",
			 __func__, 0x431, af_attr->af_win0_right);
		return 0x101;
	}
	if (af_attr->af_win0_top > 4095) {
		ak_print(10, 1, "[%s:%d] af_attr->af_win0_top:%d error!\n",
			 __func__, 0x438, af_attr->af_win0_top);
		return 0x101;
	}
	if (af_attr->af_win0_bottom > 4095) {
		ak_print(10, 1, "[%s:%d] af_attr->af_win0_bottom:%d error!\n",
			 __func__, 0x43f, af_attr->af_win0_bottom);
		return 0x101;
	}
	if (af_attr->af_win1_left > 4095) {
		ak_print(10, 1, "[%s:%d] af_attr->af_win1_left:%d error!\n",
			 __func__, 0x449, af_attr->af_win1_left);
		return 0x101;
	}
	if (af_attr->af_win1_right > 4095) {
		ak_print(10, 1, "[%s:%d] af_attr->af_win1_right:%d error!\n",
			 __func__, 0x450, af_attr->af_win1_right);
		return 0x101;
	}
	if (af_attr->af_win1_top > 4095) {
		ak_print(10, 1, "[%s:%d] af_attr->af_win1_top:%d error!\n",
			 __func__, 0x457, af_attr->af_win1_top);
		return 0x101;
	}
	if (af_attr->af_win1_bottom > 4095) {
		ak_print(10, 1, "[%s:%d] af_attr->af_win1_bottom:%d error!\n",
			 __func__, 0x45e, af_attr->af_win1_bottom);
		return 0x101;
	}
	if (af_attr->af_win2_left > 4095) {
		ak_print(10, 1, "[%s:%d] af_attr->af_win2_left:%d error!\n",
			 __func__, 0x468, af_attr->af_win2_left);
		return 0x101;
	}
	if (af_attr->af_win2_right > 4095) {
		ak_print(10, 1, "[%s:%d] af_attr->af_win2_right:%d error!\n",
			 __func__, 0x46f, af_attr->af_win2_right);
		return 0x101;
	}
	if (af_attr->af_win2_top > 4095) {
		ak_print(10, 1, "[%s:%d] af_attr->af_win2_top:%d error!\n",
			 __func__, 0x476, af_attr->af_win2_top);
		return 0x101;
	}
	if (af_attr->af_win2_bottom > 4095) {
		ak_print(10, 1, "[%s:%d] af_attr->af_win2_bottom:%d error!\n",
			 __func__, 0x47d, af_attr->af_win2_bottom);
		return 0x101;
	}
	if (af_attr->af_win3_left > 4095) {
		ak_print(10, 1, "[%s:%d] af_attr->af_win3_left:%d error!\n",
			 __func__, 0x487, af_attr->af_win3_left);
		return 0x101;
	}
	if (af_attr->af_win3_right > 4095) {
		ak_print(10, 1, "[%s:%d] af_attr->af_win3_right:%d error!\n",
			 __func__, 0x48e, af_attr->af_win3_right);
		return 0x101;
	}
	if (af_attr->af_win3_top > 4095) {
		ak_print(10, 1, "[%s:%d] af_attr->af_win3_top:%d error!\n",
			 __func__, 0x495, af_attr->af_win3_top);
		return 0x101;
	}
	if (af_attr->af_win3_bottom > 4095) {
		ak_print(10, 1, "[%s:%d] af_attr->af_win3_bottom:%d error!\n",
			 __func__, 0x49c, af_attr->af_win3_bottom);
		return 0x101;
	}
	if (af_attr->af_win4_left > 4095) {
		ak_print(10, 1, "[%s:%d] af_attr->af_win4_left:%d error!\n",
			 __func__, 0x4a6, af_attr->af_win4_left);
		return 0x101;
	}
	if (af_attr->af_win4_right > 4095) {
		ak_print(10, 1, "[%s:%d] af_attr->af_win4_right:%d error!\n",
			 __func__, 0x4ad, af_attr->af_win4_right);
		return 0x101;
	}
	if (af_attr->af_win4_top > 4095) {
		ak_print(10, 1, "[%s:%d] af_attr->af_win4_top:%d error!\n",
			 __func__, 0x4b4, af_attr->af_win4_top);
		return 0x101;
	}
	if (af_attr->af_win4_bottom > 4095) {
		ak_print(10, 1, "[%s:%d] af_attr->af_win4_bottom:%d error!\n",
			 __func__, 0x4bb, af_attr->af_win4_bottom);
		return 0x101;
	}
	if (af_attr->af_th > 128) {
		ak_print(10, 1, "[%s:%d] af_attr->af_th:%d error!\n", __func__,
			 0x4c5, af_attr->af_th);
		return 0x101;
	}

	if (AK_ISP_set_af_attr(dev, af_attr) != 0) {
		ak_print(10, 1, "[%s:%d] AK_ISP_set_af_attr fail\n", __func__,
			 0x4cd);
		return 0x109;
	}
	return 0;
}

int ak_vpss_af_get_attr(int dev, struct vpss_af_attr *af_attr)
{
	int ret;

	if ((unsigned int)dev > 3) {
		ak_print(10, 1, "[%s:%d] dev:%d error!\n", __func__, 0x4e1, dev);
		return 0x101;
	}
	if (af_attr == NULL) {
		ak_print(10, 1, "[%s:%d] af_attr is null\n", __func__, 0x4e7);
		return 0x100;
	}

	ret = AK_ISP_get_af_attr(dev, af_attr);
	if (ret != 0) {
		ak_print(10, 1, "[%s:%d] AK_ISP_get_af_attr fail\n", __func__, 0x4ef);
		return 0x109;
	}
	return 0;
}

int ak_vpss_get_ae_run_info(int dev, struct vpss_isp_ae_run_info *ae_run_info)
{
	/* The ISP SDK fills 36 bytes (0x24) of AE run info. */
	unsigned char run_info[0x24];
	int ret;

	if ((unsigned int)dev > 3) {
		ak_print(10, 1, "[%s:%d] dev:%d error!\n", __func__, 0x501, dev);
		return 0x101;
	}

	if (ae_run_info == NULL) {
		ak_print(10, 1, "[%s:%d] ae_run_info is null\n", __func__, 0x507);
		return 0x100;
	}

	memset(run_info, 0, sizeof(run_info));
	ret = AK_ISP_get_ae_run_info(dev, run_info);
	if (ret == 0) {
		memcpy(ae_run_info, run_info, 0x24);
		return 0;
	}

	ak_print(10, 1, "[%s:%d] get ae_run_info failed.\n", __func__, 0x510);
	return 0x109;
}

/*
 * Copies the four 32-bit words of ae_init_info (a_gain, d_gain, isp_d_gain,
 * exp_time) and passes the copy to the driver.
 * Returns 0 on success, 0x109 when the driver fails, 0x101 for a bad dev and
 * 0x100 for a NULL pointer.
 */
int ak_vpss_set_ae_init_info(int dev, struct vpss_isp_ae_init_info *ae_init_info)
{
	struct vpss_isp_ae_init_info info;

	if ((unsigned int)dev > 3) {
		ak_print(10, 1, "[%s:%d] dev:%d error!\n", __func__, 0x525, dev);
		return 0x101;
	}
	if (ae_init_info == NULL) {
		ak_print(10, 1, "[%s:%d] ae_init_info is null\n", __func__, 0x52b);
		return 0x100;
	}

	info = *ae_init_info;
	if (AK_ISP_set_ae_init_info(dev, &info) != 0) {
		ak_print(10, 1, "[%s:%d] set ae_init_info failed.\n", __func__,
			 0x538);
		return 0x109;
	}
	return 0;
}

/*
 * The four 32-bit words are zeroed, the driver fills them, and they are copied
 * out only on success.
 * Returns 0 on success, 0x109 when the driver fails, 0x101 for a bad dev and
 * 0x100 for a NULL pointer.
 */
int ak_vpss_get_sensor_ae_info(int dev, struct vpss_isp_ae_init_info *ae_init_info)
{
	struct vpss_isp_ae_init_info info = { 0, 0, 0, 0 };

	if ((unsigned int)dev > 3) {
		ak_print(10, 1, "[%s:%d] dev:%d error!\n", __func__, 0x54a, dev);
		return 0x101;
	}
	if (ae_init_info == NULL) {
		ak_print(10, 1, "[%s:%d] ae_init_info is null\n", __func__, 0x550);
		return 0x100;
	}

	if (AK_ISP_get_sensor_ae_info(dev, &info) != 0) {
		ak_print(10, 1, "[%s:%d] get sensor ae info failed.\n", __func__,
			 0x559);
		return 0x109;
	}
	*ae_init_info = info;
	return 0;
}

int ak_vpss_get_ae_attr(int dev, struct vpss_isp_ae_attr *ae_attr)
{
	/*
	 * The ISP SDK fills a 0x720-byte block. The caller receives the 0x704
	 * bytes that start at offset 0x1c of that block.
	 */
	unsigned char buf[0x720];
	int ret;

	if ((unsigned int)dev > 3) {
		ak_print(10, 1, "[%s:%d] dev:%d error!\n", __func__, 0x56e, dev);
		return 0x101;
	}

	if (ae_attr == NULL) {
		ak_print(10, 1, "[%s:%d] ae_attr is NULL\n", __func__, 0x574);
		return 0x100;
	}

	memset(buf, 0, sizeof(buf));
	ret = AK_ISP_get_exposure_attr(dev, buf);
	if (ret == 0) {
		memcpy(ae_attr, buf + 0x1c, 0x704);
		return 0;
	}

	ak_print(10, 1, "[%s:%d] AK_ISP_get_exposure_attr failed.\n", __func__,
		 0x57d);
	return 0x109;
}

/*
 * Checks every field, then replaces the AE part of the ISP exposure attribute
 * and keeps a copy per device in g_ae_attr. The "- 1" and "- 0x100" range
 * checks are unsigned, so values below the lower bound wrap and fail too.
 */
int ak_vpss_set_ae_attr(int dev, const struct vpss_isp_ae_attr *ae_attr)
{
	/*
	 * The ISP SDK uses a 0x720-byte block. The AE attribute is the 0x704
	 * bytes that start at offset 0x1c of that block.
	 */
	unsigned char buf[0x720];
	const struct vpss_isp_ae_ex_convergence_attr *conv;
	const struct vpss_isp_ae_route_node_attr *node;
	int i, j, k;

	if ((unsigned int)dev > 3) {
		ak_print(10, 1, "[%s:%d] dev:%d error!\n", __func__, 0x591, dev);
		return 0x101;
	}

	if (ae_attr == NULL) {
		ak_print(10, 1, "[%s:%d] ae_attr is NULL\n", __func__, 0x597);
		return 0x100;
	}

	if (ae_attr->exp_time_max - 1 > 0xfffe ||
	    ae_attr->exp_time_min - 1 > 0xfffe) {
		ak_print(10, 1, "[%s:%d] exp_time:%d, %d error!\n", __func__,
			 0x5a2, ae_attr->exp_time_max, ae_attr->exp_time_min);
		return 0x101;
	}

	if (ae_attr->d_gain_max - 0x100 > 0xfeff ||
	    ae_attr->d_gain_min - 0x100 > 0xfeff ||
	    ae_attr->isp_d_gain_min - 0x100 > 0xfeff ||
	    ae_attr->isp_d_gain_max - 0x100 > 0xfeff ||
	    ae_attr->a_gain_max - 0x100 > 0xfeff ||
	    ae_attr->a_gain_min - 0x100 > 0xfeff) {
		ak_print(10, 1, "[%s:%d] gain range param error!\n", __func__,
			 0x5b1);
		return 0x101;
	}

	if (ae_attr->exp_step - 1 > 0xfffe) {
		ak_print(10, 1, "[%s:%d] ae_attr->exp_step:%d error!\n",
			 __func__, 0x5ba, ae_attr->exp_step);
		return 0x101;
	}

	if (ae_attr->exp_stable_range - 1 > 99) {
		ak_print(10, 1, "[%s:%d] ae_attr->exp_stable_range:%d error!\n",
			 __func__, 0x5c4, ae_attr->exp_stable_range);
		return 0x101;
	}

	if (ae_attr->exp_hold_range - 1 > 99) {
		ak_print(10, 1, "[%s:%d] ae_attr->exp_hold_range:%d error!\n",
			 __func__, 0x5cb, ae_attr->exp_hold_range);
		return 0x101;
	}

	if (ae_attr->exp_speed - 1 > 99) {
		ak_print(10, 1, "[%s:%d] ae_attr->exp_speed:%d error!\n",
			 __func__, 0x5d1, ae_attr->exp_speed);
		return 0x101;
	}

	if (ae_attr->anti_flicker_target_lumi > 0xff) {
		ak_print(10, 1,
			 "[%s:%d] ae_attr->anti_flicker_target_lumi:%d error!\n",
			 __func__, 0x5db, ae_attr->anti_flicker_target_lumi);
		return 0x101;
	}

	/* The SDK header documents [1,100], but stock accepts only 1..10. */
	if (ae_attr->anti_flicker_start_exp - 1 > 9) {
		ak_print(10, 1,
			 "[%s:%d] ae_attr->anti_flicker_start_exp:%d error!\n",
			 __func__, 0x5e2, ae_attr->anti_flicker_start_exp);
		return 0x101;
	}

	if (ae_attr->exp_lumi_filter_para - 1 > 99) {
		ak_print(10, 1,
			 "[%s:%d] ae_attr->exp_lumi_filter_para:%d error!\n",
			 __func__, 0x5e9, ae_attr->exp_lumi_filter_para);
		return 0x101;
	}

	for (i = 0; i < 16; i++) {
		if (ae_attr->target_lumiance[i] - 1 > 0xfffe) {
			ak_print(10, 1,
				 "[%s:%d] ae_attr->target_lumiance[%d]:%d error!\n",
				 __func__, 0x5f9, i,
				 ae_attr->target_lumiance[i]);
			return 0x101;
		}
	}

	for (i = 0; i < 16; i++) {
		for (j = 0; j < 2; j++) {
			if (ae_attr->envi_gain_range[i][j] > 0xffff) {
				ak_print(10, 1,
					 "[%s:%d] ae_attr->envi_gain_range[%d][%d]:%d error!\n",
					 __func__, 0x608, i, j,
					 ae_attr->envi_gain_range[i][j]);
				return 0x101;
			}
		}
	}

	if (ae_attr->blacklight_compensation_en > 1) {
		ak_print(10, 1,
			 "[%s:%d] ae_attr->blacklight_compensation_en:%d error!\n",
			 __func__, 0x614, ae_attr->blacklight_compensation_en);
		return 0x101;
	}

	if (ae_attr->blacklight_detect_scope > 0xff) {
		ak_print(10, 1,
			 "[%s:%d] ae_attr->blacklight_detect_scope:%d error!\n",
			 __func__, 0x61b, ae_attr->blacklight_detect_scope);
		return 0x101;
	}

	if (ae_attr->blacklight_rate_max - 1 > 0x7f ||
	    ae_attr->blacklight_rate_min - 1 > 0x7f) {
		ak_print(10, 1, "[%s:%d] blacklight_rate:%d, %d error!\n",
			 __func__, 0x623, ae_attr->blacklight_rate_max,
			 ae_attr->blacklight_rate_min);
		return 0x101;
	}

	/* Stock lets VPSS_AE_WGHT_END (3) through. */
	if ((unsigned int)ae_attr->ae_win_weight_type > 3) {
		ak_print(10, 1,
			 "[%s:%d] ae_attr->ae_win_weight_type:%d error!\n",
			 __func__, 0x62d, ae_attr->ae_win_weight_type);
		return 0x101;
	}

	for (i = 0; i < 4; i++) {
		for (j = 0; j < 8; j++) {
			for (k = 0; k < 16; k++) {
				if (ae_attr->win_weight[i].zone_weight[j][k] > 15) {
					ak_print(10, 1,
						 "[%s:%d] ae_attr->ae_attr->win_weight[%d].zone_weight[%d][%d]:%d error!\n",
						 __func__, 0x63b, i, j, k,
						 ae_attr->win_weight[i].zone_weight[j][k]);
					return 0x101;
				}
			}
		}
	}

	conv = &ae_attr->ae_ex_convergence_para;
	if (conv->ae_ex_convergence_en > 1) {
		ak_print(10, 1,
			 "[%s:%d] ae_attr->ae_ex_convergence_para.ae_ex_convergence_en:%d error!\n",
			 __func__, 0x649, conv->ae_ex_convergence_en);
		return 0x101;
	}

	if (conv->control_zone1 - 1 > 0xfff ||
	    conv->control_zone2 - 1 > 0xfff ||
	    conv->control_zone3 - 1 > 0xfff ||
	    conv->control_zone4 - 1 > 0xfff) {
		ak_print(10, 1,
			 "[%s:%d] ae_ex_convergence_para.control_zone param:%d, %d, %d, %d error!\n",
			 __func__, 0x65b, conv->control_zone1,
			 conv->control_zone2, conv->control_zone3,
			 conv->control_zone4);
		return 0x101;
	}

	if (conv->control_step1 - 1 > 0x1ff ||
	    conv->control_step2 - 1 > 0x1ff ||
	    conv->control_step3 - 1 > 0x1ff ||
	    conv->control_step4 - 1 > 0x1ff ||
	    conv->control_step_max - 1 > 0x1ff) {
		ak_print(10, 1,
			 "[%s:%d] ae_ex_convergence_para.control_step param:%d, %d, %d, %d, %d error!\n",
			 __func__, 0x670, conv->control_step1,
			 conv->control_step2, conv->control_step3,
			 conv->control_step4, conv->control_step_max);
		return 0x101;
	}

	/* Stock lets VPSS_AE_STRGY_MODEL_BUFF (2) through. */
	if ((unsigned int)ae_attr->ae_strgy_type > 2) {
		ak_print(10, 1, "[%s:%d] ae_attr->ae_strgy_type:%d error!\n",
			 __func__, 0x67a, ae_attr->ae_strgy_type);
		return 0x101;
	}

	for (i = 0; i < 3; i++) {
		for (j = 0; j < 16; j++) {
			if (ae_attr->ae_strgy_para[i].hist_weight[j] > 15) {
				ak_print(10, 1,
					 "[%s:%d] ae_attr->ae_strgy_para[%d].hist_weight[%d]:%d error!\n",
					 __func__, 0x686, i, j,
					 ae_attr->ae_strgy_para[i].hist_weight[j]);
				return 0x101;
			}
		}
	}

	if (ae_attr->exp_route_para.ae_route_en > 1) {
		ak_print(10, 1,
			 "[%s:%d] ae_attr->exp_route_para.ae_route_en:%d error!\n",
			 __func__, 0x693, ae_attr->exp_route_para.ae_route_en);
		return 0x101;
	}

	if (ae_attr->exp_route_para.ae_route_node_num - 1 > 15) {
		ak_print(10, 1,
			 "[%s:%d] ae_attr->exp_route_para.ae_route_node_num:%d error!\n",
			 __func__, 0x69c,
			 ae_attr->exp_route_para.ae_route_node_num);
		return 0x101;
	}

	/* All 16 nodes are checked, whatever ae_route_node_num says. */
	for (i = 0; i < 16; i++) {
		node = &ae_attr->exp_route_para.ae_route_node[i];

		if (node->exp_time - 1 > 0xfffe) {
			ak_print(10, 1,
				 "[%s:%d] ae_attr->exp_route_para.ae_route_node[%d].exp_time:%d error!\n",
				 __func__, 0x6a7, i, node->exp_time);
			return 0x101;
		}

		if (node->again - 0x100 > 0xfeff ||
		    node->dgain - 0x100 > 0xfeff ||
		    node->isp_dgain - 0x100 > 0xfeff) {
			ak_print(10, 1,
				 "[%s:%d] ae_attr->exp_route_para.ae_route_node[%d].gain param:%d, %d, %d error!\n",
				 __func__, 0x6b6, i, node->again, node->dgain,
				 node->isp_dgain);
			return 0x101;
		}
	}

	memset(buf, 0, sizeof(buf));
	if (AK_ISP_get_exposure_attr(dev, buf) != 0) {
		ak_print(10, 1, "[%s:%d] AK_ISP_get_exposure_attr failed.\n",
			 __func__, 0x6c0);
		return 0x109;
	}

	memcpy(buf + 0x1c, ae_attr, sizeof(*ae_attr));
	if (AK_ISP_set_exposure_attr(dev, buf) != 0) {
		ak_print(10, 1, "[%s:%d] AK_ISP_set_exposure_attr failed.\n",
			 __func__, 0x6ca);
		return 0x109;
	}

	memcpy(&g_ae_attr[dev], ae_attr, sizeof(*ae_attr));
	g_ae_init[dev] = 1;
	return 0;
}

int ak_vpss_set_ae_convergence_rate(int dev, unsigned long value)
{
	/*
	 * 0x720-byte ISP exposure attribute block. The convergence rate is the
	 * 32-bit word at byte offset 0xe4 (word 57).
	 */
	uint32_t buf[0x720 / sizeof(uint32_t)];

	if ((unsigned int)dev > 3) {
		ak_print(10, 1, "[%s:%d] dev:%d error!\n", __func__, 0x6e0, dev);
		return 0x101;
	}
	/* Accepted range is 1..0xffff. */
	if (value - 1 > 0xfffe) {
		ak_print(10, 1, "[%s:%d] value:%ld error!\n", __func__, 0x6e6,
			 value);
		return 0x101;
	}

	memset(buf, 0, sizeof(buf));
	if (AK_ISP_get_exposure_attr(dev, buf) != 0) {
		ak_print(10, 1, "[%s:%d] AK_ISP_get_exposure_attr failed.\n",
			 __func__, 0x6ef);
		return 0x109;
	}

	buf[0xe4 / sizeof(uint32_t)] = value;
	if (AK_ISP_set_exposure_attr(dev, buf) != 0) {
		ak_print(10, 1, "[%s:%d] AK_ISP_set_exposure_attr fail\n",
			 __func__, 0x6f8);
		return 0x109;
	}
	return 0;
}

int ak_vpss_get_ae_convergence_rate(int dev, unsigned long *value)
{
	/*
	 * The ISP SDK fills a 0x720-byte block. The convergence rate is the
	 * 32-bit word at byte offset 0xe4 of that block (word 57).
	 */
	uint32_t buf[0x720 / sizeof(uint32_t)];
	int ret;

	if ((unsigned int)dev > 3) {
		ak_print(10, 1, "[%s:%d] dev:%d error!\n", __func__, 0x70a, dev);
		return 0x101;
	}

	if (value == NULL) {
		ak_print(10, 1, "[%s:%d] value is NULL\n", __func__, 0x710);
		return 0x100;
	}

	memset(buf, 0, sizeof(buf));
	ret = AK_ISP_get_exposure_attr(dev, buf);
	if (ret == 0) {
		*value = buf[0xe4 / sizeof(uint32_t)];
		return 0;
	}

	ak_print(10, 1, "[%s:%d] AK_ISP_get_exposure_attr failed.\n", __func__,
		 0x719);
	return 0x109;
}

int ak_vpss_check_ae_stable(int dev, int *stable)
{
	/* 0x720-byte exposure block and 0x24-byte AE run info, both on the stack. */
	unsigned int exp_buf[0x720 / sizeof(unsigned int)];
	unsigned char run_info[0x24];
	unsigned int lumi;
	unsigned int target;
	unsigned int tolerance;

	if ((unsigned int)dev > 3) {
		ak_print(10, 1, "[%s:%d] dev:%d error!\n", __func__, 0x72e, dev);
		return 0x101;
	}
	if (stable == NULL) {
		ak_print(10, 1, "[%s:%d] stable is NULL\n", __func__, 0x734);
		return 0x100;
	}

	memset(exp_buf, 0, sizeof(exp_buf));
	if (AK_ISP_get_exposure_attr(dev, exp_buf) != 0) {
		ak_print(10, 1, "[%s:%d] AK_ISP_get_exposure_attr failed.\n",
			 __func__, 0x73d);
		return 0x109;
	}
	memset(run_info, 0, sizeof(run_info));
	if (AK_ISP_get_ae_run_info(dev, run_info) != 0) {
		ak_print(10, 1, "[%s:%d] get ae run info fail\n", __func__, 0x745);
		return 0x109;
	}

	/* Byte 1: current compensated average lumi, byte 2: target lumi. */
	lumi = run_info[1];
	target = run_info[2];
	/* Word at offset 0x40 of the exposure block: allowed deviation. */
	tolerance = exp_buf[0x40 / 4];

	/*
	 * Unsigned comparison as in the binary: if tolerance exceeds target,
	 * the lower bound wraps and the result is "not stable".
	 */
	if (lumi > target + tolerance || lumi < target - tolerance)
		*stable = 0;
	else
		*stable = 1;
	return 0;
}

int ak_vpss_get_me_attr(int dev, struct vpss_isp_me_attr *me_attr)
{
	/*
	 * The ISP SDK fills a 0x720-byte block. The caller receives the 16
	 * bytes that start at offset 0xc of that block.
	 */
	unsigned char buf[0x720];
	int ret;

	if ((unsigned int)dev > 3) {
		ak_print(10, 1, "[%s:%d] dev:%d error!\n", __func__, 0x763, dev);
		return 0x101;
	}

	if (me_attr == NULL) {
		ak_print(10, 1, "[%s:%d] me_attr is NULL\n", __func__, 0x769);
		return 0x100;
	}

	memset(buf, 0, sizeof(buf));
	ret = AK_ISP_get_exposure_attr(dev, buf);
	if (ret == 0) {
		memcpy(me_attr, buf + 0xc, 0x10);
		return 0;
	}

	ak_print(10, 1, "[%s:%d] AK_ISP_get_exposure_attr failed.\n", __func__,
		 0x772);
	return 0x109;
}

int ak_vpss_set_me_attr(int dev, const struct vpss_isp_me_attr *me_attr)
{
	/*
	 * 0x720-byte ISP exposure block. The caller's 16 bytes are placed at
	 * offset 0xc of that block.
	 */
	unsigned char buf[0x720];

	if ((unsigned int)dev > 3) {
		ak_print(10, 1, "[%s:%d] dev:%d error!\n", __func__, 0x786, dev);
		return 0x101;
	}

	if (me_attr == NULL) {
		ak_print(10, 1, "[%s:%d] me_attr is NULL\n", __func__, 0x78c);
		return 0x100;
	}

	/* exp_time must be in 1..0xffff, the gains in 0x100..0xffff. */
	if (me_attr->exp_time - 1 > 0xfffe) {
		ak_print(10, 1, "[%s:%d] me_attr->exp_time:%d error!\n",
			 __func__, 0x795, me_attr->exp_time);
		return 0x101;
	}
	if (me_attr->a_gain - 0x100 > 0xfeff) {
		ak_print(10, 1, "[%s:%d] me_attr->a_gain:%d error!\n",
			 __func__, 0x79e, me_attr->a_gain);
		return 0x101;
	}
	if (me_attr->d_gain - 0x100 > 0xfeff) {
		ak_print(10, 1, "[%s:%d] me_attr->d_gain:%d error!\n",
			 __func__, 0x7a7, me_attr->d_gain);
		return 0x101;
	}
	if (me_attr->isp_d_gain - 0x100 > 0xfeff) {
		ak_print(10, 1, "[%s:%d] me_attr->isp_d_gain:%d error!\n",
			 __func__, 0x7b0, me_attr->isp_d_gain);
		return 0x101;
	}

	memset(buf, 0, sizeof(buf));
	if (AK_ISP_get_exposure_attr(dev, buf) != 0) {
		ak_print(10, 1, "[%s:%d] AK_ISP_get_exposure_attr failed.\n",
			 __func__, 0x7b9);
		return 0x109;
	}

	memcpy(buf + 0xc, me_attr, 0x10);
	if (AK_ISP_set_exposure_attr(dev, buf) != 0) {
		ak_print(10, 1, "[%s:%d] AK_ISP_set_exposure_attr failed.\n",
			 __func__, 0x7c3);
		return 0x109;
	}

	return 0;
}

/*
 * The flag must be 0 or 1; the dev and flag tests are unsigned, as in stock.
 * Returns 0 on success, 0x109 when the driver call fails, 0x101 on a bad
 * argument.
 */
int ak_vpss_set_ae_suspend(int dev, int ae_suspend_flag)
{
	if ((unsigned int)dev > 3) {
		ak_print(10, 1, "[%s:%d] dev:%d error!\n", __func__, 0x7d4, dev);
		return 0x101;
	}
	if ((unsigned int)ae_suspend_flag > 1) {
		ak_print(10, 1, "[%s:%d] ae_suspend_flag:%d error!\n", __func__,
			 0x7da, ae_suspend_flag);
		return 0x101;
	}
	if (Ak_ISP_Set_Ae_Suspend(dev, ae_suspend_flag) == 0)
		return 0;
	ak_print(10, 1, "[%s:%d] Ak_ISP_Set_Ae_Suspend failed.\n", __func__,
		 0x7e1);
	return 0x109;
}

/* Argument checks only; gcc split the body into the .part.4 clone. */
int ak_vpss_get_awb_stat_info(int dev,
		struct vpss_isp_awb_stat_info *awb_stat_info)
{
	/* dev is compared unsigned (bhi), so negative values are rejected too. */
	if ((unsigned int)dev > 3) {
		ak_print(10, 1, "[%s:%d] dev:%d error!\n", __func__, 0x7f2, dev);
		return 0x101;
	}
	if (awb_stat_info == NULL) {
		ak_print(10, 1, "[%s:%d] awb_stat_info is null\n", __func__,
			 0x7f8);
		return 0x100;
	}

	return ak_vpss_get_awb_stat_info_00010000(dev, awb_stat_info);
}

int ak_vpss_get_wdr_attr(int dev, struct vpss_wdr_attr *p_wdr)
{
	if ((unsigned int)dev > 3) {
		ak_print(10, 1, "[%s:%d] dev:%d error!\n", __func__, 0x824, dev);
		return 0x101;
	}

	if (p_wdr == NULL) {
		ak_print(10, 1, "[%s:%d] p_wdr is null\n", __func__, 0x82a);
		return 0x100;
	}

	if (AK_ISP_get_wdr_attr(dev, p_wdr) != 0) {
		ak_print(10, 1, "[%s:%d] get wdr attr failed.\n", __func__, 0x832);
		return 0x109;
	}

	return 0;
}

/*
 * group_id 0 checks manual_wdr, group_id 1..16 checks linkage_wdr[group_id - 1].
 * It only selects the name used in the log messages.
 */
int check_wdr_params(struct vpss_isp_wdr *attr, int group_id)
{
	char name[32];
	int i;

	memset(name, 0, sizeof(name));

	/* group_id is compared unsigned (bhi), so negative values are rejected. */
	if ((unsigned int)group_id > 16) {
		ak_print(10, 1, "[%s:%d] group_id:%d error!\n", __func__, 0x846,
			 group_id);
		return 0x101;
	}
	if (attr == NULL) {
		ak_print(10, 1, "[%s:%d] attr is NULL\n", __func__, 0x84c);
		return 0x100;
	}

	if (group_id == 0)
		sprintf(name, "manual_wdr");
	else
		sprintf(name, "linkage_wdr[%d]", group_id - 1);

	if (attr->hdr_uv_adjust_level > 31) {
		ak_print(10, 1, "[%s:%d] %s.hdr_uv_adjust_level:%d error!\n",
			 __func__, 0x863, name, attr->hdr_uv_adjust_level);
		return 0x101;
	}
	if (attr->hdr_cnoise_suppress_slop > 128) {
		ak_print(10, 1, "[%s:%d] %s.hdr_cnoise_suppress_slop:%d error!\n",
			 __func__, 0x86d, name, attr->hdr_cnoise_suppress_slop);
		return 0x101;
	}
	if (attr->wdr_enable > 1) {
		ak_print(10, 1, "[%s:%d] %s.wdr_enable:%d error!\n", __func__,
			 0x877, name, attr->wdr_enable);
		return 0x101;
	}
	if (attr->wdr_th1 > 255) {
		ak_print(10, 1, "[%s:%d] %s.wdr_th1:%d error!\n", __func__,
			 0x881, name, attr->wdr_th1);
		return 0x101;
	}
	if (attr->wdr_th2 > 255) {
		ak_print(10, 1, "[%s:%d] %s.wdr_th2:%d error!\n", __func__,
			 0x887, name, attr->wdr_th2);
		return 0x101;
	}
	if (attr->wdr_th3 > 255) {
		ak_print(10, 1, "[%s:%d] %s.wdr_th3:%d error!\n", __func__,
			 0x88d, name, attr->wdr_th3);
		return 0x101;
	}
	if (attr->wdr_th4 > 255) {
		ak_print(10, 1, "[%s:%d] %s.wdr_th4:%d error!\n", __func__,
			 0x893, name, attr->wdr_th4);
		return 0x101;
	}
	if (attr->wdr_th5 > 255) {
		ak_print(10, 1, "[%s:%d] %s.wdr_th5:%d error!\n", __func__,
			 0x899, name, attr->wdr_th5);
		return 0x101;
	}

	for (i = 0; i < 65; i++) {
		if (attr->area_tb1[i] > 0x3ff) {
			ak_print(10, 1, "[%s:%d] %s.area_tb1[%d]:%d error!\n",
				 __func__, 0x8a5, name, i, attr->area_tb1[i]);
			return 0x101;
		}
		if (attr->area_tb2[i] > 0x3ff) {
			ak_print(10, 1, "[%s:%d] %s.area_tb2[%d]:%d error!\n",
				 __func__, 0x8ab, name, i, attr->area_tb2[i]);
			return 0x101;
		}
		if (attr->area_tb3[i] > 0x3ff) {
			ak_print(10, 1, "[%s:%d] %s.area_tb3[%d]:%d error!\n",
				 __func__, 0x8b1, name, i, attr->area_tb3[i]);
			return 0x101;
		}
		if (attr->area_tb4[i] > 0x3ff) {
			ak_print(10, 1, "[%s:%d] %s.area_tb4[%d]:%d error!\n",
				 __func__, 0x8b7, name, i, attr->area_tb4[i]);
			return 0x101;
		}
		if (attr->area_tb5[i] > 0x3ff) {
			ak_print(10, 1, "[%s:%d] %s.area_tb5[%d]:%d error!\n",
				 __func__, 0x8bd, name, i, attr->area_tb5[i]);
			return 0x101;
		}
		if (attr->area_tb6[i] > 0x3ff) {
			ak_print(10, 1, "[%s:%d] %s.area_tb6[%d]:%d error!\n",
				 __func__, 0x8c3, name, i, attr->area_tb6[i]);
			return 0x101;
		}
	}

	for (i = 0; i < 16; i++) {
		if (attr->area1_key[i] > 64) {
			ak_print(10, 1, "[%s:%d] %s.area1_key[%d]:%d error!\n",
				 __func__, 0x8d0, name, i, attr->area1_key[i]);
			return 0x101;
		}
		if (attr->area2_key[i] > 64) {
			ak_print(10, 1, "[%s:%d] %s.area2_key[%d]:%d error!\n",
				 __func__, 0x8d6, name, i, attr->area2_key[i]);
			return 0x101;
		}
		if (attr->area3_key[i] > 64) {
			ak_print(10, 1, "[%s:%d] %s.area3_key[%d]:%d error!\n",
				 __func__, 0x8dc, name, i, attr->area3_key[i]);
			return 0x101;
		}
		if (attr->area4_key[i] > 64) {
			ak_print(10, 1, "[%s:%d] %s.area4_key[%d]:%d error!\n",
				 __func__, 0x8e2, name, i, attr->area4_key[i]);
			return 0x101;
		}
		if (attr->area5_key[i] > 64) {
			ak_print(10, 1, "[%s:%d] %s.area5_key[%d]:%d error!\n",
				 __func__, 0x8e8, name, i, attr->area5_key[i]);
			return 0x101;
		}
		if (attr->area6_key[i] > 64) {
			ak_print(10, 1, "[%s:%d] %s.area6_key[%d]:%d error!\n",
				 __func__, 0x8ee, name, i, attr->area6_key[i]);
			return 0x101;
		}
	}

	if (attr->hdr_uv_adjust_enable > 1) {
		ak_print(10, 1, "[%s:%d] %s.hdr_uv_adjust_enable:%d error!\n",
			 __func__, 0x8f9, name, attr->hdr_uv_adjust_enable);
		return 0x101;
	}
	if (attr->hdr_cnoise_suppress_yth1 > 0x3ff) {
		ak_print(10, 1, "[%s:%d] %s.hdr_cnoise_suppress_yth1:%d error!\n",
			 __func__, 0x903, name, attr->hdr_cnoise_suppress_yth1);
		return 0x101;
	}
	if (attr->hdr_cnoise_suppress_yth2 > 0x3ff) {
		ak_print(10, 1, "[%s:%d] %s.hdr_cnoise_suppress_yth2:%d error!\n",
			 __func__, 0x90a, name, attr->hdr_cnoise_suppress_yth2);
		return 0x101;
	}
	if (attr->hdr_cnoise_suppress_gain > 0x3ff) {
		ak_print(10, 1, "[%s:%d] %s.hdr_cnoise_suppress_gain:%d error!\n",
			 __func__, 0x911, name, attr->hdr_cnoise_suppress_gain);
		return 0x101;
	}
	return 0;
}

int ak_vpss_set_wdr_attr(int dev, struct vpss_wdr_attr *p_wdr)
{
	int i;

	/* The binary compares dev unsigned (bhi), so negative values are rejected. */
	if ((unsigned int)dev > 3) {
		ak_print(10, 1, "[%s:%d] dev:%d error!\n", __func__, 0x927, dev);
		return 0x101;
	}
	if (p_wdr == NULL) {
		ak_print(10, 1, "[%s:%d] p_wdr is null\n", __func__, 0x92d);
		return 0x100;
	}
	if ((unsigned int)p_wdr->wdr_mode > 1) {
		ak_print(10, 1, "[%s:%d] p_wdr->wdr_mode:%d error!\n", __func__,
			 0x933, p_wdr->wdr_mode);
		return 0x101;
	}
	if (check_wdr_params(&p_wdr->manual_wdr, 0) != 0) {
		ak_print(10, 1, "[%s:%d] check_wdr_params failed.\n", __func__,
			 0x93e);
		return 0x101;
	}
	for (i = 0; i < 16; i++) {
		if (check_wdr_params(&p_wdr->linkage_wdr[i], i + 1) != 0) {
			ak_print(10, 1, "[%s:%d] check_wdr_params failed.\n",
				 __func__, 0x94b);
			return 0x101;
		}
	}
	if (AK_ISP_set_wdr_attr(dev, p_wdr) != 0) {
		ak_print(10, 1, "[%s:%d] set wdr attr failed.\n", __func__,
			 0x954);
		return 0x109;
	}
	memcpy(g_wdr_attr + dev * sizeof(*p_wdr), p_wdr, sizeof(*p_wdr));
	g_wdr_init[dev] = 1;
	return 0;
}

int ak_vpss_get_weight_attr(int dev, struct vpss_isp_weight_attr *weight_attr)
{
	unsigned char exp_attr[0x720];
	int ret;

	if ((unsigned int)dev > 3) {
		ak_print(10, 1, "[%s:%d] dev:%d error!\n", __func__, 0x96a, dev);
		return 0x101;
	}
	if (weight_attr == NULL) {
		ak_print(10, 1, "[%s:%d] weight_attr is NULL\n", __func__, 0x970);
		return 0x100;
	}

	memset(exp_attr, 0, 0x720);
	ret = AK_ISP_get_exposure_attr(dev, exp_attr);
	if (ret == 0) {
		/* The 4-byte weight type sits at offset 0x128 of the ISP reply,
		 * the 0x400-byte weight table follows it at offset 0x12c. */
		weight_attr->ae_win_weight_type =
			*(enum vpss_isp_win_weight_type *)(exp_attr + 0x128);
		memcpy(weight_attr->win_weight, exp_attr + 0x12c, 0x400);
		return 0;
	}
	ak_print(10, 1, "[%s:%d] AK_ISP_get_exposure_attr failed.\n", __func__, 0x979);
	return 0x109;
}

int ak_vpss_set_weight_attr(int dev, struct vpss_isp_weight_attr *weight_attr)
{
	/*
	 * 0x720-byte driver exposure block: the weight type is the word at
	 * 0x128, followed by the four 8x16 weight tables.
	 */
	unsigned int exp_attr[0x720 / sizeof(unsigned int)];
	int i;
	int j;
	int k;

	if ((unsigned int)dev > 3) {
		ak_print(10, 1, "[%s:%d] dev:%d error!\n", __func__, 0x98f, dev);
		return 0x101;
	}
	if (weight_attr == NULL) {
		ak_print(10, 1, "[%s:%d] weight_attr is NULL\n", __func__,
			 0x995);
		return 0x100;
	}
	/* 3 (VPSS_AE_WGHT_END) is accepted. */
	if ((unsigned int)weight_attr->ae_win_weight_type > 3) {
		ak_print(10, 1,
			 "[%s:%d] weight_attr->ae_win_weight_type:%d error!\n",
			 __func__, 0x99d, weight_attr->ae_win_weight_type);
		return 0x101;
	}
	for (i = 0; i < 4; i++) {
		for (j = 0; j < 8; j++) {
			for (k = 0; k < 16; k++) {
				if (weight_attr->win_weight[i].zone_weight[j][k] > 15) {
					ak_print(10, 1,
						 "[%s:%d] weight_attr->win_weight[%d].zone_weight[%d][%d]:%d error!\n",
						 __func__, 0x9ae, i, j, k,
						 weight_attr->win_weight[i].zone_weight[j][k]);
					return 0x101;
				}
			}
		}
	}

	memset(exp_attr, 0, sizeof(exp_attr));
	if (AK_ISP_get_exposure_attr(dev, exp_attr) != 0) {
		ak_print(10, 1, "[%s:%d] AK_ISP_get_exposure_attr failed.\n",
			 __func__, 0x9ba);
		return 0x109;
	}
	exp_attr[0x128 / 4] = weight_attr->ae_win_weight_type;
	memcpy(&exp_attr[0x12c / 4], weight_attr->win_weight,
	       sizeof(weight_attr->win_weight));
	if (AK_ISP_set_exposure_attr(dev, exp_attr) != 0) {
		ak_print(10, 1, "[%s:%d] AK_ISP_set_exposure_attr failed.\n",
			 __func__, 0x9c5);
		return 0x109;
	}
	return 0;
}

int ak_vpss_get_rgb_average(int dev, unsigned int *r_avr, unsigned int *g_avr,
		unsigned int *b_avr)
{
	/*
	 * The driver AWB statistics block is 0x24a0 bytes. It starts with
	 * total_R[10], total_G[10], total_B[10] and total_cnt[10].
	 */
	uint32_t stat_info[0x24a0 / sizeof(uint32_t)];
	uint32_t total_cnt;

	if ((unsigned int)dev > 3) {
		ak_print(10, 1, "[%s:%d] dev:%d error!\n", __func__, 0x9da, dev);
		return 0x101;
	}
	if (r_avr == NULL || g_avr == NULL || b_avr == NULL) {
		ak_print(10, 1, "[%s:%d] param is NULL\n", __func__, 0x9e0);
		return 0x100;
	}

	memset(stat_info, 0, sizeof(stat_info));
	if (Ak_ISP_get_awb_stat_info(dev, stat_info) != 0) {
		ak_print(10, 1, "[%s:%d] Ak_ISP_get_awb_stat_info failed.\n",
			 __func__, 0x9e9);
		return 0x109;
	}

	/* Only the last (tenth) colour temperature entry is used. */
	total_cnt = stat_info[39];	/* total_cnt[9] */
	if (total_cnt == 0) {
		*r_avr = 0;
		*g_avr = 0;
		*b_avr = 0;
		return 0;
	}

	*r_avr = stat_info[9] / total_cnt;	/* total_R[9] */
	*g_avr = stat_info[19] / total_cnt;	/* total_G[9] */
	*b_avr = stat_info[29] / total_cnt;	/* total_B[9] */
	return 0;
}

int ak_vpss_get_wb_type(int dev, struct vpss_isp_wb_type_attr *wb_type)
{
	/*
	 * The ISP SDK fills a 0x7e0-byte block. The WB type is the 32-bit word
	 * at byte offset 0x8 of that block (word 2).
	 */
	uint32_t buf[0x7e0 / sizeof(uint32_t)];
	int ret;

	if ((unsigned int)dev > 3) {
		ak_print(10, 1, "[%s:%d] dev:%d error!\n", __func__, 0xa08, dev);
		return 0x101;
	}

	if (wb_type == NULL) {
		ak_print(10, 1, "[%s:%d] wb_type is NULL\n", __func__, 0xa0e);
		return 0x100;
	}

	memset(buf, 0, sizeof(buf));
	ret = AK_ISP_get_wb_attr(dev, buf);
	if (ret == 0) {
		wb_type->wb_type = (enum vpss_isp_op_type)buf[2];
		return 0;
	}

	ak_print(10, 1, "[%s:%d] AK_ISP_get_wb_attr failed.\n", __func__, 0xa17);
	return 0x109;
}

int ak_vpss_set_wb_type(int dev, const struct vpss_isp_wb_type_attr *wb_type)
{
	/* 0x7e0 bytes on the stack; the WB type is word 2 of the block. */
	unsigned int wb_buf[0x7e0 / sizeof(unsigned int)];

	if ((unsigned int)dev > 3) {
		ak_print(10, 1, "[%s:%d] dev:%d error!\n", __func__, 0xa2b, dev);
		return 0x101;
	}
	if (wb_type == NULL) {
		ak_print(10, 1, "[%s:%d] wb_type is NULL\n", __func__, 0xa31);
		return 0x100;
	}
	if ((unsigned int)wb_type->wb_type > 1) {
		ak_print(10, 1, "[%s:%d] wb_type:%d error!\n", __func__, 0xa37,
			 wb_type->wb_type);
		return 0x101;
	}

	memset(wb_buf, 0, sizeof(wb_buf));
	if (AK_ISP_get_wb_attr(dev, wb_buf) != 0) {
		ak_print(10, 1, "[%s:%d] AK_ISP_get_wb_attr failed.\n",
			 __func__, 0xa40);
		return 0x109;
	}
	wb_buf[2] = wb_type->wb_type;
	if (AK_ISP_set_wb_attr(dev, wb_buf) != 0) {
		ak_print(10, 1, "[%s:%d] AK_ISP_set_wb_attr failed.\n",
			 __func__, 0xa49);
		return 0x109;
	}
	return 0;
}

/*
 * The driver fills a 0x1c0c-byte buffer shaped like the 3D NR attribute:
 * the 4-byte mode at +0, the 0x1a0-byte manual block at +4 and the 0x1a00-byte
 * linkage block at +0x1a4. The copy-out goes to the same offsets of the caller.
 * Returns 0 on success, 0x109 when the driver fails, 0x101 for a bad dev and
 * 0x100 for a NULL pointer.
 */
int ak_vpss_get_3d_nr_attr(int dev, struct vpss_isp_3d_nr_attr *nr_3d_attr)
{
	unsigned char attr[0x1c0c];

	/* Unsigned test: a negative dev is rejected, as in stock. */
	if ((unsigned int)dev > 3) {
		ak_print(10, 1, "[%s:%d] dev:%d error!\n", __func__, 0xa5b, dev);
		return 0x101;
	}
	if (nr_3d_attr == NULL) {
		ak_print(10, 1, "[%s:%d] 3d_nr_attr is NULL\n", __func__, 0xa61);
		return 0x100;
	}

	memset(attr, 0, sizeof(attr));
	if (AK_ISP_get_3d_nr_attr(dev, attr) != 0) {
		ak_print(10, 1, "[%s:%d] AK_ISP_get_3d_nr_attr fail\n", __func__,
			 0xa6b);
		return 0x109;
	}
	memcpy((unsigned char *)nr_3d_attr + 4, attr + 4, 0x1a0);
	memcpy((unsigned char *)nr_3d_attr + 0x1a4, attr + 0x1a4, 0x1a00);
	memcpy(nr_3d_attr, attr, 4);
	return 0;
}

/*
 * Range check of one 3D NR parameter group. group_id 0 is manual_3d_nr and
 * 1..16 are linkage_3d_nr[group_id - 1]. ynr_calc_k is not checked.
 */
int check_3dnr_params(const struct vpss_isp_3d_nr *attr, unsigned int group_id)
{
	char name[32];
	int i;

	memset(name, 0, sizeof(name));

	if (group_id > 16) {
		ak_print(10, 1, "[%s:%d] group_id:%d error!\n", __func__, 0xa85,
			 group_id);
		return 0x101;
	}

	if (attr == NULL) {
		ak_print(10, 1, "[%s:%d] attr is NULL\n", __func__, 0xa8b);
		return 0x100;
	}

	if (group_id == 0)
		sprintf(name, "manual_3d_nr");
	else
		sprintf(name, "linkage_3d_nr[%d]", group_id - 1);

	if (attr->tnr_enable > 1) {
		ak_print(10, 1, "[%s:%d] %s.tnr_enable:%d error!\n", __func__,
			 0xaa2, name, attr->tnr_enable);
		return 0x101;
	}

	if (attr->update_ref > 1) {
		ak_print(10, 1, "[%s:%d] %s.update_ref:%d error!\n", __func__,
			 0xaac, name, attr->update_ref);
		return 0x101;
	}

	if (attr->tnr_refFrame_format > 2) {
		ak_print(10, 1, "[%s:%d] %s.tnr_refFrame_format:%d error!\n",
			 __func__, 0xab6, name, attr->tnr_refFrame_format);
		return 0x101;
	}

	if (attr->t_mf_th1 > 0x1fff) {
		ak_print(10, 1, "[%s:%d] %s.t_mf_th1:%d error!\n", __func__,
			 0xac0, name, attr->t_mf_th1);
		return 0x101;
	}

	if (attr->t_mf_th2 > 0x1fff) {
		ak_print(10, 1, "[%s:%d] %s.t_mf_th2:%d error!\n", __func__,
			 0xaca, name, attr->t_mf_th2);
		return 0x101;
	}

	if (attr->t_ex_mf > 0x7ff) {
		ak_print(10, 1, "[%s:%d] %s.t_ex_mf:%d error!\n", __func__,
			 0xad4, name, attr->t_ex_mf);
		return 0x101;
	}

	for (i = 0; i < 129; i++) {
		if (attr->statScale[i] > 15) {
			ak_print(10, 1, "[%s:%d] %s.statScale[%d]:%d error!\n",
				 __func__, 0xae2, name, i, attr->statScale[i]);
			return 0x101;
		}
	}

	for (i = 0; i < 16; i++) {
		if (attr->statScale_key[i] > 128) {
			ak_print(10, 1,
				 "[%s:%d] %s.statScale_key[%d]:%d error!\n",
				 __func__, 0xaec, name, i,
				 attr->statScale_key[i]);
			return 0x101;
		}
	}

	if (attr->ynr_k > 15) {
		ak_print(10, 1, "[%s:%d] %s.ynr_k:%d error!\n", __func__, 0xaf7,
			 name, attr->ynr_k);
		return 0x101;
	}

	for (i = 0; i < 17; i++) {
		if (attr->ynr_weight_tbl[i] > 0x3ff) {
			ak_print(10, 1,
				 "[%s:%d] %s.ynr_weight_tbl[%d]:%d error!\n",
				 __func__, 0xb03, name, i,
				 attr->ynr_weight_tbl[i]);
			return 0x101;
		}
	}

	if (attr->ylp_k1 > 15) {
		ak_print(10, 1, "[%s:%d] %s.ylp_k1:%d error!\n", __func__,
			 0xb0e, name, attr->ylp_k1);
		return 0x101;
	}

	if (attr->ylp_k2 > 15) {
		ak_print(10, 1, "[%s:%d] %s.ylp_k2:%d error!\n", __func__,
			 0xb18, name, attr->ylp_k2);
		return 0x101;
	}

	if (attr->t_y_th1 > 0x1ff) {
		ak_print(10, 1, "[%s:%d] %s.t_y_th1:%d error!\n", __func__,
			 0xb22, name, attr->t_y_th1);
		return 0x101;
	}

	if (attr->t_y_th2 > 0x1ff) {
		ak_print(10, 1, "[%s:%d] %s.t_y_th2:%d error!\n", __func__,
			 0xb2c, name, attr->t_y_th2);
		return 0x101;
	}

	if (attr->t_y_low > 127) {
		ak_print(10, 1, "[%s:%d] %s.t_y_low:%d error!\n", __func__,
			 0xb36, name, attr->t_y_low);
		return 0x101;
	}

	if (attr->t_y_low2 > 127) {
		ak_print(10, 1, "[%s:%d] %s.t_y_low2:%d error!\n", __func__,
			 0xb40, name, attr->t_y_low2);
		return 0x101;
	}

	if (attr->t_y_k1 > 127) {
		ak_print(10, 1, "[%s:%d] %s.t_y_k1:%d error!\n", __func__,
			 0xb4a, name, attr->t_y_k1);
		return 0x101;
	}

	if (attr->t_y_k2 > 127) {
		ak_print(10, 1, "[%s:%d] %s.t_y_k2:%d error!\n", __func__,
			 0xb54, name, attr->t_y_k2);
		return 0x101;
	}

	if (attr->t_y_ex_k > 15) {
		ak_print(10, 1, "[%s:%d] %s.t_y_ex_k:%d error!\n", __func__,
			 0xb5e, name, attr->t_y_ex_k);
		return 0x101;
	}

	if (attr->t_y_kslop > 127) {
		ak_print(10, 1, "[%s:%d] %s.t_y_kslop:%d error!\n", __func__,
			 0xb68, name, attr->t_y_kslop);
		return 0x101;
	}

	if (attr->t_y_kslop2 > 127) {
		ak_print(10, 1, "[%s:%d] %s.t_y_kslop2:%d error!\n", __func__,
			 0xb72, name, attr->t_y_kslop2);
		return 0x101;
	}

	if (attr->y_minstep > 15) {
		ak_print(10, 1, "[%s:%d] %s.y_minstep:%d error!\n", __func__,
			 0xb7c, name, attr->y_minstep);
		return 0x101;
	}

	if (attr->t_y_src_choose_k_th > 127) {
		ak_print(10, 1, "[%s:%d] %s.t_y_src_choose_k_th:%d error!\n",
			 __func__, 0xb86, name, attr->t_y_src_choose_k_th);
		return 0x101;
	}

	if (attr->t_y_uvassist > 1) {
		ak_print(10, 1, "[%s:%d] %s.t_y_uvassist:%d error!\n", __func__,
			 0xb90, name, attr->t_y_uvassist);
		return 0x101;
	}

	if (attr->uvnr_k > 15) {
		ak_print(10, 1, "[%s:%d] %s.uvnr_k:%d error!\n", __func__,
			 0xb9a, name, attr->uvnr_k);
		return 0x101;
	}

	if (attr->uvlp_k1 > 15) {
		ak_print(10, 1, "[%s:%d] %s.uvlp_k1:%d error!\n", __func__,
			 0xba4, name, attr->uvlp_k1);
		return 0x101;
	}

	if (attr->uvlp_k2 > 15) {
		ak_print(10, 1, "[%s:%d] %s.uvlp_k2:%d error!\n", __func__,
			 0xbae, name, attr->uvlp_k2);
		return 0x101;
	}

	if (attr->t_uv_th1 > 0x1ff) {
		ak_print(10, 1, "[%s:%d] %s.t_uv_th1:%d error!\n", __func__,
			 0xbb8, name, attr->t_uv_th1);
		return 0x101;
	}

	if (attr->t_uv_th2 > 0x1ff) {
		ak_print(10, 1, "[%s:%d] %s.t_uv_th2:%d error!\n", __func__,
			 0xbc2, name, attr->t_uv_th2);
		return 0x101;
	}

	if (attr->t_uv_diff_scale > 15) {
		ak_print(10, 1, "[%s:%d] %s.t_uv_diff_scale:%d error!\n",
			 __func__, 0xbcc, name, attr->t_uv_diff_scale);
		return 0x101;
	}

	if (attr->t_uv_k_low > 127) {
		ak_print(10, 1, "[%s:%d] %s.t_uv_k_low:%d error!\n", __func__,
			 0xbd6, name, attr->t_uv_k_low);
		return 0x101;
	}

	if (attr->t_uv_k_low2 > 127) {
		ak_print(10, 1, "[%s:%d] %s.t_uv_k_low2:%d error!\n", __func__,
			 0xbe0, name, attr->t_uv_k_low2);
		return 0x101;
	}

	if (attr->t_uv_k1 > 127) {
		ak_print(10, 1, "[%s:%d] %s.t_uv_k1:%d error!\n", __func__,
			 0xbea, name, attr->t_uv_k1);
		return 0x101;
	}

	if (attr->t_uv_k2 > 127) {
		ak_print(10, 1, "[%s:%d] %s.t_uv_k2:%d error!\n", __func__,
			 0xbf4, name, attr->t_uv_k2);
		return 0x101;
	}

	if (attr->t_uv_ex_k > 15) {
		ak_print(10, 1, "[%s:%d] %s.t_uv_ex_k:%d error!\n", __func__,
			 0xbfe, name, attr->t_uv_ex_k);
		return 0x101;
	}

	if (attr->t_uv_kslop > 127) {
		ak_print(10, 1, "[%s:%d] %s.t_uv_kslop:%d error!\n", __func__,
			 0xc08, name, attr->t_uv_kslop);
		return 0x101;
	}

	if (attr->t_uv_kslop2 > 127) {
		ak_print(10, 1, "[%s:%d] %s.t_uv_kslop2:%d error!\n", __func__,
			 0xc12, name, attr->t_uv_kslop2);
		return 0x101;
	}

	if (attr->t_uv_minstep > 15) {
		ak_print(10, 1, "[%s:%d] %s.t_uv_minstep:%d error!\n", __func__,
			 0xc1c, name, attr->t_uv_minstep);
		return 0x101;
	}

	if (attr->t_uv_src_choose_k_th > 127) {
		ak_print(10, 1, "[%s:%d] %s.t_uv_src_choose_k_th:%d error!\n",
			 __func__, 0xc26, name, attr->t_uv_src_choose_k_th);
		return 0x101;
	}

	if (attr->sharp_k_th > 127) {
		ak_print(10, 1, "[%s:%d] %s.sharp_k_th:%d error!\n", __func__,
			 0xc30, name, attr->sharp_k_th);
		return 0x101;
	}

	if (attr->sharp_factor_slop > 15) {
		ak_print(10, 1, "[%s:%d] %s.sharp_factor_slop:%d error!\n",
			 __func__, 0xc3a, name, attr->sharp_factor_slop);
		return 0x101;
	}

	if (attr->sharp_factor_max > 15) {
		ak_print(10, 1, "[%s:%d] %s.sharp_factor_max:%d error!\n",
			 __func__, 0xc44, name, attr->sharp_factor_max);
		return 0x101;
	}

	if (attr->motion_filter > 15) {
		ak_print(10, 1, "[%s:%d] %s.motion_filter:%d error!\n",
			 __func__, 0xc4e, name, attr->motion_filter);
		return 0x101;
	}

	if (attr->md_th > 0xffff) {
		ak_print(10, 1, "[%s:%d] %s.md_th:%d error!\n", __func__, 0xc58,
			 name, attr->md_th);
		return 0x101;
	}

	if (attr->tnr_debug_output > 1) {
		ak_print(10, 1, "[%s:%d] %s.tnr_debug_output:%d error!\n",
			 __func__, 0xc62, name, attr->tnr_debug_output);
		return 0x101;
	}

	if (attr->tnr_ref_statistic_en > 1) {
		ak_print(10, 1, "[%s:%d] %s.tnr_ref_statistic_en:%d error!\n",
			 __func__, 0xc6c, name, attr->tnr_ref_statistic_en);
		return 0x101;
	}

	return 0;
}

int ak_vpss_set_3d_nr_attr(int dev, const struct vpss_isp_3d_nr_attr *nr_3d_attr)
{
	/* The ISP attribute block is 0x1c0c bytes, larger than the public one. */
	unsigned char isp_attr[0x1c0c] __attribute__((aligned(4)));
	int i;

	if ((unsigned int)dev > 3) {
		ak_print(10, 1, "[%s:%d] dev:%d error!\n", __func__, 0xc7f, dev);
		return 0x101;
	}
	if (nr_3d_attr == NULL) {
		ak_print(10, 1, "[%s:%d] 3d_nr_attr is NULL\n", __func__, 0xc85);
		return 0x100;
	}
	if ((unsigned int)nr_3d_attr->_3d_nr_mode > 1) {
		ak_print(10, 1, "[%s:%d] _3d_nr_mode:%d error!\n", __func__,
			 0xc90, nr_3d_attr->_3d_nr_mode);
		return 0x101;
	}

	/* The "set failed" message is also used for a failed range check. */
	if (check_3dnr_params(&nr_3d_attr->manual_3d_nr, 0) != 0) {
		ak_print(10, 1, "[%s:%d] AK_ISP_set_3d_nr_attr failed.\n",
			 __func__, 0xc9b);
		return 0x101;
	}
	for (i = 0; i < 16; i++) {
		if (check_3dnr_params(&nr_3d_attr->linkage_3d_nr[i],
				      i + 1) != 0) {
			ak_print(10, 1,
				 "[%s:%d] AK_ISP_set_3d_nr_attr failed.\n",
				 __func__, 0xca8);
			return 0x101;
		}
	}

	memset(isp_attr, 0, sizeof(isp_attr));
	if (AK_ISP_get_3d_nr_attr(dev, isp_attr) != 0) {
		ak_print(10, 1, "[%s:%d] AK_ISP_get_3d_nr_attr fail\n",
			 __func__, 0xcb3);
		return 0x109;
	}

	memcpy(isp_attr + 4, &nr_3d_attr->manual_3d_nr,
	       sizeof(nr_3d_attr->manual_3d_nr));
	memcpy(isp_attr + 4 + sizeof(nr_3d_attr->manual_3d_nr),
	       nr_3d_attr->linkage_3d_nr, sizeof(nr_3d_attr->linkage_3d_nr));
	memcpy(isp_attr, nr_3d_attr, 4);

	/*
	 * Vendor bug: the caller's structure is passed here, not the merged
	 * isp_attr block built above.
	 */
	if (AK_ISP_set_3d_nr_attr(dev, (void *)nr_3d_attr) != 0) {
		ak_print(10, 1, "[%s:%d] AK_ISP_set_3d_nr_attr failed.\n",
			 __func__, 0xcbf);
		return 0x109;
	}
	return 0;
}

int ak_vpss_get_3dnr_rc_all(int dev, struct ak_vpss_3d_nr_rc *rc_all)
{
	if ((unsigned int)dev > 3) {
		ak_print(10, 1, "[%s:%d] dev:%d error!\n", __func__, 0xcd2, dev);
		return 0x101;
	}

	if (rc_all == NULL) {
		ak_print(10, 1, "[%s:%d] rc is NULL\n", __func__, 0xcd8);
		return 0x100;
	}

	if (isp_get_3dnr_rc(dev, rc_all) != 0) {
		ak_print(10, 1, "[%s:%d] ak_vpss_get_3dnr_rc_all fail\n", __func__, 0xcdf);
		return 0x109;
	}

	return 0;
}

/*
 * Updates the 3DNR rate control settings of one group: manual, one of the 16
 * linkage entries, or (VPSS_GRP_ALL) every entry.
 */
int ak_vpss_set_3dnr_rc(int dev, enum vpss_isp_grp grp,
		struct vpss_isp_3d_nr_rc *rc)
{
	struct ak_vpss_3d_nr_rc rc_all;
	int i;

	if ((unsigned int)dev > 3) {
		ak_print(10, 1, "[%s:%d] dev:%d error!\n", __func__, 0xcf1,
			 dev);
		return 0x101;
	}
	if ((unsigned int)grp > VPSS_GRP_ALL) {
		ak_print(10, 1, "[%s:%d] grp:%d is error\n", __func__, 0xcf7,
			 grp);
		return 0x101;
	}
	if (rc == NULL) {
		ak_print(10, 1, "[%s:%d] rc is NULL\n", __func__, 0xcfd);
		return 0x100;
	}
	if (rc->tnr_ref_rc_enable > 1) {
		ak_print(10, 1, "[%s:%d] tnr_ref_rc_enable:%d is error\n",
			 __func__, 0xd03, rc->tnr_ref_rc_enable);
		return 0x101;
	}
	/* Vendor bug: the next two messages also name tnr_ref_rc_enable. */
	if (rc->tnr_refy_rc_bit > 255) {
		ak_print(10, 1, "[%s:%d] tnr_ref_rc_enable:%d is error\n",
			 __func__, 0xd09, rc->tnr_refy_rc_bit);
		return 0x101;
	}
	if (rc->tnr_refuv_rc_bit > 255) {
		ak_print(10, 1, "[%s:%d] tnr_ref_rc_enable:%d is error\n",
			 __func__, 0xd0f, rc->tnr_refuv_rc_bit);
		return 0x101;
	}

	memset(&rc_all, 0, sizeof(rc_all));
	if (isp_get_3dnr_rc(dev, &rc_all) != 0) {
		ak_print(10, 1, "[%s:%d] isp_get_3dnr_rc fail\n", __func__,
			 0xd18);
		return 0x109;
	}

	if (grp == VPSS_GRP_MANUAL) {
		memcpy(&rc_all.manual_3dnr_ref_rc, rc, sizeof(*rc));
	} else if (grp == VPSS_GRP_ALL) {
		memcpy(&rc_all.manual_3dnr_ref_rc, rc, sizeof(*rc));
		for (i = 0; i < 16; i++)
			memcpy(&rc_all.linkage_3dnr_ref_rc[i], rc,
			       sizeof(*rc));
	} else {
		memcpy(&rc_all.linkage_3dnr_ref_rc[grp - 1], rc, sizeof(*rc));
	}

	if (isp_set_3dnr_rc(dev, &rc_all) != 0) {
		ak_print(10, 1, "[%s:%d] ak_vpss_set_3dnr_rc fail\n", __func__,
			 0xd30);
		return 0x109;
	}
	return 0;
}

int ak_vpss_get_mwb_attr(int dev, struct vpss_isp_mwb_attr *mwb_attr)
{
	/* 0x7e0 bytes on the stack, at sp+8 in the binary. */
	unsigned char wb_buf[2016];
	int ret;

	/* The binary compares dev unsigned (bhi), so negative values are rejected too. */
	if ((unsigned int)dev > 3) {
		ak_print(10, 1, "[%s:%d] dev:%d error!\n", __func__, 0xd43, dev);
		return 0x101;
	}
	if (mwb_attr == NULL) {
		ak_print(10, 1, "[%s:%d] mwb_attr is NULL\n", __func__, 0xd49);
		return 0x100;
	}
	memset(wb_buf, 0, sizeof(wb_buf));
	ret = AK_ISP_get_wb_attr(dev, wb_buf);
	if (ret == 0) {
		/* The 12-byte mwb_attr payload starts at wb_buf + 12. */
		memcpy(mwb_attr, wb_buf + 12, 12);
		return 0;
	}
	ak_print(10, 1, "[%s:%d] AK_ISP_get_wb_attr failed.\n", __func__, 0xd52);
	return 0x109;
}

int ak_vpss_set_mwb_attr(int dev, const struct vpss_isp_mwb_attr *mwb_attr)
{
	/* 0x7e0-byte driver white-balance block; the manual gains start at 12. */
	unsigned char wb_attr[0x7e0];

	if ((unsigned int)dev > 3) {
		ak_print(10, 1, "[%s:%d] dev:%d error!\n", __func__, 0xd66, dev);
		return 0x101;
	}
	if (mwb_attr == NULL) {
		ak_print(10, 1, "[%s:%d] mwb_attr is NULL\n", __func__, 0xd6c);
		return 0x100;
	}
	if (mwb_attr->r_gain > 4095 || mwb_attr->g_gain > 4095 ||
	    mwb_attr->b_gain > 4095) {
		ak_print(10, 1,
			 "[%s:%d] gain must in [0, 4095]:%u, %u, %u error!\n",
			 __func__, 0xd77, mwb_attr->r_gain, mwb_attr->g_gain,
			 mwb_attr->b_gain);
		return 0x101;
	}
	if ((unsigned short)(mwb_attr->r_offset + 512) > 1023 ||
	    (unsigned short)(mwb_attr->g_offset + 512) > 1023 ||
	    (unsigned short)(mwb_attr->b_offset + 512) > 1023) {
		ak_print(10, 1,
			 "[%s:%d] offset must in [-512, 511]:%d, %d, %d error!\n",
			 __func__, 0xd83, mwb_attr->r_offset,
			 mwb_attr->g_offset, mwb_attr->b_offset);
		return 0x101;
	}

	memset(wb_attr, 0, sizeof(wb_attr));
	if (AK_ISP_get_wb_attr(dev, wb_attr) != 0) {
		ak_print(10, 1, "[%s:%d] AK_ISP_get_wb_attr failed.\n",
			 __func__, 0xd8c);
		return 0x109;
	}
	memcpy(wb_attr + 12, mwb_attr, sizeof(*mwb_attr));
	if (AK_ISP_set_wb_attr(dev, wb_attr) != 0) {
		ak_print(10, 1, "[%s:%d] AK_ISP_set_wb_attr failed.\n",
			 __func__, 0xd95);
		return 0x109;
	}
	return 0;
}

int ak_vpss_get_awb_attr(int dev, struct vpss_isp_awb_attr *awb_attr)
{
	/* 0x7e0 bytes on the stack, at sp+8 in the binary. */
	unsigned char wb_buf[2016];
	int ret;

	/* The binary compares dev unsigned (bhi), so negative values are rejected too. */
	if ((unsigned int)dev > 3) {
		ak_print(10, 1, "[%s:%d] dev:%d error!\n", __func__, 0xda7, dev);
		return 0x101;
	}
	if (awb_attr == NULL) {
		ak_print(10, 1, "[%s:%d] awb_attr is NULL\n", __func__, 0xdad);
		return 0x100;
	}
	memset(wb_buf, 0, sizeof(wb_buf));
	ret = AK_ISP_get_wb_attr(dev, wb_buf);
	if (ret == 0) {
		/* The awb payload is 0x7c8 bytes, starting at wb_buf + 24. */
		memcpy(awb_attr, wb_buf + 24, 0x7c8);
		return 0;
	}
	ak_print(10, 1, "[%s:%d] AK_ISP_get_wb_attr failed.\n", __func__, 0xdb6);
	return 0x109;
}

int ak_vpss_set_awb_attr(int dev, const struct vpss_isp_awb_attr *awb_attr)
{
	/* 0x7e0-byte driver white-balance block; the AWB settings start at 24. */
	unsigned char wb_attr[0x7e0];
	const VPSS_ISP_AWB_STAT_CALIB_PARA *calib;
	int i, j;

	if ((unsigned int)dev > 3) {
		ak_print(10, 1, "[%s:%d] dev:%d error!\n", __func__, 0xdca, dev);
		return 0x101;
	}
	if (awb_attr == NULL) {
		ak_print(10, 1, "[%s:%d] awb_attr is NULL\n", __func__, 0xdd0);
		return 0x100;
	}

	for (i = 0; i < 16; i++) {
		if (awb_attr->g_weight[i] > 15) {
			ak_print(10, 1,
				 "[%s:%d] awb_attr->g_weight[%d]:%d error!\n",
				 __func__, 0xdde, i, awb_attr->g_weight[i]);
			return 0x101;
		}
	}
	if (awb_attr->y_low > 255) {
		ak_print(10, 1, "[%s:%d] awb_attr->y_low:%d error!\n",
			 __func__, 0xde8, awb_attr->y_low);
		return 0x101;
	}
	if (awb_attr->y_high > 255) {
		ak_print(10, 1, "[%s:%d] awb_attr->y_high:%d error!\n",
			 __func__, 0xdf1, awb_attr->y_high);
		return 0x101;
	}
	if (awb_attr->err_est > 255) {
		ak_print(10, 1, "[%s:%d] awb_attr->err_est:%d error!\n",
			 __func__, 0xdfa, awb_attr->err_est);
		return 0x101;
	}
	if (awb_attr->awb_iso_track_enable > 1) {
		ak_print(10, 1,
			 "[%s:%d] awb_attr->awb_iso_track_enable:%d error!\n",
			 __func__, 0xe04, awb_attr->awb_iso_track_enable);
		return 0x101;
	}
	if (awb_attr->auto_wb_step > 255) {
		ak_print(10, 1, "[%s:%d] awb_attr->auto_wb_step:%d error!\n",
			 __func__, 0xe0e, awb_attr->auto_wb_step);
		return 0x101;
	}

	for (i = 0; i < 16; i++) {
		calib = &awb_attr->awb_stat_calib_para[i];
		for (j = 0; j < 10; j++) {
			if (calib->gr_low[j] > 1023) {
				ak_print(10, 1,
					 "[%s:%d] awb_attr->awb_stat_calib_para[%d].gr_low[%d]:%d error!\n",
					 __func__, 0xe1d, i, j,
					 calib->gr_low[j]);
				return 0x101;
			}
			if (calib->gb_low[j] > 1023) {
				ak_print(10, 1,
					 "[%s:%d] awb_attr->awb_stat_calib_para[%d].gb_low[%d]:%d error!\n",
					 __func__, 0xe24, i, j,
					 calib->gb_low[j]);
				return 0x101;
			}
			if (calib->gr_high[j] > 1023) {
				ak_print(10, 1,
					 "[%s:%d] awb_attr->awb_stat_calib_para[%d].gr_high[%d]:%d error!\n",
					 __func__, 0xe2b, i, j,
					 calib->gr_high[j]);
				return 0x101;
			}
			if (calib->gb_high[j] > 1023) {
				ak_print(10, 1,
					 "[%s:%d] awb_attr->awb_stat_calib_para[%d].gb_high[%d]:%d error!\n",
					 __func__, 0xe32, i, j,
					 calib->gb_high[j]);
				return 0x101;
			}
			if (calib->rb_low[j] > 1023) {
				ak_print(10, 1,
					 "[%s:%d] awb_attr->awb_stat_calib_para[%d].rb_low[%d]:%d error!\n",
					 __func__, 0xe39, i, j,
					 calib->rb_low[j]);
				return 0x101;
			}
			if (calib->rb_high[j] > 1023) {
				ak_print(10, 1,
					 "[%s:%d] awb_attr->awb_stat_calib_para[%d].rb_high[%d]:%d error!\n",
					 __func__, 0xe40, i, j,
					 calib->rb_high[j]);
				return 0x101;
			}
		}
	}

	/* total_cnt_thresh is not range checked. */
	if (awb_attr->colortemp_stable_cnt_thresh > 255) {
		ak_print(10, 1,
			 "[%s:%d] awb_attr->colortemp_stable_cnt_thresh:%d error!\n",
			 __func__, 0xe4d,
			 awb_attr->colortemp_stable_cnt_thresh);
		return 0x101;
	}
	for (i = 0; i < 10; i++) {
		if (awb_attr->colortemp_envi[i] > 8) {
			ak_print(10, 1,
				 "[%s:%d] awb_attr->colortemp_envi[%d]:%d error!\n",
				 __func__, 0xe5a, i,
				 awb_attr->colortemp_envi[i]);
			return 0x101;
		}
	}
	if ((unsigned int)awb_attr->alg_type > 4) {
		ak_print(10, 1, "[%s:%d] awb_attr->alg_type:%d error!\n",
			 __func__, 0xe65, awb_attr->alg_type);
		return 0x101;
	}

	memset(wb_attr, 0, sizeof(wb_attr));
	if (AK_ISP_get_wb_attr(dev, wb_attr) != 0) {
		ak_print(10, 1, "[%s:%d] AK_ISP_get_wb_attr failed.\n",
			 __func__, 0xe6e);
		return 0x109;
	}
	memcpy(wb_attr + 24, awb_attr, sizeof(*awb_attr));
	if (AK_ISP_set_wb_attr(dev, wb_attr) != 0) {
		ak_print(10, 1, "[%s:%d] AK_ISP_set_wb_attr failed.\n",
			 __func__, 0xe77);
		return 0x109;
	}
	return 0;
}

int ak_vpss_get_exp_type(int dev, struct vpss_isp_exp_type *exp_type)
{
	/* 0x720 bytes on the stack, at sp+8 in the binary. Word-aligned for the word read. */
	unsigned int exp_buf[456];
	int ret;

	/* The binary compares dev unsigned (bhi), so negative values are rejected too. */
	if ((unsigned int)dev > 3) {
		ak_print(10, 1, "[%s:%d] dev:%d error!\n", __func__, 0xe8a, dev);
		return 0x101;
	}
	if (exp_type == NULL) {
		ak_print(10, 1, "[%s:%d] exp_type is NULL\n", __func__, 0xe90);
		return 0x100;
	}
	memset(exp_buf, 0, sizeof(exp_buf));
	ret = AK_ISP_get_exposure_attr(dev, exp_buf);
	if (ret == 0) {
		/* The exp type is the word at exp_buf + 8 (sp+16). */
		exp_type->exp_type = (enum vpss_isp_op_type)exp_buf[2];
		return 0;
	}
	ak_print(10, 1, "[%s:%d] AK_ISP_get_exposure_attr failed.\n", __func__, 0xe99);
	return 0x109;
}

int ak_vpss_set_exp_type(int dev, const struct vpss_isp_exp_type *exp_type)
{
	/* 0x720 bytes on the stack; the exp type is word 2 of the block. */
	unsigned int exp_buf[0x720 / sizeof(unsigned int)];

	if ((unsigned int)dev > 3) {
		ak_print(10, 1, "[%s:%d] dev:%d error!\n", __func__, 0xecc, dev);
		return 0x101;
	}
	if (exp_type == NULL) {
		ak_print(10, 1, "[%s:%d] exp_type is NULL\n", __func__, 0xed2);
		return 0x100;
	}
	if ((unsigned int)exp_type->exp_type > 1) {
		ak_print(10, 1, "[%s:%d] exp_type->exp_type:%d error!\n",
			 __func__, 0xedc, exp_type->exp_type);
		return 0x101;
	}

	memset(exp_buf, 0, sizeof(exp_buf));
	if (AK_ISP_get_exposure_attr(dev, exp_buf) != 0) {
		ak_print(10, 1, "[%s:%d] AK_ISP_get_exposure_attr failed.\n",
			 __func__, 0xee5);
		return 0x109;
	}
	exp_buf[2] = exp_type->exp_type;
	if (AK_ISP_set_exposure_attr(dev, exp_buf) != 0) {
		ak_print(10, 1, "[%s:%d] AK_ISP_set_exposure_attr failed.\n",
			 __func__, 0xeee);
		return 0x109;
	}
	return 0;
}

int ak_vpss_get_sensor_reg(int dev, struct vpss_isp_sensor_reg_info *sensor_reg_info)
{
	if ((unsigned int)dev > 3) {
		ak_print(10, 1, "[%s:%d] dev:%d error!\n", __func__, 0xf00, dev);
		return 0x101;
	}

	/* The message says ae_run_info although the argument is
	 * sensor_reg_info: vendor copy-paste, kept as in the binary. */
	if (sensor_reg_info == NULL) {
		ak_print(10, 1, "[%s:%d] ae_run_info is NULL\n", __func__, 0xf06);
		return 0x100;
	}

	if (Ak_ISP_Sensor_Get_Reg(dev, sensor_reg_info) != 0) {
		ak_print(10, 1, "[%s:%d] Ak_ISP_Sensor_Get_Reg failed.\n", __func__, 0xf0d);
		return 0x109;
	}

	return 0;
}

int ak_vpss_get_lsc_attr(int dev, struct vpss_lsc_attr *lsc)
{
	if ((unsigned int)dev > 3) {
		ak_print(10, 1, "[%s:%d] dev:%d error!\n", __func__, 0xf1f, dev);
		return 0x101;
	}

	if (lsc == NULL) {
		ak_print(10, 1, "[%s:%d] lsc is NULL\n", __func__, 0xf25);
		return 0x100;
	}

	if (AK_ISP_get_lsc_attr(dev, lsc) != 0) {
		ak_print(10, 1, "[%s:%d] AK_ISP_get_lsc_attr failed.\n", __func__, 0xf2c);
		return 0x109;
	}

	return 0;
}

int ak_vpss_set_lsc_attr(int dev, const struct vpss_lsc_attr *lsc)
{
	int i;

	if ((unsigned int)dev > 3) {
		ak_print(10, 1, "[%s:%d] dev:%d error!\n", __func__, 0xf3e,
			 dev);
		return 0x101;
	}
	if (lsc == NULL) {
		ak_print(10, 1, "[%s:%d] lsc is NULL\n", __func__, 0xf44);
		return 0x100;
	}
	if (lsc->enable > 1) {
		ak_print(10, 1, "[%s:%d] enable:%d error!\n", __func__, 0xf4d,
			 lsc->enable);
		return 0x101;
	}
	if (lsc->xref > 4096 || lsc->yref > 4096) {
		ak_print(10, 1, "[%s:%d] xref, yref:%d, %d error!\n",
			 __func__, 0xf57, lsc->xref, lsc->yref);
		return 0x101;
	}
	if (lsc->lsc_shift > 15) {
		ak_print(10, 1, "[%s:%d] lsc_shift:%d error!\n", __func__,
			 0xf60, lsc->lsc_shift);
		return 0x101;
	}

	for (i = 0; i < 10; i++) {
		if (lsc->lsc_r_coef.coef_b[i] > 255) {
			ak_print(10, 1,
				 "[%s:%d] lsc->lsc_r_coef.coef_b[%d]:%d error!\n",
				 __func__, 0xf6e, i,
				 lsc->lsc_r_coef.coef_b[i]);
			return 0x101;
		}
		if (lsc->lsc_r_coef.coef_c[i] > 1023) {
			ak_print(10, 1,
				 "[%s:%d] lsc->lsc_r_coef.coef_c[%d]:%d error!\n",
				 __func__, 0xf74, i,
				 lsc->lsc_r_coef.coef_c[i]);
			return 0x101;
		}
		if (lsc->lsc_gr_coef.coef_b[i] > 255) {
			ak_print(10, 1,
				 "[%s:%d] lsc->lsc_gr_coef.coef_b[%d]:%d error!\n",
				 __func__, 0xf7a, i,
				 lsc->lsc_gr_coef.coef_b[i]);
			return 0x101;
		}
		if (lsc->lsc_gr_coef.coef_c[i] > 1023) {
			ak_print(10, 1,
				 "[%s:%d] lsc->lsc_gr_coef.coef_c[%d]:%d error!\n",
				 __func__, 0xf80, i,
				 lsc->lsc_gr_coef.coef_c[i]);
			return 0x101;
		}
		if (lsc->lsc_gb_coef.coef_b[i] > 255) {
			ak_print(10, 1,
				 "[%s:%d] lsc->lsc_gb_coef.coef_b[%d]:%d error!\n",
				 __func__, 0xf86, i,
				 lsc->lsc_gb_coef.coef_b[i]);
			return 0x101;
		}
		if (lsc->lsc_gb_coef.coef_c[i] > 1023) {
			ak_print(10, 1,
				 "[%s:%d] lsc->lsc_gb_coef.coef_c[%d]:%d error!\n",
				 __func__, 0xf8c, i,
				 lsc->lsc_gb_coef.coef_c[i]);
			return 0x101;
		}
		if (lsc->lsc_b_coef.coef_b[i] > 255) {
			ak_print(10, 1,
				 "[%s:%d] lsc->lsc_b_coef.coef_b[%d]:%d error!\n",
				 __func__, 0xf92, i,
				 lsc->lsc_b_coef.coef_b[i]);
			return 0x101;
		}
		if (lsc->lsc_b_coef.coef_c[i] > 1023) {
			ak_print(10, 1,
				 "[%s:%d] lsc->lsc_b_coef.coef_c[%d]:%d error!\n",
				 __func__, 0xf98, i,
				 lsc->lsc_b_coef.coef_c[i]);
			return 0x101;
		}
	}

	for (i = 0; i < 10; i++) {
		if (lsc->range[i] > 1023) {
			ak_print(10, 1, "[%s:%d] lsc->range[%d]:%d error!\n",
				 __func__, 0xfa4, i, lsc->range[i]);
			return 0x101;
		}
	}

	if (lsc->lsc_mode > 1) {
		ak_print(10, 1, "[%s:%d] lsc_mode:%d error!\n", __func__,
			 0xfae, lsc->lsc_mode);
		return 0x101;
	}

	for (i = 0; i < 17; i++) {
		if (lsc->linkage_strength[i] > 100) {
			ak_print(10, 1,
				 "[%s:%d] lsc->linkage_strength[%d]:%d error!\n",
				 __func__, 0xfba, i, lsc->linkage_strength[i]);
			return 0x101;
		}
	}

	if (AK_ISP_set_lsc_attr(dev, (void *)lsc) != 0) {
		ak_print(10, 1, "[%s:%d] AK_ISP_set_lsc_attr failed.\n",
			 __func__, 0xfc2);
		return 0x109;
	}
	return 0;
}

int ak_vpss_get_ex_zweight_attr(int dev, struct vpss_isp_ex_zweight_attr *ex_zweight)
{
	if ((unsigned int)dev > 3) {
		ak_print(10, 1, "[%s:%d] dev:%d error!\n", __func__, 0xfd5, dev);
		return 0x101;
	}

	if (ex_zweight == NULL) {
		ak_print(10, 1, "[%s:%d] ex_zweight is NULL\n", __func__, 0xfdb);
		return 0x100;
	}

	if (AK_ISP_get_ex_zweight_attr(dev, ex_zweight) != 0) {
		ak_print(10, 1, "[%s:%d] AK_ISP_get_ex_zweight_attr failed.\n", __func__, 0xfe2);
		return 0x109;
	}

	return 0;
}

int ak_vpss_set_ex_zweight_attr(int dev,
		struct vpss_isp_ex_zweight_attr *ex_zweight)
{
	int i, j;

	if ((unsigned int)dev > 3) {
		ak_print(10, 1, "[%s:%d] dev:%d error!\n", __func__, 0xff4, dev);
		return 0x101;
	}
	if (ex_zweight == NULL) {
		ak_print(10, 1, "[%s:%d] ex_zweight is NULL\n", __func__, 0xffa);
		return 0x100;
	}
	if (ex_zweight->ex_zone_weight_str > 15) {
		ak_print(10, 1,
			 "[%s:%d] ex_zweight->ex_zone_weight_str:%d error!\n",
			 __func__, 0x1001, ex_zweight->ex_zone_weight_str);
		return 0x101;
	}
	for (i = 0; i < 8; i++) {
		for (j = 0; j < 16; j++) {
			if (ex_zweight->win_weight[i][j] > 1) {
				ak_print(10, 1,
					 "[%s:%d] ex_zweight->win_weight[%d][%d]:%d error!\n",
					 __func__, 0x100d, i, j,
					 ex_zweight->win_weight[i][j]);
				return 0x101;
			}
		}
	}

	if (AK_ISP_set_ex_zweight_attr(dev, ex_zweight) != 0) {
		ak_print(10, 1, "[%s:%d] AK_ISP_set_ex_zweight_attr failed.\n",
			 __func__, 0x1016);
		return 0x109;
	}
	return 0;
}

int ak_vpss_set_yuv_effect_attr(int dev, const struct vpss_yuv_effect_attr *yuv_effect)
{
	/* dev is compared unsigned (bhi), so negative values are rejected too. */
	if ((unsigned int)dev > 3) {
		ak_print(10, 1, "[%s:%d] dev:%d error!\n", __func__, 0x1028, dev);
		return 0x101;
	}
	if (yuv_effect == NULL) {
		ak_print(10, 1, "[%s:%d] yuv_effect is NULL\n", __func__, 0x102e);
		return 0x100;
	}
	if (yuv_effect->y_a > 255) {
		ak_print(10, 1, "[%s:%d] yuv_effect->y_a:%d error!\n", __func__,
			 0x1034, yuv_effect->y_a);
		return 0x101;
	}
	/* y_b in [-128, 127] */
	if ((unsigned short)(yuv_effect->y_b + 128) > 255) {
		ak_print(10, 1, "[%s:%d] yuv_effect->y_b:%d error!\n", __func__,
			 0x103a, yuv_effect->y_b);
		return 0x101;
	}
	/* uv_a and uv_b in [-256, 255] */
	if ((unsigned short)(yuv_effect->uv_a + 256) > 0x1ff) {
		ak_print(10, 1, "[%s:%d] yuv_effect->uv_a:%d error!\n", __func__,
			 0x1040, yuv_effect->uv_a);
		return 0x101;
	}
	if ((unsigned short)(yuv_effect->uv_b + 256) > 0x1ff) {
		ak_print(10, 1, "[%s:%d] yuv_effect->uv_b:%d error!\n", __func__,
			 0x1046, yuv_effect->uv_b);
		return 0x101;
	}
	if (yuv_effect->dark_margin_en > 2) {
		ak_print(10, 1, "[%s:%d] yuv_effect->dark_margin_en:%d error!\n",
			 __func__, 0x104d, yuv_effect->dark_margin_en);
		return 0x101;
	}
	if (AK_ISP_set_effect_attr(dev, (void *)yuv_effect) != 0) {
		ak_print(10, 1, "[%s:%d] AK_ISP_set_effect_attr failed.\n",
			 __func__, 0x1054);
		return 0x109;
	}

	memcpy(&g_yuv_effect_attr[dev], yuv_effect, sizeof(g_yuv_effect_attr[0]));
	g_yuv_effect_init[dev] = 1;
	return 0;
}

int ak_vpss_get_yuv_effect_attr(int dev, struct vpss_yuv_effect_attr *yuv_effect)
{
	if ((unsigned int)dev > 3) {
		ak_print(10, 1, "[%s:%d] dev:%d error!\n", __func__, 0x1069, dev);
		return 0x101;
	}

	if (yuv_effect == NULL) {
		ak_print(10, 1, "[%s:%d] yuv_effect is NULL\n", __func__, 0x106f);
		return 0x100;
	}

	if (AK_ISP_get_effect_attr(dev, yuv_effect) != 0) {
		ak_print(10, 1, "[%s:%d] AK_ISP_get_effect_attr failed.\n", __func__, 0x1076);
		return 0x109;
	}

	return 0;
}

int ak_vpss_set_rgb_gamma_attr(int dev, const struct vpss_rgb_gamma_attr *rgb_gamma)
{
	const struct vpss_rgb_gamma *gamma;
	int i;
	int j;

	/* dev is compared unsigned (bhi), so negative values are rejected too. */
	if ((unsigned int)dev > 3) {
		ak_print(10, 1, "[%s:%d] dev:%d error!\n", __func__, 0x1088, dev);
		return 0x101;
	}
	if (rgb_gamma == NULL) {
		ak_print(10, 1, "[%s:%d] rgb_gamma is NULL\n", __func__, 0x108e);
		return 0x100;
	}
	if (rgb_gamma->gain_threshold > 0x3ff) {
		ak_print(10, 1, "[%s:%d] rgb_gamma->gain_threshold:%d error!\n",
			 __func__, 0x1095, rgb_gamma->gain_threshold);
		return 0x101;
	}

	for (i = 0; i < 2; i++) {
		gamma = &rgb_gamma->linkage_rgb_gamma[i];
		if (gamma->rgb_gamma_enable > 1) {
			ak_print(10, 1,
				 "[%s:%d] linkage_rgb_gamma[%d].rgb_gamma_enable:%d error!\n",
				 __func__, 0x109f, i, gamma->rgb_gamma_enable);
			return 0x101;
		}
		for (j = 0; j < 129; j++) {
			if (gamma->r_gamma[j] > 0x3ff) {
				ak_print(10, 1,
					 "[%s:%d] linkage_rgb_gamma[%d].r_gamma[%d]:%d error!\n",
					 __func__, 0x10a9, i, j,
					 gamma->r_gamma[j]);
				return 0x101;
			}
			if (gamma->g_gamma[j] > 0x3ff) {
				ak_print(10, 1,
					 "[%s:%d] linkage_rgb_gamma[%d].g_gamma[%d]:%d error!\n",
					 __func__, 0x10b1, i, j,
					 gamma->g_gamma[j]);
				return 0x101;
			}
			if (gamma->b_gamma[j] > 0x3ff) {
				ak_print(10, 1,
					 "[%s:%d] linkage_rgb_gamma[%d].b_gamma[%d]:%d error!\n",
					 __func__, 0x10b9, i, j,
					 gamma->b_gamma[j]);
				return 0x101;
			}
		}
		for (j = 0; j < 16; j++) {
			if (gamma->r_key[j] > 0x80) {
				ak_print(10, 1,
					 "[%s:%d] linkage_rgb_gamma[%d].r_key[%d]:%d error!\n",
					 __func__, 0x10c4, i, j,
					 gamma->r_key[j]);
				return 0x101;
			}
			if (gamma->g_key[j] > 0x80) {
				ak_print(10, 1,
					 "[%s:%d] linkage_rgb_gamma[%d].g_key[%d]:%d error!\n",
					 __func__, 0x10cc, i, j,
					 gamma->g_key[j]);
				return 0x101;
			}
			if (gamma->b_key[j] > 0x80) {
				ak_print(10, 1,
					 "[%s:%d] linkage_rgb_gamma[%d].b_key[%d]:%d error!\n",
					 __func__, 0x10d4, i, j,
					 gamma->b_key[j]);
				return 0x101;
			}
		}
	}

	if (AK_ISP_set_rgb_gamma_attr(dev, (void *)rgb_gamma) != 0) {
		ak_print(10, 1, "[%s:%d] AK_ISP_set_rgb_gamma_attr failed.\n",
			 __func__, 0x10dd);
		return 0x109;
	}
	return 0;
}

int ak_vpss_get_rgb_gamma_attr(int dev, struct vpss_rgb_gamma_attr *rgb_gamma)
{
	if ((unsigned int)dev > 3) {
		ak_print(10, 1, "[%s:%d] dev:%d error!\n", __func__, 0x10f0, dev);
		return 0x101;
	}

	if (rgb_gamma == NULL) {
		ak_print(10, 1, "[%s:%d] rgb_gamma is NULL\n", __func__, 0x10f6);
		return 0x100;
	}

	if (AK_ISP_get_rgb_gamma_attr(dev, rgb_gamma) != 0) {
		ak_print(10, 1, "[%s:%d] AK_ISP_get_rgb_gamma_attr failed.\n", __func__, 0x10fd);
		return 0x109;
	}

	return 0;
}

int ak_vpss_set_raw_lut_attr(int dev, struct vpss_raw_lut_attr *raw_lut)
{
	int i;

	if ((unsigned int)dev > 3) {
		ak_print(10, 1, "[%s:%d] dev:%d error!\n", __func__, 0x110f,
			 dev);
		return 0x101;
	}
	if (raw_lut == NULL) {
		ak_print(10, 1, "[%s:%d] raw_lut is NULL\n", __func__, 0x1115);
		return 0x100;
	}
	if (raw_lut->raw_gamma_enable > 1) {
		ak_print(10, 1,
			 "[%s:%d] raw_lut->raw_gamma_enable:%d error!\n",
			 __func__, 0x111c, raw_lut->raw_gamma_enable);
		return 0x101;
	}
	if (raw_lut->raw_rgain > 4095) {
		ak_print(10, 1, "[%s:%d] raw_lut->raw_rgain:%d error!\n",
			 __func__, 0x1123, raw_lut->raw_rgain);
		return 0x101;
	}
	if (raw_lut->raw_ggain > 4095) {
		ak_print(10, 1, "[%s:%d] raw_lut->raw_ggain:%d error!\n",
			 __func__, 0x112a, raw_lut->raw_ggain);
		return 0x101;
	}
	if (raw_lut->raw_bgain > 4095) {
		ak_print(10, 1, "[%s:%d] raw_lut->raw_bgain:%d error!\n",
			 __func__, 0x1131, raw_lut->raw_bgain);
		return 0x101;
	}
	if (raw_lut->raw_rgain_rev > 4095) {
		ak_print(10, 1, "[%s:%d] raw_lut->raw_rgain_rev:%d error!\n",
			 __func__, 0x1138, raw_lut->raw_rgain_rev);
		return 0x101;
	}
	if (raw_lut->raw_ggain_rev > 4095) {
		ak_print(10, 1, "[%s:%d] raw_lut->raw_ggain_rev:%d error!\n",
			 __func__, 0x113f, raw_lut->raw_ggain_rev);
		return 0x101;
	}
	if (raw_lut->raw_bgain_rev > 4095) {
		ak_print(10, 1, "[%s:%d] raw_lut->raw_bgain_rev:%d error!\n",
			 __func__, 0x1146, raw_lut->raw_bgain_rev);
		return 0x101;
	}

	for (i = 0; i < 16; i++) {
		if (raw_lut->r_key[i] > 1023) {
			ak_print(10, 1,
				 "[%s:%d] raw_lut->r_key[%d]:%d error!\n",
				 __func__, 0x114f, i, raw_lut->r_key[i]);
			return 0x101;
		}
		if (raw_lut->g_key[i] > 1023) {
			ak_print(10, 1,
				 "[%s:%d] raw_lut->g_key[%d]:%d error!\n",
				 __func__, 0x1156, i, raw_lut->g_key[i]);
			return 0x101;
		}
		if (raw_lut->b_key[i] > 1023) {
			ak_print(10, 1,
				 "[%s:%d] raw_lut->b_key[%d]:%d error!\n",
				 __func__, 0x115d, i, raw_lut->b_key[i]);
			return 0x101;
		}
	}

	for (i = 0; i < 129; i++) {
		if (raw_lut->raw_r[i] > 1023) {
			ak_print(10, 1,
				 "[%s:%d] raw_lut->raw_r[%d]:%d error!\n",
				 __func__, 0x1167, i, raw_lut->raw_r[i]);
			return 0x101;
		}
		if (raw_lut->raw_g[i] > 1023) {
			ak_print(10, 1,
				 "[%s:%d] raw_lut->raw_g[%d]:%d error!\n",
				 __func__, 0x116e, i, raw_lut->raw_g[i]);
			return 0x101;
		}
		if (raw_lut->raw_b[i] > 1023) {
			ak_print(10, 1,
				 "[%s:%d] raw_lut->raw_b[%d]:%d error!\n",
				 __func__, 0x1175, i, raw_lut->raw_b[i]);
			return 0x101;
		}
	}

	if (AK_ISP_set_raw_lut_attr(dev, raw_lut) != 0) {
		ak_print(10, 1, "[%s:%d] AK_ISP_set_raw_lut_attr failed.\n",
			 __func__, 0x117d);
		return 0x109;
	}
	return 0;
}

int ak_vpss_get_raw_lut_attr(int dev, struct vpss_raw_lut_attr *raw_lut)
{
	if ((unsigned int)dev > 3) {
		ak_print(10, 1, "[%s:%d] dev:%d error!\n", __func__, 0x1190, dev);
		return 0x101;
	}

	if (raw_lut == NULL) {
		ak_print(10, 1, "[%s:%d] raw_lut is NULL\n", __func__, 0x1196);
		return 0x100;
	}

	if (AK_ISP_get_raw_lut_attr(dev, raw_lut) != 0) {
		ak_print(10, 1, "[%s:%d] AK_ISP_get_raw_lut_attr failed.\n", __func__, 0x119d);
		return 0x109;
	}

	return 0;
}

int ak_vpss_set_contrast_attr(int dev, const struct vpss_contrast_attr *contrast)
{
	int i;

	if ((unsigned int)dev > 3) {
		ak_print(10, 1, "[%s:%d] dev:%d error!\n", __func__, 0x11af,
			 dev);
		return 0x101;
	}
	if (contrast == NULL) {
		ak_print(10, 1, "[%s:%d] contrast is NULL\n", __func__, 0x11b5);
		return 0x100;
	}
	if ((unsigned int)contrast->cc_mode > 1) {
		ak_print(10, 1, "[%s:%d] contrast->cc_mode:%d error!\n",
			 __func__, 0x11bc, contrast->cc_mode);
		return 0x101;
	}
	if (contrast->manual_contrast.y_contrast > 511) {
		ak_print(10, 1,
			 "[%s:%d] manual_contrast.y_contrast:%d error!\n",
			 __func__, 0x11c6,
			 contrast->manual_contrast.y_contrast);
		return 0x101;
	}
	/* Unsigned compare: negative shifts are rejected too. */
	if ((unsigned short)contrast->manual_contrast.y_shift > 511) {
		ak_print(10, 1, "[%s:%d] manual_contrast.y_shift:%d error!\n",
			 __func__, 0x11ce, contrast->manual_contrast.y_shift);
		return 0x101;
	}
	for (i = 0; i < 16; i++) {
		if (contrast->linkage_contrast[i].dark_pixel_area > 511) {
			ak_print(10, 1,
				 "[%s:%d] linkage_contrast[%d].dark_pixel_area:%d error!\n",
				 __func__, 0x11db, i,
				 contrast->linkage_contrast[i].dark_pixel_area);
			return 0x101;
		}
		/* Valid range is 1..256. */
		if ((unsigned short)(contrast->linkage_contrast[i].dark_pixel_rate - 1) > 255) {
			ak_print(10, 1,
				 "[%s:%d] linkage_contrast[%d].dark_pixel_rate:%d error!\n",
				 __func__, 0x11e4, i,
				 contrast->linkage_contrast[i].dark_pixel_rate);
			return 0x101;
		}
		if (contrast->linkage_contrast[i].shift_max > 127) {
			ak_print(10, 1,
				 "[%s:%d] linkage_contrast[%d].shift_max:%d error!\n",
				 __func__, 0x11ec, i,
				 contrast->linkage_contrast[i].shift_max);
			return 0x101;
		}
	}

	if (AK_ISP_set_contrast_attr(dev, (void *)contrast) != 0) {
		ak_print(10, 1, "[%s:%d] AK_ISP_set_contrast_attr failed.\n",
			 __func__, 0x11f4);
		return 0x109;
	}
	return 0;
}

int ak_vpss_get_contrast_attr(int dev, struct vpss_contrast_attr *contrast)
{
	if ((unsigned int)dev > 3) {
		ak_print(10, 1, "[%s:%d] dev:%d error!\n", __func__, 0x1206, dev);
		return 0x101;
	}

	if (contrast == NULL) {
		ak_print(10, 1, "[%s:%d] contrast is NULL\n", __func__, 0x120c);
		return 0x100;
	}

	if (AK_ISP_get_contrast_attr(dev, contrast) != 0) {
		ak_print(10, 1, "[%s:%d] AK_ISP_get_contrast_attr failed.\n", __func__, 0x1213);
		return 0x109;
	}

	return 0;
}

/*
 * group_id 0 checks manual_lce, group_id 1..16 checks linkage_lce[group_id - 1].
 * It only selects the name used in the log messages.
 */
int check_lce_params(struct vpss_lce *attr, int group_id)
{
	char name[32];
	int i, j;

	memset(name, 0, sizeof(name));

	/* group_id is compared unsigned (bhi), so negative values are rejected. */
	if ((unsigned int)group_id > 16) {
		ak_print(10, 1, "[%s:%d] group_id:%d error!\n", __func__,
			 0x1227, group_id);
		return 0x101;
	}
	if (attr == NULL) {
		ak_print(10, 1, "[%s:%d] attr is NULL\n", __func__, 0x122d);
		return 0x100;
	}

	if (group_id == 0)
		sprintf(name, "manual_lce");
	else
		sprintf(name, "linkage_lce[%d]", group_id - 1);

	if (attr->lce_enable > 1) {
		ak_print(10, 1, "[%s:%d] %s.lce_enable:%d error!\n", __func__,
			 0x1241, name, attr->lce_enable);
		return 0x101;
	}
	if (attr->lce_uv_adjust_en > 1) {
		ak_print(10, 1, "[%s:%d] %s.lce_uv_adjust_en:%d error!\n",
			 __func__, 0x1248, name, attr->lce_uv_adjust_en);
		return 0x101;
	}
	for (i = 0; i < 4; i++) {
		for (j = 0; j < 8; j++) {
			if (attr->lce_strength[i][j] > 15) {
				ak_print(10, 1,
					 "[%s:%d] %s.lce_strength[%d][%d]:%d error!\n",
					 __func__, 0x1253, name, i, j,
					 attr->lce_strength[i][j]);
				return 0x101;
			}
		}
	}
	for (i = 0; i < 8; i++) {
		if (attr->lce_hist_weight[i] > 15) {
			ak_print(10, 1,
				 "[%s:%d] %s.lce_hist_weight[%d]:%d error!\n",
				 __func__, 0x125e, name, i,
				 attr->lce_hist_weight[i]);
			return 0x101;
		}
	}
	if (attr->lce_uv_adjust_level > 31) {
		ak_print(10, 1, "[%s:%d] %s.lce_uv_adjust_level:%d error!\n",
			 __func__, 0x1266, name, attr->lce_uv_adjust_level);
		return 0x101;
	}
	if (attr->lce_weight_k > 15) {
		ak_print(10, 1, "[%s:%d] %s.lce_weight_k:%d error!\n",
			 __func__, 0x126d, name, attr->lce_weight_k);
		return 0x101;
	}
	return 0;
}

int ak_vpss_set_lce_attr(int dev, const struct vpss_lce_attr *lce)
{
	int i;

	/* The binary compares dev unsigned (bhi), so negative values are rejected. */
	if ((unsigned int)dev > 3) {
		ak_print(10, 1, "[%s:%d] dev:%d error!\n", __func__, 0x127f, dev);
		return 0x101;
	}
	if (lce == NULL) {
		ak_print(10, 1, "[%s:%d] lce is NULL\n", __func__, 0x1285);
		return 0x100;
	}
	if ((unsigned int)lce->lce_mode > 1) {
		ak_print(10, 1, "[%s:%d] lce->lce_mode:%d error!\n", __func__,
			 0x128b, lce->lce_mode);
		return 0x101;
	}
	if (check_lce_params((struct vpss_lce *)&lce->manual_lce, 0) != 0) {
		ak_print(10, 1, "[%s:%d] check_lce_params failed.\n", __func__,
			 0x1296);
		return 0x101;
	}
	for (i = 0; i < 16; i++) {
		if (check_lce_params((struct vpss_lce *)&lce->linkage_lce[i],
				     i + 1) != 0) {
			ak_print(10, 1, "[%s:%d] check_lce_params failed.\n",
				 __func__, 0x12a3);
			return 0x101;
		}
	}
	if (AK_ISP_set_lce_attr(dev, (void *)lce) != 0) {
		ak_print(10, 1, "[%s:%d] AK_ISP_set_lce_attr failed.\n",
			 __func__, 0x12ab);
		return 0x109;
	}
	return 0;
}

int ak_vpss_get_lce_attr(int dev, struct vpss_lce_attr *lce)
{
	if ((unsigned int)dev > 3) {
		ak_print(10, 1, "[%s:%d] dev:%d error!\n", __func__, 0x12bd, dev);
		return 0x101;
	}

	if (lce == NULL) {
		ak_print(10, 1, "[%s:%d] lce is NULL\n", __func__, 0x12c3);
		return 0x100;
	}

	if (AK_ISP_get_lce_attr(dev, lce) != 0) {
		ak_print(10, 1, "[%s:%d] AK_ISP_get_lce_attr failed.\n", __func__, 0x12ca);
		return 0x109;
	}

	return 0;
}

int ak_vpss_set_y_gamma_attr(int dev, const struct vpss_y_gamma_attr *y_gamma)
{
	int i;

	/* dev is compared unsigned (bhi), so negative values are rejected too. */
	if ((unsigned int)dev > 3) {
		ak_print(10, 1, "[%s:%d] dev:%d error!\n", __func__, 0x12dc, dev);
		return 0x101;
	}
	if (y_gamma == NULL) {
		ak_print(10, 1, "[%s:%d] y_gamma is NULL\n", __func__, 0x12e2);
		return 0x100;
	}

	for (i = 0; i < 129; i++) {
		if (y_gamma->ygamma[i] > 1023) {
			ak_print(10, 1, "[%s:%d] y_gamma->ygamma[%d]:%d error!\n",
				 __func__, 0x12eb, i, y_gamma->ygamma[i]);
			return 0x101;
		}
	}

	for (i = 0; i < 16; i++) {
		if (y_gamma->ygamma_key[i] > 128) {
			ak_print(10, 1,
				 "[%s:%d] y_gamma->ygamma_key[%d]:%d error!\n",
				 __func__, 0x12f5, i, y_gamma->ygamma_key[i]);
			return 0x101;
		}
	}

	if (y_gamma->ygamma_uv_adjust_enable > 1) {
		ak_print(10, 1,
			 "[%s:%d] y_gamma->ygamma_uv_adjust_enable:%d error!\n",
			 __func__, 0x12fd, y_gamma->ygamma_uv_adjust_enable);
		return 0x101;
	}
	if (y_gamma->ygamma_uv_adjust_level > 31) {
		ak_print(10, 1,
			 "[%s:%d] y_gamma->ygamma_uv_adjust_level:%d error!\n",
			 __func__, 0x1304, y_gamma->ygamma_uv_adjust_level);
		return 0x101;
	}
	if (y_gamma->ygamma_cnoise_yth1 > 1023) {
		ak_print(10, 1,
			 "[%s:%d] y_gamma->ygamma_cnoise_yth1:%d error!\n",
			 __func__, 0x130b, y_gamma->ygamma_cnoise_yth1);
		return 0x101;
	}
	if (y_gamma->ygamma_cnoise_yth2 > 1023) {
		ak_print(10, 1,
			 "[%s:%d] y_gamma->ygamma_cnoise_yth2:%d error!\n",
			 __func__, 0x1312, y_gamma->ygamma_cnoise_yth2);
		return 0x101;
	}
	if (y_gamma->ygamma_cnoise_slop > 128) {
		ak_print(10, 1,
			 "[%s:%d] y_gamma->ygamma_cnoise_slop:%d error!\n",
			 __func__, 0x1319, y_gamma->ygamma_cnoise_slop);
		return 0x101;
	}
	if (y_gamma->ygamma_cnoise_gain > 1023) {
		ak_print(10, 1,
			 "[%s:%d] y_gamma->ygamma_cnoise_gain:%d error!\n",
			 __func__, 0x1320, y_gamma->ygamma_cnoise_gain);
		return 0x101;
	}

	if (AK_ISP_set_Y_gamma_attr(dev, (void *)y_gamma) != 0) {
		ak_print(10, 1, "[%s:%d] AK_ISP_set_Y_gamma_attr failed.\n",
			 __func__, 0x1327);
		return 0x109;
	}

	return 0;
}

int ak_vpss_get_y_gamma_attr(int dev, struct vpss_y_gamma_attr *y_gamma)
{
	int ret;

	/* dev is compared unsigned (bhi), so negative values are rejected too. */
	if ((unsigned int)dev > 3) {
		ak_print(10, 1, "[%s:%d] dev:%d error!\n", __func__, 0x1339, dev);
		return 0x101;
	}
	if (y_gamma == NULL) {
		ak_print(10, 1, "[%s:%d] y_gamma is NULL\n", __func__, 0x133f);
		return 0x100;
	}
	ret = AK_ISP_get_Y_gamma_attr(dev, y_gamma);
	if (ret != 0) {
		ak_print(10, 1, "[%s:%d] AK_ISP_get_Y_gamma_attr failed.\n", __func__, 0x1346);
		return 0x109;
	}
	return 0;
}

int ak_vpss_set_ccm_attr(int dev, struct vpss_ccm_attr *ccm_attr)
{
	const struct vpss_auto_ccm *para;
	int i, j, k;

	if ((unsigned int)dev > 3) {
		ak_print(10, 1, "[%s:%d] dev:%d error!\n", __func__, 0x1359, dev);
		return 0x101;
	}
	if (ccm_attr == NULL) {
		ak_print(10, 1, "[%s:%d] ccm_attr is null\n", __func__, 0x135f);
		return 0x100;
	}
	if ((unsigned int)ccm_attr->cc_mode > 1) {
		ak_print(10, 1, "[%s:%d] ccm_attr->cc_mode:%d error!\n",
			 __func__, 0x1366, ccm_attr->cc_mode);
		return 0x101;
	}

	if (ccm_attr->manual_ccm.manual_ccm_ctrl.cc_start_gain > 255) {
		ak_print(10, 1,
			 "[%s:%d] ccm_attr->manual_ccm.manual_ccm_ctrl.cc_start_gain:%d error!\n",
			 __func__, 0x1370,
			 ccm_attr->manual_ccm.manual_ccm_ctrl.cc_start_gain);
		return 0x101;
	}
	if (ccm_attr->manual_ccm.manual_ccm_ctrl.cc_min_saturation > 256) {
		ak_print(10, 1,
			 "[%s:%d] ccm_attr->manual_ccm.manual_ccm_ctrl.cc_min_saturation:%d error!\n",
			 __func__, 0x137a,
			 ccm_attr->manual_ccm.manual_ccm_ctrl.cc_min_saturation);
		return 0x101;
	}
	if (ccm_attr->manual_ccm.manual_ccm_ctrl.cc_adjust_slop > 127) {
		ak_print(10, 1,
			 "[%s:%d] ccm_attr->manual_ccm.manual_ccm_ctrl.cc_adjust_slop:%d error!\n",
			 __func__, 0x1384,
			 ccm_attr->manual_ccm.manual_ccm_ctrl.cc_adjust_slop);
		return 0x101;
	}
	if (ccm_attr->manual_ccm.manual_ccm_para.cc_enable > 1) {
		ak_print(10, 1,
			 "[%s:%d] ccm_attr->manual_ccm.manual_ccm_para.cc_enable:%d error!\n",
			 __func__, 0x138e,
			 ccm_attr->manual_ccm.manual_ccm_para.cc_enable);
		return 0x101;
	}
	if (ccm_attr->manual_ccm.manual_ccm_para.cc_cnoise_yth > 1023) {
		ak_print(10, 1,
			 "[%s:%d] ccm_attr->manual_ccm.manual_ccm_para.cc_cnoise_yth:%d error!\n",
			 __func__, 0x1398,
			 ccm_attr->manual_ccm.manual_ccm_para.cc_cnoise_yth);
		return 0x101;
	}
	if (ccm_attr->manual_ccm.manual_ccm_para.cc_cnoise_gain > 1023) {
		ak_print(10, 1,
			 "[%s:%d] ccm_attr->manual_ccm.manual_ccm_para.cc_cnoise_gain:%d error!\n",
			 __func__, 0x13a2,
			 ccm_attr->manual_ccm.manual_ccm_para.cc_cnoise_gain);
		return 0x101;
	}
	if (ccm_attr->manual_ccm.manual_ccm_para.cc_cnoise_slop > 1023) {
		ak_print(10, 1,
			 "[%s:%d] ccm_attr->manual_ccm.manual_ccm_para.cc_cnoise_slop:%d error!\n",
			 __func__, 0x13ac,
			 ccm_attr->manual_ccm.manual_ccm_para.cc_cnoise_slop);
		return 0x101;
	}
	for (i = 0; i < 3; i++) {
		for (j = 0; j < 3; j++) {
			/* Valid range is [-2048, 2047]. */
			if ((unsigned short)(ccm_attr->manual_ccm.manual_ccm_para.ccm[i][j] + 2048) > 4095) {
				ak_print(10, 1,
					 "[%s:%d] ccm_attr->manual_ccm.manual_ccm_para.ccm[%d][%d]:%d error!\n",
					 __func__, 0x13bb, i, j,
					 ccm_attr->manual_ccm.manual_ccm_para.ccm[i][j]);
				return 0x101;
			}
		}
	}

	/* Valid range is [3, 10]. */
	if ((unsigned short)(ccm_attr->auto_ccm.color_matrix_num - 3) > 7) {
		ak_print(10, 1,
			 "[%s:%d] ccm_attr->auto_ccm.color_matrix_num:%d error!\n",
			 __func__, 0x13c7, ccm_attr->auto_ccm.color_matrix_num);
		return 0x101;
	}
	if (ccm_attr->auto_ccm.auto_ccm_ctrl.cc_start_gain > 255) {
		ak_print(10, 1,
			 "[%s:%d] ccm_attr->auto_ccm.auto_ccm_ctrl.cc_start_gain:%d error!\n",
			 __func__, 0x13d1,
			 ccm_attr->auto_ccm.auto_ccm_ctrl.cc_start_gain);
		return 0x101;
	}
	if (ccm_attr->auto_ccm.auto_ccm_ctrl.cc_adjust_slop > 127) {
		ak_print(10, 1,
			 "[%s:%d] ccm_attr->auto_ccm.auto_ccm_ctrl.cc_adjust_slop:%d error!\n",
			 __func__, 0x13db,
			 ccm_attr->auto_ccm.auto_ccm_ctrl.cc_adjust_slop);
		return 0x101;
	}
	if (ccm_attr->auto_ccm.auto_ccm_ctrl.cc_min_saturation > 256) {
		ak_print(10, 1,
			 "[%s:%d] ccm_attr->auto_ccm.auto_ccm_ctrl.cc_min_saturation:%d error!\n",
			 __func__, 0x13e5,
			 ccm_attr->auto_ccm.auto_ccm_ctrl.cc_min_saturation);
		return 0x101;
	}

	/* All ten entries are checked, whatever color_matrix_num says. */
	for (i = 0; i < 10; i++) {
		para = &ccm_attr->auto_ccm.auto_ccm_para[i];
		if ((unsigned short)(para->cc_color_temp - 2000) > 18000) {
			ak_print(10, 1,
				 "[%s:%d] ccm_attr->auto_ccm.auto_ccm_para[%d].cc_color_temp:%d error!\n",
				 __func__, 0x13f2, i, para->cc_color_temp);
			return 0x101;
		}
		if (para->auto_ccm_para.cc_enable > 1) {
			ak_print(10, 1,
				 "[%s:%d] ccm_attr->auto_ccm.auto_ccm_para[%d].auto_ccm_para.cc_enable:%d error!\n",
				 __func__, 0x13fd, i,
				 para->auto_ccm_para.cc_enable);
			return 0x101;
		}
		if (para->auto_ccm_para.cc_cnoise_yth > 1023) {
			ak_print(10, 1,
				 "[%s:%d] ccm_attr->auto_ccm.auto_ccm_para[%d].auto_ccm_para.cc_cnoise_yth:%d error!\n",
				 __func__, 0x1408, i,
				 para->auto_ccm_para.cc_cnoise_yth);
			return 0x101;
		}
		if (para->auto_ccm_para.cc_cnoise_gain > 1023) {
			ak_print(10, 1,
				 "[%s:%d] ccm_attr->auto_ccm.auto_ccm_para[%d].auto_ccm_para.cc_cnoise_gain:%d error!\n",
				 __func__, 0x1413, i,
				 para->auto_ccm_para.cc_cnoise_gain);
			return 0x101;
		}
		if (para->auto_ccm_para.cc_cnoise_slop > 1023) {
			ak_print(10, 1,
				 "[%s:%d] ccm_attr->auto_ccm.auto_ccm_para[%d].auto_ccm_para.cc_cnoise_slop:%d error!\n",
				 __func__, 0x141e, i,
				 para->auto_ccm_para.cc_cnoise_slop);
			return 0x101;
		}
		for (j = 0; j < 3; j++) {
			for (k = 0; k < 3; k++) {
				if ((unsigned short)(para->auto_ccm_para.ccm[j][k] + 2048) > 4095) {
					ak_print(10, 1,
						 "[%s:%d] ccm_attr->auto_ccm.auto_ccm_para[%d].auto_ccm_para.ccm[%d][%d]:%d error!\n",
						 __func__, 0x142e, i, j, k,
						 para->auto_ccm_para.ccm[j][k]);
					return 0x101;
				}
			}
		}
	}

	if (AK_ISP_set_ccm_attr(dev, ccm_attr) != 0) {
		ak_print(10, 1, "[%s:%d] AK_ISP_set_ccm_attr fail\n", __func__,
			 0x1439);
		return 0x109;
	}
	return 0;
}

int ak_vpss_get_ccm_attr(int dev, struct vpss_ccm_attr *ccm_attr)
{
	int ret;

	/* dev is compared unsigned (bhi), so negative values are rejected too. */
	if ((unsigned int)dev > 3) {
		ak_print(10, 1, "[%s:%d] dev:%d error!\n", __func__, 0x144c, dev);
		return 0x101;
	}
	if (ccm_attr == NULL) {
		ak_print(10, 1, "[%s:%d] ccm_attr is null\n", __func__, 0x1452);
		return 0x100;
	}
	ret = AK_ISP_get_ccm_attr(dev, ccm_attr);
	if (ret != 0) {
		ak_print(10, 1, "[%s:%d] AK_ISP_get_ccm_attr fail\n", __func__, 0x145a);
		return 0x109;
	}
	return 0;
}

int ak_vpss_set_hue_attr(int dev, struct vpss_hue_attr *hue_attr)
{
	int i;

	/* dev is compared unsigned (bhi), so negative values are rejected too. */
	if ((unsigned int)dev > 3) {
		ak_print(10, 1, "[%s:%d] dev:%d error!\n", __func__, 0x146c, dev);
		return 0x101;
	}
	if (hue_attr == NULL) {
		ak_print(10, 1, "[%s:%d] hue_attr is null\n", __func__, 0x1472);
		return 0x100;
	}
	if ((unsigned int)hue_attr->hue_mode > 1) {
		ak_print(10, 1, "[%s:%d] hue_attr->hue_mode:%d error!\n",
			 __func__, 0x1479, hue_attr->hue_mode);
		return 0x101;
	}
	if (hue_attr->manual_hue.hue_sat_en > 1) {
		ak_print(10, 1,
			 "[%s:%d] hue_attr->manual_hue.hue_sat_en:%d error!\n",
			 __func__, 0x1483, hue_attr->manual_hue.hue_sat_en);
		return 0x101;
	}
	/* hue_num must be in [3, 10]. */
	if ((unsigned short)(hue_attr->auto_hue.hue_num - 3) > 7) {
		ak_print(10, 1, "[%s:%d] hue_attr->auto_hue.hue_num:%d error!\n",
			 __func__, 0x14b1, hue_attr->auto_hue.hue_num);
		return 0x101;
	}
	/* All 10 entries are checked, whatever hue_num says. */
	for (i = 0; i < 10; i++) {
		if (hue_attr->auto_hue.auto_hue_para[i].auto_hue_para.hue_sat_en > 1) {
			ak_print(10, 1,
				 "[%s:%d] hue_attr->auto_hue.auto_hue_para[%d].auto_hue_para.hue_sat_en:%d error!\n",
				 __func__, 0x14ca, i,
				 hue_attr->auto_hue.auto_hue_para[i].auto_hue_para.hue_sat_en);
			return 0x101;
		}
	}
	if (AK_ISP_set_hue_attr(dev, hue_attr) != 0) {
		ak_print(10, 1, "[%s:%d] AK_ISP_set_hue_attr fail\n", __func__,
			 0x14fa);
		return 0x109;
	}
	return 0;
}

int ak_vpss_get_hue_attr(int dev, struct vpss_hue_attr *hue_attr)
{
	int ret;

	/* dev is compared unsigned (bhi), so negative values are rejected too. */
	if ((unsigned int)dev > 3) {
		ak_print(10, 1, "[%s:%d] dev:%d error!\n", __func__, 0x150d, dev);
		return 0x101;
	}
	if (hue_attr == NULL) {
		ak_print(10, 1, "[%s:%d] hue_attr is null\n", __func__, 0x1513);
		return 0x100;
	}
	ret = AK_ISP_get_hue_attr(dev, hue_attr);
	if (ret != 0) {
		ak_print(10, 1, "[%s:%d] AK_ISP_get_hue_attr fail\n", __func__, 0x151b);
		return 0x109;
	}
	return 0;
}

int ak_vpss_set_gb_attr(int dev, struct vpss_gb_attr *gb_attr)
{
	int i;

	/* dev is compared unsigned (bhi), so negative values are rejected too. */
	if ((unsigned int)dev > 3) {
		ak_print(10, 1, "[%s:%d] dev:%d error!\n", __func__, 0x152d, dev);
		return 0x101;
	}
	if (gb_attr == NULL) {
		ak_print(10, 1, "[%s:%d] gb_attr is null\n", __func__, 0x1533);
		return 0x100;
	}

	if ((unsigned int)gb_attr->gb_mode > 1) {
		ak_print(10, 1, "[%s:%d] gb_attr->gb_mode:%d error!\n",
			 __func__, 0x153a, gb_attr->gb_mode);
		return 0x101;
	}

	if (gb_attr->manual_gb.gb_enable > 1) {
		ak_print(10, 1,
			 "[%s:%d] gb_attr->manual_gb.gb_enable:%d error!\n",
			 __func__, 0x1544, gb_attr->manual_gb.gb_enable);
		return 0x101;
	}
	if (gb_attr->manual_gb.gb_en_th > 255) {
		ak_print(10, 1,
			 "[%s:%d] gb_attr->manual_gb.gb_en_th:%d error!\n",
			 __func__, 0x154e, gb_attr->manual_gb.gb_en_th);
		return 0x101;
	}
	if (gb_attr->manual_gb.gb_kstep > 15) {
		ak_print(10, 1,
			 "[%s:%d] gb_attr->manual_gb.gb_kstep:%d error!\n",
			 __func__, 0x1558, gb_attr->manual_gb.gb_kstep);
		return 0x101;
	}
	if (gb_attr->manual_gb.gb_threshold > 1023) {
		ak_print(10, 1,
			 "[%s:%d] gb_attr->manual_gb.gb_threshold:%d error!\n",
			 __func__, 0x1562, gb_attr->manual_gb.gb_threshold);
		return 0x101;
	}

	for (i = 0; i < 16; i++) {
		if (gb_attr->linkage_gb[i].gb_enable > 1) {
			ak_print(10, 1,
				 "[%s:%d] gb_attr->linkage_gb[%d].gb_enable:%d error!\n",
				 __func__, 0x156e, i,
				 gb_attr->linkage_gb[i].gb_enable);
			return 0x101;
		}
		if (gb_attr->linkage_gb[i].gb_en_th > 255) {
			ak_print(10, 1,
				 "[%s:%d] gb_attr->linkage_gb[%d].gb_en_th:%d error!\n",
				 __func__, 0x1578, i,
				 gb_attr->linkage_gb[i].gb_en_th);
			return 0x101;
		}
		if (gb_attr->linkage_gb[i].gb_kstep > 15) {
			ak_print(10, 1,
				 "[%s:%d] gb_attr->linkage_gb[%d].gb_kstep:%d error!\n",
				 __func__, 0x1582, i,
				 gb_attr->linkage_gb[i].gb_kstep);
			return 0x101;
		}
		if (gb_attr->linkage_gb[i].gb_threshold > 1023) {
			ak_print(10, 1,
				 "[%s:%d] gb_attr->linkage_gb[%d].gb_threshold:%d error!\n",
				 __func__, 0x158c, i,
				 gb_attr->linkage_gb[i].gb_threshold);
			return 0x101;
		}
	}

	if (AK_ISP_set_gb_attr(dev, gb_attr) != 0) {
		ak_print(10, 1, "[%s:%d] AK_ISP_set_gb_attr fail\n",
			 __func__, 0x1595);
		return 0x109;
	}

	return 0;
}

int ak_vpss_get_gb_attr(int dev, struct vpss_gb_attr *gb_attr)
{
	int ret;

	/* dev is compared unsigned (bhi), so negative values are rejected too. */
	if ((unsigned int)dev > 3) {
		ak_print(10, 1, "[%s:%d] dev:%d error!\n", __func__, 0x15a7, dev);
		return 0x101;
	}
	if (gb_attr == NULL) {
		ak_print(10, 1, "[%s:%d] gb_attr is null\n", __func__, 0x15ad);
		return 0x100;
	}
	ret = AK_ISP_get_gb_attr(dev, gb_attr);
	if (ret != 0) {
		ak_print(10, 1, "[%s:%d] AK_ISP_get_gb_attr fail\n", __func__, 0x15b5);
		return 0x109;
	}
	return 0;
}

int ak_vpss_set_ddpc_attr(int dev, struct vpss_ddpc_attr *ddpc_attr)
{
	const struct vpss_ddpc *ddpc;
	int i;

	/* dev is compared unsigned (bhi), so negative values are rejected too. */
	if ((unsigned int)dev > 3) {
		ak_print(10, 1, "[%s:%d] dev:%d error!\n", __func__, 0x15c7, dev);
		return 0x101;
	}
	if (ddpc_attr == NULL) {
		ak_print(10, 1, "[%s:%d] ddpc_attr is null\n", __func__, 0x15cd);
		return 0x100;
	}
	if ((unsigned int)ddpc_attr->ddpc_mode > 1) {
		ak_print(10, 1, "[%s:%d] ddpc_attr->ddpc_mode:%d error!\n",
			 __func__, 0x15d4, ddpc_attr->ddpc_mode);
		return 0x101;
	}

	ddpc = &ddpc_attr->manual_ddpc;
	if (ddpc->black_dpc_enable > 1) {
		ak_print(10, 1,
			 "[%s:%d] ddpc_attr->manual_ddpc.black_dpc_enable:%d error!\n",
			 __func__, 0x15de, ddpc->black_dpc_enable);
		return 0x101;
	}
	if (ddpc->white_dpc_enable > 1) {
		ak_print(10, 1,
			 "[%s:%d] ddpc_attr->manual_ddpc.white_dpc_enable:%d error!\n",
			 __func__, 0x15e8, ddpc->white_dpc_enable);
		return 0x101;
	}
	if (ddpc->ddpc_enable > 1) {
		ak_print(10, 1,
			 "[%s:%d] ddpc_attr->manual_ddpc.ddpc_enable:%d error!\n",
			 __func__, 0x15f2, ddpc->ddpc_enable);
		return 0x101;
	}
	if (ddpc->ddpc_th_base > 0x3ff) {
		ak_print(10, 1,
			 "[%s:%d] ddpc_attr->manual_ddpc.ddpc_th_base:%d error!\n",
			 __func__, 0x15fc, ddpc->ddpc_th_base);
		return 0x101;
	}
	if (ddpc->ddpc_th_slop > 15) {
		ak_print(10, 1,
			 "[%s:%d] ddpc_attr->manual_ddpc.ddpc_th_slop:%d error!\n",
			 __func__, 0x1606, ddpc->ddpc_th_slop);
		return 0x101;
	}
	if (ddpc->ddpc_strength > 15) {
		ak_print(10, 1,
			 "[%s:%d] ddpc_attr->manual_ddpc.ddpc_strength:%d error!\n",
			 __func__, 0x1610, ddpc->ddpc_strength);
		return 0x101;
	}

	for (i = 0; i < 16; i++) {
		ddpc = &ddpc_attr->linkage_ddpc[i];
		if (ddpc->black_dpc_enable > 1) {
			ak_print(10, 1,
				 "[%s:%d] ddpc_attr->linkage_ddpc[%d].black_dpc_enable:%d error!\n",
				 __func__, 0x161c, i, ddpc->black_dpc_enable);
			return 0x101;
		}
		if (ddpc->white_dpc_enable > 1) {
			ak_print(10, 1,
				 "[%s:%d] ddpc_attr->linkage_ddpc[%d].white_dpc_enable:%d error!\n",
				 __func__, 0x1626, i, ddpc->white_dpc_enable);
			return 0x101;
		}
		if (ddpc->ddpc_enable > 1) {
			ak_print(10, 1,
				 "[%s:%d] ddpc_attr->linkage_ddpc[%d].ddpc_enable:%d error!\n",
				 __func__, 0x1630, i, ddpc->ddpc_enable);
			return 0x101;
		}
		if (ddpc->ddpc_th_base > 0x3ff) {
			ak_print(10, 1,
				 "[%s:%d] ddpc_attr->linkage_ddpc[%d].ddpc_th_base:%d error!\n",
				 __func__, 0x163a, i, ddpc->ddpc_th_base);
			return 0x101;
		}
		if (ddpc->ddpc_th_slop > 15) {
			ak_print(10, 1,
				 "[%s:%d] ddpc_attr->linkage_ddpc[%d].ddpc_th_slop:%d error!\n",
				 __func__, 0x1644, i, ddpc->ddpc_th_slop);
			return 0x101;
		}
		if (ddpc->ddpc_strength > 15) {
			ak_print(10, 1,
				 "[%s:%d] ddpc_attr->linkage_ddpc[%d].ddpc_strength:%d error!\n",
				 __func__, 0x164e, i, ddpc->ddpc_strength);
			return 0x101;
		}
	}

	/* The ISP entry point is AK_ISP_set_dpc_attr; the failure string says ddpc. */
	if (AK_ISP_set_dpc_attr(dev, ddpc_attr) != 0) {
		ak_print(10, 1, "[%s:%d] AK_ISP_set_ddpc_attr fail\n", __func__,
			 0x1657);
		return 0x109;
	}
	return 0;
}

int ak_vpss_get_ddpc_attr(int dev, struct vpss_ddpc_attr *ddpc_attr)
{
	int ret;

	/* dev is compared unsigned (bhi), so negative values are rejected too. */
	if ((unsigned int)dev > 3) {
		ak_print(10, 1, "[%s:%d] dev:%d error!\n", __func__, 0x166a, dev);
		return 0x101;
	}
	if (ddpc_attr == NULL) {
		ak_print(10, 1, "[%s:%d] ddpc_attr is null\n", __func__, 0x1670);
		return 0x100;
	}
	/* The ISP entry point is AK_ISP_get_dpc_attr; the failure string says ddpc. */
	ret = AK_ISP_get_dpc_attr(dev, ddpc_attr);
	if (ret != 0) {
		ak_print(10, 1, "[%s:%d] AK_ISP_get_ddpc_attr fail\n", __func__, 0x1678);
		return 0x109;
	}
	return 0;
}

int ak_vpss_set_nr1_attr(int dev, struct vpss_nr1_attr *nr1_attr)
{
	const struct vpss_nr1 *nr1;
	int i, j;

	if ((unsigned int)dev > 3) {
		ak_print(10, 1, "[%s:%d] dev:%d error!\n", __func__, 0x168a, dev);
		return 0x101;
	}
	if (nr1_attr == NULL) {
		ak_print(10, 1, "[%s:%d] nr1_attr is null\n", __func__, 0x1690);
		return 0x100;
	}
	if ((unsigned int)nr1_attr->nr1_mode > 1) {
		ak_print(10, 1, "[%s:%d] nr1_attr->nr1_mode:%d error!\n",
			 __func__, 0x1697, nr1_attr->nr1_mode);
		return 0x101;
	}

	if (nr1_attr->manual_nr1.nr1_enable > 1) {
		ak_print(10, 1,
			 "[%s:%d] nr1_attr->manual_nr1.nr1_enable:%d error!\n",
			 __func__, 0x16a1, nr1_attr->manual_nr1.nr1_enable);
		return 0x101;
	}
	if (nr1_attr->manual_nr1.nr1_k > 15) {
		ak_print(10, 1,
			 "[%s:%d] nr1_attr->manual_nr1.nr1_k:%d error!\n",
			 __func__, 0x16ab, nr1_attr->manual_nr1.nr1_k);
		return 0x101;
	}
	if (nr1_attr->manual_nr1.nr_keepth > 31) {
		ak_print(10, 1,
			 "[%s:%d] nr1_attr->manual_nr1.nr_keepth:%d error!\n",
			 __func__, 0x16b5, nr1_attr->manual_nr1.nr_keepth);
		return 0x101;
	}
	/* nr1_calc_g_k, nr1_calc_r_k and nr1_calc_b_k are not range checked. */
	for (i = 0; i < 16; i++) {
		if (nr1_attr->manual_nr1.nr1_lc_lut_key[i] > 1023) {
			ak_print(10, 1,
				 "[%s:%d] nr1_attr->manual_nr1.nr1_lc_lut_key[%d]:%d error!\n",
				 __func__, 0x16df, i,
				 nr1_attr->manual_nr1.nr1_lc_lut_key[i]);
			return 0x101;
		}
	}
	for (i = 0; i < 17; i++) {
		if (nr1_attr->manual_nr1.nr1_lc_lut[i] > 1023) {
			ak_print(10, 1,
				 "[%s:%d] nr1_attr->manual_nr1.nr1_lc_lut[%d]:%d error!\n",
				 __func__, 0x16ec, i,
				 nr1_attr->manual_nr1.nr1_lc_lut[i]);
			return 0x101;
		}
		if (nr1_attr->manual_nr1.nr1_weight_rtbl[i] > 1023) {
			ak_print(10, 1,
				 "[%s:%d] nr1_attr->manual_nr1.nr1_weight_rtbl[%d]:%d error!\n",
				 __func__, 0x16f6, i,
				 nr1_attr->manual_nr1.nr1_weight_rtbl[i]);
			return 0x101;
		}
		if (nr1_attr->manual_nr1.nr1_weight_gtbl[i] > 1023) {
			ak_print(10, 1,
				 "[%s:%d] nr1_attr->manual_nr1.nr1_weight_gtbl[%d]:%d error!\n",
				 __func__, 0x1700, i,
				 nr1_attr->manual_nr1.nr1_weight_gtbl[i]);
			return 0x101;
		}
		if (nr1_attr->manual_nr1.nr1_weight_btbl[i] > 1023) {
			ak_print(10, 1,
				 "[%s:%d] nr1_attr->manual_nr1.nr1_weight_btbl[%d]:%d error!\n",
				 __func__, 0x170a, i,
				 nr1_attr->manual_nr1.nr1_weight_btbl[i]);
			return 0x101;
		}
	}

	for (i = 0; i < 16; i++) {
		nr1 = &nr1_attr->linkage_nr1[i];
		if (nr1->nr1_enable > 1) {
			ak_print(10, 1,
				 "[%s:%d] nr1_attr->linkage_nr1[%d].nr1_enable:%d error!\n",
				 __func__, 0x1717, i, nr1->nr1_enable);
			return 0x101;
		}
		if (nr1->nr1_k > 15) {
			ak_print(10, 1,
				 "[%s:%d] nr1_attr->linkage_nr1[%d].nr1_k:%d error!\n",
				 __func__, 0x1721, i, nr1->nr1_k);
			return 0x101;
		}
		if (nr1->nr_keepth > 31) {
			ak_print(10, 1,
				 "[%s:%d] nr1_attr->linkage_nr1[%d].nr_keepth:%d error!\n",
				 __func__, 0x172b, i, nr1->nr_keepth);
			return 0x101;
		}
		for (j = 0; j < 16; j++) {
			if (nr1->nr1_lc_lut_key[j] > 1023) {
				ak_print(10, 1,
					 "[%s:%d] nr1_attr->linkage_nr1[%d].nr1_lc_lut_key[%d]:%d error!\n",
					 __func__, 0x1755, i, j,
					 nr1->nr1_lc_lut_key[j]);
				return 0x101;
			}
		}
		for (j = 0; j < 17; j++) {
			if (nr1->nr1_lc_lut[j] > 1023) {
				ak_print(10, 1,
					 "[%s:%d] nr1_attr->linkage_nr1[%d].nr1_lc_lut[%d]:%d error!\n",
					 __func__, 0x1762, i, j,
					 nr1->nr1_lc_lut[j]);
				return 0x101;
			}
			if (nr1->nr1_weight_rtbl[j] > 1023) {
				ak_print(10, 1,
					 "[%s:%d] nr1_attr->linkage_nr1[%d].nr1_weight_rtbl[%d]:%d error!\n",
					 __func__, 0x176c, i, j,
					 nr1->nr1_weight_rtbl[j]);
				return 0x101;
			}
			if (nr1->nr1_weight_gtbl[j] > 1023) {
				ak_print(10, 1,
					 "[%s:%d] nr1_attr->linkage_nr1[%d].nr1_weight_gtbl[%d]:%d error!\n",
					 __func__, 0x1776, i, j,
					 nr1->nr1_weight_gtbl[j]);
				return 0x101;
			}
			if (nr1->nr1_weight_btbl[j] > 1023) {
				ak_print(10, 1,
					 "[%s:%d] nr1_attr->linkage_nr1[%d].nr1_weight_btbl[%d]:%d error!\n",
					 __func__, 0x1780, i, j,
					 nr1->nr1_weight_btbl[j]);
				return 0x101;
			}
		}
	}

	if (AK_ISP_set_nr1_attr(dev, nr1_attr) != 0) {
		ak_print(10, 1, "[%s:%d] AK_ISP_set_nr1_attr fail\n", __func__,
			 0x178a);
		return 0x109;
	}
	return 0;
}

int ak_vpss_get_nr1_attr(int dev, struct vpss_nr1_attr *nr1_attr)
{
	int ret;

	/* dev is compared unsigned (bhi), so negative values are rejected too. */
	if ((unsigned int)dev > 3) {
		ak_print(10, 1, "[%s:%d] dev:%d error!\n", __func__, 0x179d, dev);
		return 0x101;
	}
	if (nr1_attr == NULL) {
		ak_print(10, 1, "[%s:%d] nr1_attr is null\n", __func__, 0x17a3);
		return 0x100;
	}
	ret = AK_ISP_get_nr1_attr(dev, nr1_attr);
	if (ret != 0) {
		ak_print(10, 1, "[%s:%d] AK_ISP_get_nr1_attr fail\n", __func__, 0x17ab);
		return 0x109;
	}
	return 0;
}

/*
 * The log strings say "nr1_attr" although this is the nr2 function; that is
 * how the vendor wrote them. nr2_calc_y_k is never range-checked, neither in
 * manual_nr2 nor in linkage_nr2[].
 */
int ak_vpss_set_nr2_attr(int dev, struct vpss_nr2_attr *nr2_attr)
{
	const struct vpss_nr2 *nr2;
	int i;
	int j;

	/* dev is compared unsigned (bhi), so negative values are rejected too. */
	if ((unsigned int)dev > 3) {
		ak_print(10, 1, "[%s:%d] dev:%d error!\n", __func__, 0x17bd, dev);
		return 0x101;
	}
	if (nr2_attr == NULL) {
		ak_print(10, 1, "[%s:%d] nr2_attr is null\n", __func__, 0x17c3);
		return 0x100;
	}
	if ((unsigned int)nr2_attr->nr2_mode > 1) {
		ak_print(10, 1, "[%s:%d] nr1_attr->nr2_mode:%d error!\n",
			 __func__, 0x17ca, nr2_attr->nr2_mode);
		return 0x101;
	}

	nr2 = &nr2_attr->manual_nr2;
	if (nr2->nr2_enable > 1) {
		ak_print(10, 1,
			 "[%s:%d] nr1_attr->manual_nr2.nr2_enable:%d error!\n",
			 __func__, 0x17d4, nr2->nr2_enable);
		return 0x101;
	}
	if (nr2->nr2_pass2_enable > 1) {
		ak_print(10, 1,
			 "[%s:%d] nr1_attr->manual_nr2.nr2_pass2_enable:%d error!\n",
			 __func__, 0x17de, nr2->nr2_pass2_enable);
		return 0x101;
	}
	if (nr2->nr2_k > 15) {
		ak_print(10, 1,
			 "[%s:%d] nr1_attr->manual_nr2.nr2_k:%d error!\n",
			 __func__, 0x17e8, nr2->nr2_k);
		return 0x101;
	}
	if (nr2->ynr_keep_th > 31) {
		ak_print(10, 1,
			 "[%s:%d] nr1_attr->manual_nr2.ynr_keep_th:%d error!\n",
			 __func__, 0x17f2, nr2->ynr_keep_th);
		return 0x101;
	}
	if (nr2->ynr_intensity1 > 15) {
		ak_print(10, 1,
			 "[%s:%d] nr1_attr->manual_nr2.ynr_intensity1:%d error!\n",
			 __func__, 0x17fc, nr2->ynr_intensity1);
		return 0x101;
	}
	if (nr2->ynr_intensity2 > 15) {
		ak_print(10, 1,
			 "[%s:%d] nr1_attr->manual_nr2.ynr_intensity2:%d error!\n",
			 __func__, 0x1806, nr2->ynr_intensity2);
		return 0x101;
	}
	for (i = 0; i < 17; i++) {
		if (nr2->nr2_weight_tbl[i] > 0x3ff) {
			ak_print(10, 1,
				 "[%s:%d] nr1_attr->manual_nr2.nr2_weight_tbl[%d]:%d error!\n",
				 __func__, 0x181c, i, nr2->nr2_weight_tbl[i]);
			return 0x101;
		}
	}
	if (nr2->ynr_y_dpc_enable > 1) {
		ak_print(10, 1,
			 "[%s:%d] nr1_attr->manual_nr2.ynr_y_dpc_enable:%d error!\n",
			 __func__, 0x1827, nr2->ynr_y_dpc_enable);
		return 0x101;
	}
	if (nr2->ynr_y_dpc_th > 0x3ff) {
		ak_print(10, 1,
			 "[%s:%d] nr1_attr->manual_nr2.ynr_y_dpc_th:%d error!\n",
			 __func__, 0x1831, nr2->ynr_y_dpc_th);
		return 0x101;
	}
	if (nr2->ynr_y_dpc_5_5 > 1) {
		ak_print(10, 1,
			 "[%s:%d] nr1_attr->manual_nr2.ynr_y_dpc_5_5:%d error!\n",
			 __func__, 0x183b, nr2->ynr_y_dpc_5_5);
		return 0x101;
	}
	if (nr2->ynr_y_black_dpc_enable > 1) {
		ak_print(10, 1,
			 "[%s:%d] nr1_attr->manual_nr2.ynr_y_black_dpc_enable:%d error!\n",
			 __func__, 0x1845, nr2->ynr_y_black_dpc_enable);
		return 0x101;
	}
	if (nr2->ynr_y_white_dpc_enable > 1) {
		ak_print(10, 1,
			 "[%s:%d] nr1_attr->manual_nr2.ynr_y_white_dpc_enable:%d error!\n",
			 __func__, 0x184f, nr2->ynr_y_white_dpc_enable);
		return 0x101;
	}

	for (i = 0; i < 16; i++) {
		nr2 = &nr2_attr->linkage_nr2[i];
		if (nr2->nr2_enable > 1) {
			ak_print(10, 1,
				 "[%s:%d] nr1_attr->linkage_nr2[%d].nr2_enable:%d error!\n",
				 __func__, 0x1858, i, nr2->nr2_enable);
			return 0x101;
		}
		if (nr2->nr2_pass2_enable > 1) {
			ak_print(10, 1,
				 "[%s:%d] nr1_attr->linkage_nr2[%d].nr2_pass2_enable:%d error!\n",
				 __func__, 0x185f, i, nr2->nr2_pass2_enable);
			return 0x101;
		}
		if (nr2->nr2_k > 15) {
			ak_print(10, 1,
				 "[%s:%d] nr1_attr->linkage_nr2[%d].nr2_k:%d error!\n",
				 __func__, 0x1866, i, nr2->nr2_k);
			return 0x101;
		}
		if (nr2->ynr_keep_th > 31) {
			ak_print(10, 1,
				 "[%s:%d] nr1_attr->linkage_nr2[%d].ynr_keep_th:%d error!\n",
				 __func__, 0x186d, i, nr2->ynr_keep_th);
			return 0x101;
		}
		if (nr2->ynr_intensity1 > 15) {
			ak_print(10, 1,
				 "[%s:%d] nr1_attr->linkage_nr2[%d].ynr_intensity1:%d error!\n",
				 __func__, 0x1874, i, nr2->ynr_intensity1);
			return 0x101;
		}
		if (nr2->ynr_intensity2 > 15) {
			ak_print(10, 1,
				 "[%s:%d] nr1_attr->linkage_nr2[%d].ynr_intensity2:%d error!\n",
				 __func__, 0x187b, i, nr2->ynr_intensity2);
			return 0x101;
		}
		for (j = 0; j < 17; j++) {
			if (nr2->nr2_weight_tbl[j] > 0x3ff) {
				ak_print(10, 1,
					 "[%s:%d] nr1_attr->linkage_nr2[%d].nr2_weight_tbl[%d]:%d error!\n",
					 __func__, 0x188b, i, j,
					 nr2->nr2_weight_tbl[j]);
				return 0x101;
			}
		}
		if (nr2->ynr_y_dpc_enable > 1) {
			ak_print(10, 1,
				 "[%s:%d] nr1_attr->linkage_nr2[%d].ynr_y_dpc_enable:%d error!\n",
				 __func__, 0x1893, i, nr2->ynr_y_dpc_enable);
			return 0x101;
		}
		if (nr2->ynr_y_dpc_th > 0x3ff) {
			ak_print(10, 1,
				 "[%s:%d] nr1_attr->linkage_nr2[%d].ynr_y_dpc_th:%d error!\n",
				 __func__, 0x189a, i, nr2->ynr_y_dpc_th);
			return 0x101;
		}
		if (nr2->ynr_y_dpc_5_5 > 1) {
			ak_print(10, 1,
				 "[%s:%d] nr1_attr->linkage_nr2[%d].ynr_y_dpc_5_5:%d error!\n",
				 __func__, 0x18a1, i, nr2->ynr_y_dpc_5_5);
			return 0x101;
		}
		if (nr2->ynr_y_black_dpc_enable > 1) {
			ak_print(10, 1,
				 "[%s:%d] nr1_attr->linkage_nr2[%d].ynr_y_black_dpc_enable:%d error!\n",
				 __func__, 0x18a8, i, nr2->ynr_y_black_dpc_enable);
			return 0x101;
		}
		if (nr2->ynr_y_white_dpc_enable > 1) {
			ak_print(10, 1,
				 "[%s:%d] nr1_attr->linkage_nr2[%d].ynr_y_white_dpc_enable:%d error!\n",
				 __func__, 0x18af, i, nr2->ynr_y_white_dpc_enable);
			return 0x101;
		}
	}

	if (AK_ISP_set_nr2_attr(dev, nr2_attr) != 0) {
		ak_print(10, 1, "[%s:%d] AK_ISP_set_nr2_attr fail\n", __func__,
			 0x18b8);
		return 0x109;
	}
	return 0;
}

int ak_vpss_get_nr2_attr(int dev, struct vpss_nr2_attr *nr2_attr)
{
	int ret;

	/* dev is compared unsigned (bhi), so negative values are rejected too. */
	if ((unsigned int)dev > 3) {
		ak_print(10, 1, "[%s:%d] dev:%d error!\n", __func__, 0x18cb, dev);
		return 0x101;
	}
	if (nr2_attr == NULL) {
		ak_print(10, 1, "[%s:%d] nr2_attr is null\n", __func__, 0x18d1);
		return 0x100;
	}
	ret = AK_ISP_get_nr2_attr(dev, nr2_attr);
	if (ret != 0) {
		ak_print(10, 1, "[%s:%d] AK_ISP_get_nr2_attr fail\n", __func__, 0x18d9);
		return 0x109;
	}
	return 0;
}

/* uvnr_calc_k is never range-checked. */
int ak_vpss_set_uvnr_attr(int dev, struct vpss_uvnr_attr *uvnr_attr)
{
	const struct vpss_uvnr *uvnr;
	int i;
	int j;

	/* dev is compared unsigned (bhi), so negative values are rejected too. */
	if ((unsigned int)dev > 3) {
		ak_print(10, 1, "[%s:%d] dev:%d error!\n", __func__, 0x18eb, dev);
		return 0x101;
	}
	if (uvnr_attr == NULL) {
		ak_print(10, 1, "[%s:%d] uvnr_attr is null\n", __func__, 0x18f1);
		return 0x100;
	}
	if ((unsigned int)uvnr_attr->uvnr_mode > 1) {
		ak_print(10, 1, "[%s:%d] uvnr_attr->uvnr_mode:%d error!\n",
			 __func__, 0x18f8, uvnr_attr->uvnr_mode);
		return 0x101;
	}

	uvnr = &uvnr_attr->manual_uvnr;
	if (uvnr->uvnr_enable > 1) {
		ak_print(10, 1,
			 "[%s:%d] uvnr_attr->manual_uvnr.uvnr_enable:%d error!\n",
			 __func__, 0x18ff, uvnr->uvnr_enable);
		return 0x101;
	}
	if (uvnr->uvnr_pass2_enable > 1) {
		ak_print(10, 1,
			 "[%s:%d] uvnr_attr->manual_uvnr.uvnr_pass2_enable:%d error!\n",
			 __func__, 0x1906, uvnr->uvnr_pass2_enable);
		return 0x101;
	}
	if (uvnr->uvnr_k > 15) {
		ak_print(10, 1,
			 "[%s:%d] uvnr_attr->manual_uvnr.uvnr_k:%d error!\n",
			 __func__, 0x190d, uvnr->uvnr_k);
		return 0x101;
	}
	for (i = 0; i < 17; i++) {
		if (uvnr->uvnr_weight_rtbl[i] > 0x3ff) {
			ak_print(10, 1,
				 "[%s:%d] uvnr_attr->manual_uvnr.uvnr_weight_rtbl[%d]:%d error!\n",
				 __func__, 0x191d, i, uvnr->uvnr_weight_rtbl[i]);
			return 0x101;
		}
	}

	for (i = 0; i < 16; i++) {
		uvnr = &uvnr_attr->linkage_uvnr[i];
		if (uvnr->uvnr_enable > 1) {
			ak_print(10, 1,
				 "[%s:%d] uvnr_attr->linkage_uvnr[%d].uvnr_enable:%d error!\n",
				 __func__, 0x1927, i, uvnr->uvnr_enable);
			return 0x101;
		}
		if (uvnr->uvnr_pass2_enable > 1) {
			ak_print(10, 1,
				 "[%s:%d] uvnr_attr->linkage_uvnr[%d].uvnr_pass2_enable:%d error!\n",
				 __func__, 0x192e, i, uvnr->uvnr_pass2_enable);
			return 0x101;
		}
		if (uvnr->uvnr_k > 15) {
			ak_print(10, 1,
				 "[%s:%d] uvnr_attr->linkage_uvnr[%d].uvnr_k:%d error!\n",
				 __func__, 0x1935, i, uvnr->uvnr_k);
			return 0x101;
		}
		for (j = 0; j < 17; j++) {
			if (uvnr->uvnr_weight_rtbl[j] > 0x3ff) {
				ak_print(10, 1,
					 "[%s:%d] uvnr_attr->linkage_uvnr[%d].uvnr_weight_rtbl[%d]:%d error!\n",
					 __func__, 0x1945, i, j,
					 uvnr->uvnr_weight_rtbl[j]);
				return 0x101;
			}
		}
	}

	if (AK_ISP_set_uvnr_attr(dev, uvnr_attr) != 0) {
		ak_print(10, 1, "[%s:%d] AK_ISP_set_uvnr_attr fail\n", __func__,
			 0x194f);
		return 0x109;
	}
	return 0;
}

int ak_vpss_get_uvnr_attr(int dev, struct vpss_uvnr_attr *uvnr_attr)
{
	int ret;

	/* dev is compared unsigned (bhi), so negative values are rejected too. */
	if ((unsigned int)dev > 3) {
		ak_print(10, 1, "[%s:%d] dev:%d error!\n", __func__, 0x1962, dev);
		return 0x101;
	}
	if (uvnr_attr == NULL) {
		ak_print(10, 1, "[%s:%d] uvnr_attr is null\n", __func__, 0x1968);
		return 0x100;
	}
	ret = AK_ISP_get_uvnr_attr(dev, uvnr_attr);
	if (ret != 0) {
		ak_print(10, 1, "[%s:%d] AK_ISP_get_uvnr_attr fail\n", __func__, 0x1970);
		return 0x109;
	}
	return 0;
}

/*
 * The vendor source had two static helpers here, check_vpss_sharp_attr() and
 * check_vpss_manual_sharp_attr(). gcc inlined both, so only their __func__
 * strings are left and the names are passed as literals below. Any failed
 * check logs the field, then "check_vpss_sharp_attr fail", and returns 0x101.
 *
 * sharp_skin_gain_weaken, sharp_skin_gain_th, sharp_skin_detect_enable,
 * ysharp_nr_calc_k, MF_LUT_KEY and HF_LUT_KEY are never range-checked.
 */
int ak_vpss_set_sharp_attr(int dev, struct vpss_sharp_attr *sharp_attr)
{
	const char *const check_func = "check_vpss_sharp_attr";
	const char *const manual_func = "check_vpss_manual_sharp_attr";
	const struct vpss_sharp *sharp;
	int i;
	int j;
	int k;

	/* dev is compared unsigned (bhi), so negative values are rejected too. */
	if ((unsigned int)dev > 3) {
		ak_print(10, 1, "[%s:%d] dev:%d error!\n", __func__, 0x1bdc, dev);
		return 0x101;
	}
	if (sharp_attr == NULL) {
		ak_print(10, 1, "[%s:%d] sharp_attr is null\n", __func__, 0x1be2);
		return 0x100;
	}

	if ((unsigned int)sharp_attr->ysharp_mode > 1) {
		ak_print(10, 1, "[%s:%d] sharp_attr->ysharp_mode:%d error!\n",
			 check_func, 0x1ab9, sharp_attr->ysharp_mode);
		goto check_fail;
	}

	/* check_vpss_manual_sharp_attr() */
	sharp = &sharp_attr->manual_sharp_attr;
	if (sharp->ysharp_enable > 1) {
		ak_print(10, 1,
			 "[%s:%d] sharp_attr->manual_sharp_attr.ysharp_enable:%d error!\n",
			 manual_func, 0x1982, sharp->ysharp_enable);
		goto check_fail;
	}
	if (sharp->sharp_method > 3) {
		ak_print(10, 1,
			 "[%s:%d] sharp_attr->manual_sharp_attr.sharp_method:%d error!\n",
			 manual_func, 0x1989, sharp->sharp_method);
		goto check_fail;
	}
	if (sharp->mf_hpf_k > 127) {
		ak_print(10, 1,
			 "[%s:%d] sharp_attr->manual_sharp_attr.mf_hpf_k:%d error!\n",
			 manual_func, 0x1990, sharp->mf_hpf_k);
		goto check_fail;
	}
	if (sharp->mf_hpf_shift > 15) {
		ak_print(10, 1,
			 "[%s:%d] sharp_attr->manual_sharp_attr.mf_hpf_shift:%d error!\n",
			 manual_func, 0x1997, sharp->mf_hpf_shift);
		goto check_fail;
	}
	if (sharp->hf_hpf_k > 127) {
		ak_print(10, 1,
			 "[%s:%d] sharp_attr->manual_sharp_attr.hf_hpf_k:%d error!\n",
			 manual_func, 0x199e, sharp->hf_hpf_k);
		goto check_fail;
	}
	if (sharp->hf_hpf_shift > 15) {
		ak_print(10, 1,
			 "[%s:%d] sharp_attr->manual_sharp_attr.hf_hpf_shift:%d error!\n",
			 manual_func, 0x19a5, sharp->hf_hpf_shift);
		goto check_fail;
	}
	if (sharp->ysharp_nr_enable > 1) {
		ak_print(10, 1,
			 "[%s:%d] sharp_attr->manual_sharp_attr.ysharp_nr_enable:%d error!\n",
			 manual_func, 0x19ac, sharp->ysharp_nr_enable);
		goto check_fail;
	}
	if (sharp->ysharp_nr_k > 15) {
		ak_print(10, 1,
			 "[%s:%d] sharp_attr->manual_sharp_attr.ysharp_nr_k:%d error!\n",
			 manual_func, 0x19b3, sharp->ysharp_nr_k);
		goto check_fail;
	}
	for (i = 0; i < 17; i++) {
		if (sharp->ysharp_nrweight_tbl[i] > 0x3ff) {
			ak_print(10, 1,
				 "[%s:%d] sharp_attr->manual_sharp_attr.ysharp_nrweight_tbl[%d]:%d error!\n",
				 manual_func, 0x19c1, i,
				 sharp->ysharp_nrweight_tbl[i]);
			goto check_fail;
		}
	}
	for (i = 0; i < 24; i++) {
		for (j = 0; j < 32; j++) {
			if (sharp->sharp_reduce_factor[i][j] > 15) {
				ak_print(10, 1,
					 "[%s:%d] sharp_attr->manual_sharp_attr.sharp_reduce_factor[%d][%d]:%d error!\n",
					 manual_func, 0x19cb, i, j,
					 sharp->sharp_reduce_factor[i][j]);
				goto check_fail;
			}
		}
	}
	if (sharp->edge_enable > 1) {
		ak_print(10, 1,
			 "[%s:%d] sharp_attr->manual_sharp_attr.edge_enable:%d error!\n",
			 manual_func, 0x19d4, sharp->edge_enable);
		goto check_fail;
	}
	if (sharp->Vedge_k > 15) {
		ak_print(10, 1,
			 "[%s:%d] sharp_attr->manual_sharp_attr.Vedge_k:%d error!\n",
			 manual_func, 0x19db, sharp->Vedge_k);
		goto check_fail;
	}
	if (sharp->Vedge_mix_th > 255) {
		ak_print(10, 1,
			 "[%s:%d] sharp_attr->manual_sharp_attr.Vedge_mix_th:%d error!\n",
			 manual_func, 0x19e2, sharp->Vedge_mix_th);
		goto check_fail;
	}
	if (sharp->Vedge_mix_slop > 15) {
		ak_print(10, 1,
			 "[%s:%d] sharp_attr->manual_sharp_attr.Vedge_mix_slop:%d error!\n",
			 manual_func, 0x19e9, sharp->Vedge_mix_slop);
		goto check_fail;
	}
	if (sharp->VedgaGainW_ob > 255) {
		ak_print(10, 1,
			 "[%s:%d] sharp_attr->manual_sharp_attr.VedgaGainW_ob:%d error!\n",
			 manual_func, 0x19f0, sharp->VedgaGainW_ob);
		goto check_fail;
	}
	if (sharp->VedgaGainW_k > 255) {
		ak_print(10, 1,
			 "[%s:%d] sharp_attr->manual_sharp_attr.VedgaGainW_k:%d error!\n",
			 manual_func, 0x19f7, sharp->VedgaGainW_k);
		goto check_fail;
	}
	if (sharp->VedgaGainB_ob > 255) {
		ak_print(10, 1,
			 "[%s:%d] sharp_attr->manual_sharp_attr.VedgaGainB_ob:%d error!\n",
			 manual_func, 0x19fe, sharp->VedgaGainB_ob);
		goto check_fail;
	}
	if (sharp->VedgaGainB_k > 255) {
		ak_print(10, 1,
			 "[%s:%d] sharp_attr->manual_sharp_attr.VedgaGainB_k:%d error!\n",
			 manual_func, 0x1a05, sharp->VedgaGainB_k);
		goto check_fail;
	}
	if (sharp->Hedge_k > 15) {
		ak_print(10, 1,
			 "[%s:%d] sharp_attr->manual_sharp_attr.Hedge_k:%d error!\n",
			 manual_func, 0x1a0c, sharp->Hedge_k);
		goto check_fail;
	}
	if (sharp->Hedge_mix_th > 255) {
		ak_print(10, 1,
			 "[%s:%d] sharp_attr->manual_sharp_attr.Hedge_mix_th:%d error!\n",
			 manual_func, 0x1a13, sharp->Hedge_mix_th);
		goto check_fail;
	}
	if (sharp->Hedge_mix_slop > 15) {
		ak_print(10, 1,
			 "[%s:%d] sharp_attr->manual_sharp_attr.Hedge_mix_slop:%d error!\n",
			 manual_func, 0x1a1a, sharp->Hedge_mix_slop);
		goto check_fail;
	}
	if (sharp->HedgaGainW_ob > 255) {
		ak_print(10, 1,
			 "[%s:%d] sharp_attr->manual_sharp_attr.HedgaGainW_ob:%d error!\n",
			 manual_func, 0x1a21, sharp->HedgaGainW_ob);
		goto check_fail;
	}
	if (sharp->HedgaGainW_k > 255) {
		ak_print(10, 1,
			 "[%s:%d] sharp_attr->manual_sharp_attr.HedgaGainW_k:%d error!\n",
			 manual_func, 0x1a28, sharp->HedgaGainW_k);
		goto check_fail;
	}
	if (sharp->HedgaGainB_ob > 255) {
		ak_print(10, 1,
			 "[%s:%d] sharp_attr->manual_sharp_attr.HedgaGainB_ob:%d error!\n",
			 manual_func, 0x1a2f, sharp->HedgaGainB_ob);
		goto check_fail;
	}
	if (sharp->HedgaGainB_k > 255) {
		ak_print(10, 1,
			 "[%s:%d] sharp_attr->manual_sharp_attr.HedgaGainB_k:%d error!\n",
			 manual_func, 0x1a36, sharp->HedgaGainB_k);
		goto check_fail;
	}
	if (sharp->TLedge_k > 15) {
		ak_print(10, 1,
			 "[%s:%d] sharp_attr->manual_sharp_attr.TLedge_k:%d error!\n",
			 manual_func, 0x1a3d, sharp->TLedge_k);
		goto check_fail;
	}
	if (sharp->TLedgaGainW_ob > 255) {
		ak_print(10, 1,
			 "[%s:%d] sharp_attr->manual_sharp_attr.TLedgaGainW_ob:%d error!\n",
			 manual_func, 0x1a44, sharp->TLedgaGainW_ob);
		goto check_fail;
	}
	if (sharp->TLedgaGainW_k > 255) {
		ak_print(10, 1,
			 "[%s:%d] sharp_attr->manual_sharp_attr.TLedgaGainW_k:%d error!\n",
			 manual_func, 0x1a4b, sharp->TLedgaGainW_k);
		goto check_fail;
	}
	if (sharp->TLedgaGainB_ob > 255) {
		ak_print(10, 1,
			 "[%s:%d] sharp_attr->manual_sharp_attr.TLedgaGainB_ob:%d error!\n",
			 manual_func, 0x1a52, sharp->TLedgaGainB_ob);
		goto check_fail;
	}
	if (sharp->TLedgaGainB_k > 255) {
		ak_print(10, 1,
			 "[%s:%d] sharp_attr->manual_sharp_attr.TLedgaGainB_k:%d error!\n",
			 manual_func, 0x1a59, sharp->TLedgaGainB_k);
		goto check_fail;
	}
	if (sharp->TRedge_k > 15) {
		ak_print(10, 1,
			 "[%s:%d] sharp_attr->manual_sharp_attr.TRedge_k:%d error!\n",
			 manual_func, 0x1a60, sharp->TRedge_k);
		goto check_fail;
	}
	if (sharp->TRedgaGainW_ob > 255) {
		ak_print(10, 1,
			 "[%s:%d] sharp_attr->manual_sharp_attr.TRedgaGainW_ob:%d error!\n",
			 manual_func, 0x1a67, sharp->TRedgaGainW_ob);
		goto check_fail;
	}
	if (sharp->TRedgaGainW_k > 255) {
		ak_print(10, 1,
			 "[%s:%d] sharp_attr->manual_sharp_attr.TRedgaGainW_k:%d error!\n",
			 manual_func, 0x1a6e, sharp->TRedgaGainW_k);
		goto check_fail;
	}
	if (sharp->TRedgaGainB_ob > 255) {
		ak_print(10, 1,
			 "[%s:%d] sharp_attr->manual_sharp_attr.TRedgaGainB_ob:%d error!\n",
			 manual_func, 0x1a75, sharp->TRedgaGainB_ob);
		goto check_fail;
	}
	if (sharp->TRedgaGainB_k > 255) {
		ak_print(10, 1,
			 "[%s:%d] sharp_attr->manual_sharp_attr.TRedgaGainB_k:%d error!\n",
			 manual_func, 0x1a7c, sharp->TRedgaGainB_k);
		goto check_fail;
	}
	if (sharp->EdgeGainMax > 511) {
		ak_print(10, 1,
			 "[%s:%d] sharp_attr->manual_sharp_attr.EdgeGainMax:%d error!\n",
			 manual_func, 0x1a83, sharp->EdgeGainMax);
		goto check_fail;
	}
	if (sharp->Edge_mix_th > 255) {
		ak_print(10, 1,
			 "[%s:%d] sharp_attr->manual_sharp_attr.Edge_mix_th:%d error!\n",
			 manual_func, 0x1a8a, sharp->Edge_mix_th);
		goto check_fail;
	}
	if (sharp->Edge_mix_slop > 15) {
		ak_print(10, 1,
			 "[%s:%d] sharp_attr->manual_sharp_attr.Edge_mix_slop:%d error!\n",
			 manual_func, 0x1a91, sharp->Edge_mix_slop);
		goto check_fail;
	}
	if (sharp->sharp_debug_output > 3) {
		ak_print(10, 1,
			 "[%s:%d] sharp_attr->manual_sharp_attr.sharp_debug_output:%d error!\n",
			 manual_func, 0x1a98, sharp->sharp_debug_output);
		goto check_fail;
	}
	for (i = 0; i < 256; i++) {
		if (sharp->MF_HPF_LUT[i] < -256 || sharp->MF_HPF_LUT[i] > 255) {
			ak_print(10, 1,
				 "[%s:%d] sharp_attr->manual_sharp_attr.MF_HPF_LUT[%d]:%d error!\n",
				 manual_func, 0x1aa0, i, sharp->MF_HPF_LUT[i]);
			goto check_fail;
		}
		if (sharp->HF_HPF_LUT[i] < -256 || sharp->HF_HPF_LUT[i] > 255) {
			ak_print(10, 1,
				 "[%s:%d] sharp_attr->manual_sharp_attr.HF_HPF_LUT[%d]:%d error!\n",
				 manual_func, 0x1aa7, i, sharp->HF_HPF_LUT[i]);
			goto check_fail;
		}
	}

	/* The rest of check_vpss_sharp_attr() */
	for (i = 0; i < 16; i++) {
		sharp = &sharp_attr->linkage_sharp_attr[i];
		if (sharp->ysharp_enable > 1) {
			ak_print(10, 1,
				 "[%s:%d] sharp_attr->linkage_sharp_attr[%d].ysharp_enable:%d error!\n",
				 check_func, 0x1ac4, i, sharp->ysharp_enable);
			goto check_fail;
		}
		if (sharp->sharp_method > 3) {
			ak_print(10, 1,
				 "[%s:%d] sharp_attr->linkage_sharp_attr[%d].sharp_method:%d error!\n",
				 check_func, 0x1aca, i, sharp->sharp_method);
			goto check_fail;
		}
		if (sharp->mf_hpf_k > 127) {
			ak_print(10, 1,
				 "[%s:%d] sharp_attr->linkage_sharp_attr[%d].mf_hpf_k:%d error!\n",
				 check_func, 0x1ad0, i, sharp->mf_hpf_k);
			goto check_fail;
		}
		if (sharp->mf_hpf_shift > 15) {
			ak_print(10, 1,
				 "[%s:%d] sharp_attr->linkage_sharp_attr[%d].mf_hpf_shift:%d error!\n",
				 check_func, 0x1ad6, i, sharp->mf_hpf_shift);
			goto check_fail;
		}
		if (sharp->hf_hpf_k > 127) {
			ak_print(10, 1,
				 "[%s:%d] sharp_attr->linkage_sharp_attr[%d].hf_hpf_k:%d error!\n",
				 check_func, 0x1adc, i, sharp->hf_hpf_k);
			goto check_fail;
		}
		if (sharp->hf_hpf_shift > 15) {
			ak_print(10, 1,
				 "[%s:%d] sharp_attr->linkage_sharp_attr[%d].hf_hpf_shift:%d error!\n",
				 check_func, 0x1ae2, i, sharp->hf_hpf_shift);
			goto check_fail;
		}
		if (sharp->ysharp_nr_enable > 1) {
			ak_print(10, 1,
				 "[%s:%d] sharp_attr->linkage_sharp_attr[%d].ysharp_nr_enable:%d error!\n",
				 check_func, 0x1ae8, i, sharp->ysharp_nr_enable);
			goto check_fail;
		}
		if (sharp->ysharp_nr_k > 15) {
			ak_print(10, 1,
				 "[%s:%d] sharp_attr->linkage_sharp_attr[%d].ysharp_nr_k:%d error!\n",
				 check_func, 0x1aee, i, sharp->ysharp_nr_k);
			goto check_fail;
		}
		for (j = 0; j < 17; j++) {
			if (sharp->ysharp_nrweight_tbl[j] > 0x3ff) {
				ak_print(10, 1,
					 "[%s:%d] sharp_attr->linkage_sharp_attr[%d].ysharp_nrweight_tbl[%d]:%d error!\n",
					 check_func, 0x1afd, i, j,
					 sharp->ysharp_nrweight_tbl[j]);
				goto check_fail;
			}
		}
		for (j = 0; j < 24; j++) {
			for (k = 0; k < 32; k++) {
				if (sharp->sharp_reduce_factor[j][k] > 15) {
					ak_print(10, 1,
						 "[%s:%d] sharp_attr->linkage_sharp_attr[%d].sharp_reduce_factor[%d][%d]:%d error!\n",
						 check_func, 0x1b07, i, j, k,
						 sharp->sharp_reduce_factor[j][k]);
					goto check_fail;
				}
			}
		}
		if (sharp->edge_enable > 1) {
			ak_print(10, 1,
				 "[%s:%d] sharp_attr->linkage_sharp_attr[%d].edge_enable:%d error!\n",
				 check_func, 0x1b0f, i, sharp->edge_enable);
			goto check_fail;
		}
		if (sharp->Vedge_k > 15) {
			ak_print(10, 1,
				 "[%s:%d] sharp_attr->linkage_sharp_attr[%d].Vedge_k:%d error!\n",
				 check_func, 0x1b15, i, sharp->Vedge_k);
			goto check_fail;
		}
		if (sharp->Vedge_mix_th > 255) {
			ak_print(10, 1,
				 "[%s:%d] sharp_attr->linkage_sharp_attr[%d].Vedge_mix_th:%d error!\n",
				 check_func, 0x1b1b, i, sharp->Vedge_mix_th);
			goto check_fail;
		}
		if (sharp->Vedge_mix_slop > 15) {
			ak_print(10, 1,
				 "[%s:%d] sharp_attr->linkage_sharp_attr[%d].Vedge_mix_slop:%d error!\n",
				 check_func, 0x1b21, i, sharp->Vedge_mix_slop);
			goto check_fail;
		}
		if (sharp->VedgaGainW_ob > 255) {
			ak_print(10, 1,
				 "[%s:%d] sharp_attr->linkage_sharp_attr[%d].VedgaGainW_ob:%d error!\n",
				 check_func, 0x1b27, i, sharp->VedgaGainW_ob);
			goto check_fail;
		}
		if (sharp->VedgaGainW_k > 255) {
			ak_print(10, 1,
				 "[%s:%d] sharp_attr->linkage_sharp_attr[%d].VedgaGainW_k:%d error!\n",
				 check_func, 0x1b2d, i, sharp->VedgaGainW_k);
			goto check_fail;
		}
		if (sharp->VedgaGainB_ob > 255) {
			ak_print(10, 1,
				 "[%s:%d] sharp_attr->linkage_sharp_attr[%d].VedgaGainB_ob:%d error!\n",
				 check_func, 0x1b33, i, sharp->VedgaGainB_ob);
			goto check_fail;
		}
		if (sharp->VedgaGainB_k > 255) {
			ak_print(10, 1,
				 "[%s:%d] sharp_attr->linkage_sharp_attr[%d].VedgaGainB_k:%d error!\n",
				 check_func, 0x1b39, i, sharp->VedgaGainB_k);
			goto check_fail;
		}
		if (sharp->Hedge_k > 15) {
			ak_print(10, 1,
				 "[%s:%d] sharp_attr->linkage_sharp_attr[%d].Hedge_k:%d error!\n",
				 check_func, 0x1b3f, i, sharp->Hedge_k);
			goto check_fail;
		}
		if (sharp->Hedge_mix_th > 255) {
			ak_print(10, 1,
				 "[%s:%d] sharp_attr->linkage_sharp_attr[%d].Hedge_mix_th:%d error!\n",
				 check_func, 0x1b45, i, sharp->Hedge_mix_th);
			goto check_fail;
		}
		if (sharp->Hedge_mix_slop > 15) {
			ak_print(10, 1,
				 "[%s:%d] sharp_attr->linkage_sharp_attr[%d].Hedge_mix_slop:%d error!\n",
				 check_func, 0x1b4b, i, sharp->Hedge_mix_slop);
			goto check_fail;
		}
		if (sharp->HedgaGainW_ob > 255) {
			ak_print(10, 1,
				 "[%s:%d] sharp_attr->linkage_sharp_attr[%d].HedgaGainW_ob:%d error!\n",
				 check_func, 0x1b51, i, sharp->HedgaGainW_ob);
			goto check_fail;
		}
		if (sharp->HedgaGainW_k > 255) {
			ak_print(10, 1,
				 "[%s:%d] sharp_attr->linkage_sharp_attr[%d].HedgaGainW_k:%d error!\n",
				 check_func, 0x1b57, i, sharp->HedgaGainW_k);
			goto check_fail;
		}
		if (sharp->HedgaGainB_ob > 255) {
			ak_print(10, 1,
				 "[%s:%d] sharp_attr->linkage_sharp_attr[%d].HedgaGainB_ob:%d error!\n",
				 check_func, 0x1b5d, i, sharp->HedgaGainB_ob);
			goto check_fail;
		}
		if (sharp->HedgaGainB_k > 255) {
			ak_print(10, 1,
				 "[%s:%d] sharp_attr->linkage_sharp_attr[%d].HedgaGainB_k:%d error!\n",
				 check_func, 0x1b63, i, sharp->HedgaGainB_k);
			goto check_fail;
		}
		if (sharp->TLedge_k > 15) {
			ak_print(10, 1,
				 "[%s:%d] sharp_attr->linkage_sharp_attr[%d].TLedge_k:%d error!\n",
				 check_func, 0x1b69, i, sharp->TLedge_k);
			goto check_fail;
		}
		if (sharp->TLedgaGainW_ob > 255) {
			ak_print(10, 1,
				 "[%s:%d] sharp_attr->linkage_sharp_attr[%d].TLedgaGainW_ob:%d error!\n",
				 check_func, 0x1b6f, i, sharp->TLedgaGainW_ob);
			goto check_fail;
		}
		if (sharp->TLedgaGainW_k > 255) {
			ak_print(10, 1,
				 "[%s:%d] sharp_attr->linkage_sharp_attr[%d].TLedgaGainW_k:%d error!\n",
				 check_func, 0x1b75, i, sharp->TLedgaGainW_k);
			goto check_fail;
		}
		if (sharp->TLedgaGainB_ob > 255) {
			ak_print(10, 1,
				 "[%s:%d] sharp_attr->linkage_sharp_attr[%d].TLedgaGainB_ob:%d error!\n",
				 check_func, 0x1b7b, i, sharp->TLedgaGainB_ob);
			goto check_fail;
		}
		if (sharp->TLedgaGainB_k > 255) {
			ak_print(10, 1,
				 "[%s:%d] sharp_attr->linkage_sharp_attr[%d].TLedgaGainB_k:%d error!\n",
				 check_func, 0x1b81, i, sharp->TLedgaGainB_k);
			goto check_fail;
		}
		if (sharp->TRedge_k > 15) {
			ak_print(10, 1,
				 "[%s:%d] sharp_attr->linkage_sharp_attr[%d].TRedge_k:%d error!\n",
				 check_func, 0x1b87, i, sharp->TRedge_k);
			goto check_fail;
		}
		if (sharp->TRedgaGainW_ob > 255) {
			ak_print(10, 1,
				 "[%s:%d] sharp_attr->linkage_sharp_attr[%d].TRedgaGainW_ob:%d error!\n",
				 check_func, 0x1b8d, i, sharp->TRedgaGainW_ob);
			goto check_fail;
		}
		if (sharp->TRedgaGainW_k > 255) {
			ak_print(10, 1,
				 "[%s:%d] sharp_attr->linkage_sharp_attr[%d].TRedgaGainW_k:%d error!\n",
				 check_func, 0x1b93, i, sharp->TRedgaGainW_k);
			goto check_fail;
		}
		if (sharp->TRedgaGainB_ob > 255) {
			ak_print(10, 1,
				 "[%s:%d] sharp_attr->linkage_sharp_attr[%d].TRedgaGainB_ob:%d error!\n",
				 check_func, 0x1b99, i, sharp->TRedgaGainB_ob);
			goto check_fail;
		}
		if (sharp->TRedgaGainB_k > 255) {
			ak_print(10, 1,
				 "[%s:%d] sharp_attr->linkage_sharp_attr[%d].TRedgaGainB_k:%d error!\n",
				 check_func, 0x1b9f, i, sharp->TRedgaGainB_k);
			goto check_fail;
		}
		if (sharp->EdgeGainMax > 511) {
			ak_print(10, 1,
				 "[%s:%d] sharp_attr->linkage_sharp_attr[%d].EdgeGainMax:%d error!\n",
				 check_func, 0x1ba5, i, sharp->EdgeGainMax);
			goto check_fail;
		}
		if (sharp->Edge_mix_th > 255) {
			ak_print(10, 1,
				 "[%s:%d] sharp_attr->linkage_sharp_attr[%d].Edge_mix_th:%d error!\n",
				 check_func, 0x1bab, i, sharp->Edge_mix_th);
			goto check_fail;
		}
		if (sharp->Edge_mix_slop > 15) {
			ak_print(10, 1,
				 "[%s:%d] sharp_attr->linkage_sharp_attr[%d].Edge_mix_slop:%d error!\n",
				 check_func, 0x1bb1, i, sharp->Edge_mix_slop);
			goto check_fail;
		}
		if (sharp->sharp_debug_output > 3) {
			ak_print(10, 1,
				 "[%s:%d] sharp_attr->linkage_sharp_attr[%d].sharp_debug_output:%d error!\n",
				 check_func, 0x1bb7, i,
				 sharp->sharp_debug_output);
			goto check_fail;
		}
		for (j = 0; j < 256; j++) {
			if (sharp->MF_HPF_LUT[j] < -256 ||
			    sharp->MF_HPF_LUT[j] > 255) {
				ak_print(10, 1,
					 "[%s:%d] sharp_attr->linkage_sharp_attr[%d].MF_HPF_LUT[%d]:%d error!\n",
					 check_func, 0x1bbf, i, j,
					 sharp->MF_HPF_LUT[j]);
				goto check_fail;
			}
			if (sharp->HF_HPF_LUT[j] < -256 ||
			    sharp->HF_HPF_LUT[j] > 255) {
				ak_print(10, 1,
					 "[%s:%d] sharp_attr->linkage_sharp_attr[%d].HF_HPF_LUT[%d]:%d error!\n",
					 check_func, 0x1bc6, i, j,
					 sharp->HF_HPF_LUT[j]);
				goto check_fail;
			}
		}
	}

	if (AK_ISP_set_sharp_attr(dev, sharp_attr) != 0) {
		ak_print(10, 1, "[%s:%d] AK_ISP_set_sharp_attr fail\n",
			 __func__, 0x1bf1);
		return 0x109;
	}
	return 0;

check_fail:
	ak_print(10, 1, "[%s:%d] check_vpss_sharp_attr fail\n", __func__,
		 0x1be9);
	return 0x101;
}

int ak_vpss_get_sharp_attr(int dev, struct vpss_sharp_attr *sharp_attr)
{
	int ret;

	/* dev is compared unsigned (bhi), so negative values are rejected too. */
	if ((unsigned int)dev > 3) {
		ak_print(10, 1, "[%s:%d] dev:%d error!\n", __func__, 0x1c03, dev);
		return 0x101;
	}
	if (sharp_attr == NULL) {
		ak_print(10, 1, "[%s:%d] sharp_attr is null\n", __func__, 0x1c09);
		return 0x100;
	}
	ret = AK_ISP_get_sharp_attr(dev, sharp_attr);
	if (ret != 0) {
		ak_print(10, 1, "[%s:%d] AK_ISP_get_sharp_attr fail\n", __func__, 0x1c11);
		return 0x109;
	}
	return 0;
}

int ak_vpss_set_fcs_attr(int dev, struct vpss_fcs_attr *fcs_attr)
{
	const struct vpss_fcs *fcs;
	int i;

	/* dev is compared unsigned (bhi), so negative values are rejected too. */
	if ((unsigned int)dev > 3) {
		ak_print(10, 1, "[%s:%d] dev:%d error!\n", __func__, 0x1c23, dev);
		return 0x101;
	}
	if (fcs_attr == NULL) {
		ak_print(10, 1, "[%s:%d] fcs_attr is null\n", __func__, 0x1c29);
		return 0x100;
	}
	if ((unsigned int)fcs_attr->fcs_mode > 1) {
		ak_print(10, 1, "[%s:%d] fcs_attr->fcs_mode:%d error!\n",
			 __func__, 0x1c30, fcs_attr->fcs_mode);
		return 0x101;
	}

	fcs = &fcs_attr->manual_fcs;
	if (fcs->fcs_enable > 1) {
		ak_print(10, 1,
			 "[%s:%d] fcs_attr->manual_fcs.fcs_enable:%d error!\n",
			 __func__, 0x1c37, fcs->fcs_enable);
		return 0x101;
	}
	if (fcs->fcs_uv_nr_enable > 1) {
		ak_print(10, 1,
			 "[%s:%d] fcs_attr->manual_fcs.fcs_uv_nr_enable:%d error!\n",
			 __func__, 0x1c3e, fcs->fcs_uv_nr_enable);
		return 0x101;
	}
	if (fcs->fcs_th > 255) {
		ak_print(10, 1,
			 "[%s:%d] fcs_attr->manual_fcs.fcs_th:%d error!\n",
			 __func__, 0x1c45, fcs->fcs_th);
		return 0x101;
	}
	if (fcs->fcs_gain_slop > 63) {
		ak_print(10, 1,
			 "[%s:%d] fcs_attr->manual_fcs.fcs_gain_slop:%d error!\n",
			 __func__, 0x1c4c, fcs->fcs_gain_slop);
		return 0x101;
	}
	if (fcs->fcs_uv_nr_th > 0x3ff) {
		ak_print(10, 1,
			 "[%s:%d] fcs_attr->manual_fcs.fcs_uv_nr_th:%d error!\n",
			 __func__, 0x1c53, fcs->fcs_uv_nr_th);
		return 0x101;
	}

	for (i = 0; i < 16; i++) {
		fcs = &fcs_attr->linkage_fcs[i];
		if (fcs->fcs_enable > 1) {
			ak_print(10, 1,
				 "[%s:%d] fcs_attr->linkage_fcs[%d].fcs_enable:%d error!\n",
				 __func__, 0x1c5c, i, fcs->fcs_enable);
			return 0x101;
		}
		if (fcs->fcs_uv_nr_enable > 1) {
			ak_print(10, 1,
				 "[%s:%d] fcs_attr->linkage_fcs[%d].fcs_uv_nr_enable:%d error!\n",
				 __func__, 0x1c63, i, fcs->fcs_uv_nr_enable);
			return 0x101;
		}
		if (fcs->fcs_th > 255) {
			ak_print(10, 1,
				 "[%s:%d] fcs_attr->linkage_fcs[%d].fcs_th:%d error!\n",
				 __func__, 0x1c6a, i, fcs->fcs_th);
			return 0x101;
		}
		if (fcs->fcs_gain_slop > 63) {
			ak_print(10, 1,
				 "[%s:%d] fcs_attr->linkage_fcs[%d].fcs_gain_slop:%d error!\n",
				 __func__, 0x1c71, i, fcs->fcs_gain_slop);
			return 0x101;
		}
		if (fcs->fcs_uv_nr_th > 0x3ff) {
			ak_print(10, 1,
				 "[%s:%d] fcs_attr->linkage_fcs[%d].fcs_uv_nr_th:%d error!\n",
				 __func__, 0x1c78, i, fcs->fcs_uv_nr_th);
			return 0x101;
		}
	}

	if (AK_ISP_set_fcs_attr(dev, fcs_attr) != 0) {
		ak_print(10, 1, "[%s:%d] AK_ISP_set_fcs_attr fail\n", __func__,
			 0x1c81);
		return 0x109;
	}
	return 0;
}

int ak_vpss_get_fcs_attr(int dev, struct vpss_fcs_attr *fcs_attr)
{
	int ret;

	/* dev is compared unsigned (bhi), so negative values are rejected too. */
	if ((unsigned int)dev > 3) {
		ak_print(10, 1, "[%s:%d] dev:%d error!\n", __func__, 0x1c94, dev);
		return 0x101;
	}
	if (fcs_attr == NULL) {
		ak_print(10, 1, "[%s:%d] fcs_attr is null\n", __func__, 0x1c9a);
		return 0x100;
	}
	ret = AK_ISP_get_fcs_attr(dev, fcs_attr);
	if (ret != 0) {
		ak_print(10, 1, "[%s:%d] AK_ISP_get_fcs_attr fail\n", __func__, 0x1ca2);
		return 0x109;
	}
	return 0;
}

int ak_vpss_set_saturation_attr(int dev, struct vpss_saturation_attr *sat_attr)
{
	int i;

	if ((unsigned int)dev > 3) {
		ak_print(10, 1, "[%s:%d] dev:%d error!\n", __func__, 0x1cb4,
			 dev);
		return 0x101;
	}
	if (sat_attr == NULL) {
		ak_print(10, 1, "[%s:%d] sat_attr is null\n", __func__, 0x1cba);
		return 0x100;
	}
	if ((unsigned int)sat_attr->SE_mode > 1) {
		ak_print(10, 1, "[%s:%d] sat_attr->SE_mode:%d error!\n",
			 __func__, 0x1cc1, sat_attr->SE_mode);
		return 0x101;
	}

	if (sat_attr->manual_sat.SE_enable > 1) {
		ak_print(10, 1, "[%s:%d] sat_attr->manual_sat.SE_enable:%d error!\n",
			 __func__, 0x1cc8, sat_attr->manual_sat.SE_enable);
		return 0x101;
	}
	if (sat_attr->manual_sat.SE_th1 > 0x3ff) {
		ak_print(10, 1, "[%s:%d] sat_attr->manual_sat.SE_th1:%d error!\n",
			 __func__, 0x1ccf, sat_attr->manual_sat.SE_th1);
		return 0x101;
	}
	if (sat_attr->manual_sat.SE_th2 > 0x3ff) {
		ak_print(10, 1, "[%s:%d] sat_attr->manual_sat.SE_th2:%d error!\n",
			 __func__, 0x1cd6, sat_attr->manual_sat.SE_th2);
		return 0x101;
	}
	if (sat_attr->manual_sat.SE_th3 > 0x3ff) {
		ak_print(10, 1, "[%s:%d] sat_attr->manual_sat.SE_th3:%d error!\n",
			 __func__, 0x1cdd, sat_attr->manual_sat.SE_th3);
		return 0x101;
	}
	if (sat_attr->manual_sat.SE_th4 > 0x3ff) {
		ak_print(10, 1, "[%s:%d] sat_attr->manual_sat.SE_th4:%d error!\n",
			 __func__, 0x1ce4, sat_attr->manual_sat.SE_th4);
		return 0x101;
	}
	if (sat_attr->manual_sat.SE_scale_slop1 > 0xff) {
		ak_print(10, 1, "[%s:%d] sat_attr->manual_sat.SE_scale_slop1:%d error!\n",
			 __func__, 0x1ceb, sat_attr->manual_sat.SE_scale_slop1);
		return 0x101;
	}
	if (sat_attr->manual_sat.SE_scale_slop2 > 0xff) {
		ak_print(10, 1, "[%s:%d] sat_attr->manual_sat.SE_scale_slop2:%d error!\n",
			 __func__, 0x1cf2, sat_attr->manual_sat.SE_scale_slop2);
		return 0x101;
	}
	if (sat_attr->manual_sat.SE_scale1 > 0xff) {
		ak_print(10, 1, "[%s:%d] sat_attr->manual_sat.SE_scale1:%d error!\n",
			 __func__, 0x1cf9, sat_attr->manual_sat.SE_scale1);
		return 0x101;
	}
	if (sat_attr->manual_sat.SE_scale2 > 0xff) {
		ak_print(10, 1, "[%s:%d] sat_attr->manual_sat.SE_scale2:%d error!\n",
			 __func__, 0x1d00, sat_attr->manual_sat.SE_scale2);
		return 0x101;
	}
	if (sat_attr->manual_sat.SE_scale3 > 0xff) {
		ak_print(10, 1, "[%s:%d] sat_attr->manual_sat.SE_scale3:%d error!\n",
			 __func__, 0x1d07, sat_attr->manual_sat.SE_scale3);
		return 0x101;
	}

	for (i = 0; i < 16; i++) {
		if (sat_attr->linkage_sat[i].SE_enable > 1) {
			ak_print(10, 1, "[%s:%d] sat_attr->linkage_sat[%d].SE_enable:%d error!\n",
				 __func__, 0x1d10, i,
				 sat_attr->linkage_sat[i].SE_enable);
			return 0x101;
		}
		if (sat_attr->linkage_sat[i].SE_th1 > 0x3ff) {
			ak_print(10, 1, "[%s:%d] sat_attr->linkage_sat[%d].SE_th1:%d error!\n",
				 __func__, 0x1d17, i,
				 sat_attr->linkage_sat[i].SE_th1);
			return 0x101;
		}
		if (sat_attr->linkage_sat[i].SE_th2 > 0x3ff) {
			ak_print(10, 1, "[%s:%d] sat_attr->linkage_sat[%d].SE_th2:%d error!\n",
				 __func__, 0x1d1e, i,
				 sat_attr->linkage_sat[i].SE_th2);
			return 0x101;
		}
		if (sat_attr->linkage_sat[i].SE_th3 > 0x3ff) {
			ak_print(10, 1, "[%s:%d] sat_attr->linkage_sat[%d].SE_th3:%d error!\n",
				 __func__, 0x1d25, i,
				 sat_attr->linkage_sat[i].SE_th3);
			return 0x101;
		}
		if (sat_attr->linkage_sat[i].SE_th4 > 0x3ff) {
			ak_print(10, 1, "[%s:%d] sat_attr->linkage_sat[%d].SE_th4:%d error!\n",
				 __func__, 0x1d2c, i,
				 sat_attr->linkage_sat[i].SE_th4);
			return 0x101;
		}
		if (sat_attr->linkage_sat[i].SE_scale_slop1 > 0xff) {
			ak_print(10, 1, "[%s:%d] sat_attr->linkage_sat[%d].SE_scale_slop1:%d error!\n",
				 __func__, 0x1d33, i,
				 sat_attr->linkage_sat[i].SE_scale_slop1);
			return 0x101;
		}
		if (sat_attr->linkage_sat[i].SE_scale_slop2 > 0xff) {
			ak_print(10, 1, "[%s:%d] sat_attr->linkage_sat[%d].SE_scale_slop2:%d error!\n",
				 __func__, 0x1d3a, i,
				 sat_attr->linkage_sat[i].SE_scale_slop2);
			return 0x101;
		}
		if (sat_attr->linkage_sat[i].SE_scale1 > 0xff) {
			ak_print(10, 1, "[%s:%d] sat_attr->linkage_sat[%d].SE_scale1:%d error!\n",
				 __func__, 0x1d41, i,
				 sat_attr->linkage_sat[i].SE_scale1);
			return 0x101;
		}
		if (sat_attr->linkage_sat[i].SE_scale2 > 0xff) {
			ak_print(10, 1, "[%s:%d] sat_attr->linkage_sat[%d].SE_scale2:%d error!\n",
				 __func__, 0x1d48, i,
				 sat_attr->linkage_sat[i].SE_scale2);
			return 0x101;
		}
		if (sat_attr->linkage_sat[i].SE_scale3 > 0xff) {
			ak_print(10, 1, "[%s:%d] sat_attr->linkage_sat[%d].SE_scale3:%d error!\n",
				 __func__, 0x1d4f, i,
				 sat_attr->linkage_sat[i].SE_scale3);
			return 0x101;
		}
	}

	if (AK_ISP_set_saturation_attr(dev, sat_attr) != 0) {
		ak_print(10, 1, "[%s:%d] AK_ISP_set_saturation_attr fail\n",
			 __func__, 0x1d58);
		return 0x109;
	}
	return 0;
}

int ak_vpss_get_saturation_attr(int dev, struct vpss_saturation_attr *sat_attr)
{
	int ret;

	if ((unsigned int)dev > 3) {
		ak_print(10, 1, "[%s:%d] dev:%d error!\n", __func__, 0x1d6b, dev);
		return 0x101;
	}

	if (sat_attr == NULL) {
		ak_print(10, 1, "[%s:%d] sat_attr is null\n", __func__, 0x1d71);
		return 0x100;
	}

	ret = AK_ISP_get_saturation_attr(dev, sat_attr);
	if (ret != 0) {
		ak_print(10, 1, "[%s:%d] AK_ISP_get_saturation_attr fail\n",
			 __func__, 0x1d79);
		return 0x109;
	}

	return 0;
}

int ak_vpss_set_sharp_reduce_factor(int dev,
				    struct vpss_sharp_reduce_factor_attr *attr)
{
	struct vpss_sharp_attr *p_sharp;
	int ret;
	int i;
	int j;
	int k;

	/* dev is compared unsigned (bhi), so negative values are rejected too. */
	if ((unsigned int)dev > 3) {
		ak_print(10, 1, "[%s:%d] dev:%d error!\n", __func__, 0x1d8f, dev);
		return 0x101;
	}
	if (attr == NULL) {
		ak_print(10, 1, "[%s:%d] attr is NULL\n", __func__, 0x1d95);
		return 0x100;
	}

	for (i = 0; i < 24; i++) {
		for (j = 0; j < 32; j++) {
			if (attr->manual_attr.sharp_reduce_factor[i][j] > 15) {
				ak_print(10, 1,
					 "[%s:%d] sharp_reduce_factor must be [0, 15]!\n",
					 __func__, 0x1da2);
				return 0x101;
			}
		}
	}

	for (k = 0; k < 16; k++) {
		for (i = 0; i < 24; i++) {
			for (j = 0; j < 32; j++) {
				if (attr->linkage_attr[k].sharp_reduce_factor[i][j] > 15) {
					ak_print(10, 1,
						 "[%s:%d] sharp_reduce_factor must be [0, 15]!\n",
						 __func__, 0x1db3);
					return 0x101;
				}
			}
		}
	}

	p_sharp = ak_mem_alloc(10, sizeof(*p_sharp));
	if (p_sharp == NULL) {
		ak_print(10, 1, "[%s:%d] p_sharp malloc failed.\n",
			 __func__, 0x1dc4);
		return 0x102;
	}
	memset(p_sharp, 0, sizeof(*p_sharp));

	if (AK_ISP_get_sharp_attr(dev, p_sharp) != 0) {
		ak_print(10, 1, "[%s:%d] AK_ISP_get_sharp_attr failed.\n",
			 __func__, 0x1dd2);
		ak_mem_free(p_sharp);
		return 0x109;
	}

	memcpy(p_sharp->manual_sharp_attr.sharp_reduce_factor,
	       attr->manual_attr.sharp_reduce_factor,
	       sizeof(p_sharp->manual_sharp_attr.sharp_reduce_factor));
	for (k = 0; k < 16; k++) {
		memcpy(p_sharp->linkage_sharp_attr[k].sharp_reduce_factor,
		       attr->linkage_attr[k].sharp_reduce_factor,
		       sizeof(p_sharp->linkage_sharp_attr[k].sharp_reduce_factor));
	}

	ret = AK_ISP_set_sharp_attr(dev, p_sharp);
	ak_mem_free(p_sharp);
	if (ret != 0) {
		ak_print(10, 1, "[%s:%d] AK_ISP_set_sharp_attr failed.\n",
			 __func__, 0x1df0);
		return 0x109;
	}

	return 0;
}

/*
 * The driver's sharp attribute block is 0xb5f8 bytes: a 4-byte mode followed
 * by 17 sharp entries of 0xab4 bytes (one manual, 16 linkage). The reduce
 * factor table (0x600 bytes) is at +0x3c of each entry. The public attr holds
 * the 17 tables back to back.
 */
int ak_vpss_get_sharp_reduce_factor(int dev,
		struct vpss_sharp_reduce_factor_attr *attr)
{
	unsigned char *out = (unsigned char *)attr;
	unsigned char *p_sharp;
	int i;

	if ((unsigned int)dev > 3) {
		ak_print(10, 1, "[%s:%d] dev:%d error!\n", __func__, 0x1e02,
			 dev);
		return 0x101;
	}
	if (attr == NULL) {
		ak_print(10, 1, "[%s:%d] attr is NULL\n", __func__, 0x1e08);
		return 0x100;
	}

	p_sharp = ak_mem_alloc(MODULE_ID_VPSS, 0xb5f8);
	if (p_sharp == NULL) {
		ak_print(10, 1, "[%s:%d] p_sharp malloc failed.\n", __func__,
			 0x1e15);
		return 0x102;
	}
	memset(p_sharp, 0, 0xb5f8);

	if (AK_ISP_get_sharp_attr(dev, p_sharp) != 0) {
		ak_print(10, 1, "[%s:%d] AK_ISP_get_sharp_attr failed.\n",
			 __func__, 0x1e24);
		ak_mem_free(p_sharp);
		return 0x109;
	}

	memcpy(out, p_sharp + 0x40, 0x600);
	for (i = 0; i < 16; i++)
		memcpy(out + 0x600 + i * 0x600, p_sharp + 0xaf4 + i * 0xab4,
		       0x600);

	ak_mem_free(p_sharp);
	return 0;
}

int ak_vpss_get_3d_nr_ref_size_stat(int dev,
				    struct vpss_3d_nr_ref_size_stat_info *ref_size)
{
	int ret;

	if ((unsigned int)dev > 3) {
		ak_print(10, 1, "[%s:%d] dev:%d error!\n", __func__, 0x1e48, dev);
		return 0x101;
	}

	if (ref_size == NULL) {
		ak_print(10, 1, "[%s:%d] ref_size is NULL\n", __func__, 0x1e4e);
		return 0x100;
	}

	ret = AK_ISP_get_3d_nr_ref_size_stat_info(dev, ref_size);
	if (ret != 0) {
		ak_print(10, 1, "[%s:%d] AK_ISP_get_3d_nr_ref_size_stat_info failed.\n",
			 __func__, 0x1e55);
		return 0x109;
	}

	return 0;
}

/*
 * Luminance of the 32 x 24 blocks, computed from the AWB block statistics:
 * each channel sum is averaged over the block's pixels and the averages are
 * weighted into Y.
 */
int ak_vpss_get_blk_lumi(int dev, struct vpss_blk_lumi_attr *blk_lumi)
{
	struct vpss_isp_awb_stat_info awb_stat_info;
	VI_DEV_ATTR dev_attr;
	struct vpss_isp_awb_block_stat_info *stat;
	int block_pixels;
	int row, col;

	memset(&awb_stat_info, 0, sizeof(awb_stat_info));
	memset(&dev_attr, 0, sizeof(dev_attr));

	if ((unsigned int)dev > 3) {
		ak_print(10, 1, "[%s:%d] dev:%d error!\n", __func__, 0x1e72,
			 dev);
		return 0x101;
	}
	if (blk_lumi == NULL) {
		ak_print(10, 1, "[%s:%d] blk_lumi is NULL\n", __func__,
			 0x1e78);
		return 0x100;
	}
	if (ak_vpss_get_awb_stat_info(dev, &awb_stat_info) != 0) {
		ak_print(10, 1, "[%s:%d] can not get awb stat info!\n",
			 __func__, 0x1e83);
		return 0x109;
	}
	if (ak_vi_get_dev_attr(dev, &dev_attr) != 0) {
		ak_print(10, 1, "[%s:%d] can not get dev attr!\n", __func__,
			 0x1e8e);
		return 0x109;
	}

	/*
	 * The divisor is not checked: a crop under 32 x 24 makes it zero,
	 * as in stock.
	 */
	block_pixels = (dev_attr.crop.width / 32) * (dev_attr.crop.height / 24);
	stat = &awb_stat_info.wb_block_stat_info;

	for (row = 0; row < 24; row++) {
		for (col = 0; col < 32; col++) {
			unsigned int r, g, b;

			r = stat->r_awb_block_stat[row][col] /
			    (unsigned int)block_pixels;
			g = stat->g_awb_block_stat[row][col] /
			    (unsigned int)block_pixels;
			b = stat->b_awb_block_stat[row][col] /
			    (unsigned int)block_pixels;
			blk_lumi->blk_lumi[row][col] =
				((r >> 2) * 38 + (g >> 2) * 75 +
				 (b >> 2) * 15) >> 7;
		}
	}
	return 0;
}

/*
 * Percentage of the 24x32 AWB blocks whose colour is too far from the
 * infrared one, counted over the blocks with a luminance within
 * [low_lumi_th, high_lumi_th].
 *
 * The local names are descriptive only; stock keeps no names for them.
 * non_infrared_ratio_th is not read here.
 */
int ak_vpss_get_non_infrared_ratio(int dev,
		struct ak_non_infrared_ratio_attr *nir_attr,
		unsigned int *pnon_infrared_ratio)
{
	struct vpss_blk_lumi_attr blk_lumi;
	unsigned int dis[24][32];
	struct vpss_isp_awb_stat_info awb_stat;
	VI_DEV_ATTR dev_attr;
	char line[4096];
	char item[8];
	unsigned int awb_night_dis_max;
	double r_avg, g_avg, b_avg, pixels;
	double diff, diff_min, rg, revise;
	double r_val, g_val, b_val, r_gain, g_gain, b_gain;
	int blk_pixels, low_lumi, high_lumi, range;
	int r, g, b, sum;
	int cnt = 0, non_infrared_cnt = 0, non_infrared_ratio;
	int i, j;

	memset(&blk_lumi, 0, sizeof(blk_lumi));
	memset(dis, 0, sizeof(dis));
	memset(&awb_stat, 0, sizeof(awb_stat));
	memset(&dev_attr, 0, sizeof(dev_attr));

	/* dev is compared unsigned (bhi), so negative values are rejected too. */
	if ((unsigned int)dev > 3) {
		ak_print(10, 1, "[%s:%d] dev:%d error!\n", __func__, 0x1ed0,
			 dev);
		return 0x101;
	}
	if (nir_attr == NULL || pnon_infrared_ratio == NULL) {
		ak_print(10, 1, "[%s:%d] param is NULL\n", __func__, 0x1ed6);
		return 0x100;
	}
	if (nir_attr->awb_night_dis_max == 0) {
		ak_print(10, 1, "[%s:%d] awb_night_dis_max is 0.\n", __func__,
			 0x1edc);
		return 0x101;
	}
	if (nir_attr->gain_r == 0) {
		ak_print(10, 1, "[%s:%d] gain_r is 0.\n", __func__, 0x1ee2);
		return 0x101;
	}
	if (nir_attr->gain_b == 0) {
		ak_print(10, 1, "[%s:%d] gain_b is 0.\n", __func__, 0x1ee8);
		return 0x101;
	}
	if (nir_attr->gain_rb == 0) {
		ak_print(10, 1, "[%s:%d] gain_rb is 0.\n", __func__, 0x1eee);
		return 0x101;
	}
	if (nir_attr->low_lumi_th > 255) {
		ak_print(10, 1, "[%s:%d] low_lumi_th error.\n", __func__,
			 0x1ef4);
		return 0x101;
	}
	if (nir_attr->high_lumi_th == 0 || nir_attr->high_lumi_th > 255) {
		ak_print(10, 1, "[%s:%d] high_lumi_th error.\n", __func__,
			 0x1efa);
		return 0x101;
	}
	if (nir_attr->revised_dis_max_ratio > 1024) {
		ak_print(10, 1,
			 "[%s:%d] revised_dis_max_ratio error, use default value 5.\n",
			 __func__, 0x1f00);
		/* The caller's structure is modified. */
		nir_attr->revised_dis_max_ratio = 5;
	}
	awb_night_dis_max = nir_attr->awb_night_dis_max;

	if (ak_vpss_get_awb_stat_info(dev, &awb_stat) != 0) {
		ak_print(10, 1, "[%s:%d] can not get awb stat info!\n",
			 __func__, 0x1f0d);
		return 0x109;
	}
	if (ak_vi_get_dev_attr(dev, &dev_attr) != 0) {
		ak_print(10, 1, "[%s:%d] can not get dev attr!\n", __func__,
			 0x1f18);
		return 0x109;
	}

	/*
	 * Colour temperature 9: compare the red and blue excess over green. A
	 * negative result raises the distance limit further down.
	 */
	revise = 0;
	if (awb_stat.total_cnt[9] != 0) {
		pixels = awb_stat.total_cnt[9];
		r_avg = awb_stat.total_R[9] / pixels;
		g_avg = awb_stat.total_G[9] / pixels;
		b_avg = awb_stat.total_B[9] / pixels;

		if (g_avg == 0)
			g_avg = 1;
		diff = r_avg - g_avg;
		diff_min = g_avg * 0.08;
		if (diff > diff_min) {
			rg = r_avg / g_avg - 1;
			if (fabs(rg) < 1)
				revise = 1 - b_avg / g_avg;
			else
				revise = (b_avg / g_avg - 1) / rg;
		}
	}

	if (ak_vpss_get_blk_lumi(dev, &blk_lumi) != 0) {
		ak_print(10, 1, "[%s:%d] can not get blk lumi !\n", __func__,
			 0x1f42);
		return 0x109;
	}

	/* Pixels per block. Not checked for 0 before it is used as a divisor. */
	blk_pixels = dev_attr.crop.width / 32 * (dev_attr.crop.height / 24);
	low_lumi = nir_attr->low_lumi_th;
	high_lumi = nir_attr->high_lumi_th;

	for (i = 0; i < 24; i++) {
		for (j = 0; j < 32; j++) {
			unsigned int lumi = blk_lumi.blk_lumi[i][j];

			if (lumi < (unsigned int)low_lumi ||
			    lumi > (unsigned int)high_lumi)
				continue;

			r = awb_stat.wb_block_stat_info.r_awb_block_stat[i][j] /
				(unsigned int)blk_pixels;
			g = awb_stat.wb_block_stat_info.g_awb_block_stat[i][j] /
				(unsigned int)blk_pixels;
			b = awb_stat.wb_block_stat_info.b_awb_block_stat[i][j] /
				(unsigned int)blk_pixels;
			cnt++;

			sum = r + g + b;
			if (sum != 0) {
				r_val = (double)r / sum;
				g_val = (double)g / sum;
				b_val = (double)b / sum;
			} else {
				r_val = r;
				g_val = g;
				b_val = b;
			}

			/* Green uses the gain_rb/offset_rb pair. */
			r_gain = r_val - (double)nir_attr->offset_r * lumi /
				1024 / 256;
			r_gain = ABS(r_gain) * nir_attr->gain_r / 1024;
			g_gain = g_val - (double)nir_attr->offset_rb * lumi /
				1024 / 256;
			g_gain = ABS(g_gain) * nir_attr->gain_rb / 1024;
			b_gain = b_val - (double)nir_attr->offset_b * lumi /
				1024 / 256;
			b_gain = ABS(b_gain) * nir_attr->gain_b / 1024;

			dis[i][j] = (unsigned int)((ABS(g_gain - r_gain) +
						    ABS(g_gain - b_gain) +
						    ABS(r_gain - b_gain)) *
						   10000);
		}
	}

	/* No block in range: widen the range until one is found. */
	if (cnt == 0 && (low_lumi > 0 || high_lumi <= 254)) {
		do {
			/*
			 * Both ends move even when only one still can. Suspected
			 * vendor bug: once low_lumi is negative the unsigned
			 * comparison below rejects every block.
			 */
			low_lumi--;
			high_lumi++;
			cnt = 0;

			for (i = 0; i < 24; i++) {
				for (j = 0; j < 32; j++) {
					unsigned int lumi =
						blk_lumi.blk_lumi[i][j];

					if (lumi < (unsigned int)low_lumi ||
					    lumi > (unsigned int)high_lumi)
						continue;

					r = awb_stat.wb_block_stat_info.r_awb_block_stat[i][j] /
						(unsigned int)blk_pixels;
					g = awb_stat.wb_block_stat_info.g_awb_block_stat[i][j] /
						(unsigned int)blk_pixels;
					b = awb_stat.wb_block_stat_info.b_awb_block_stat[i][j] /
						(unsigned int)blk_pixels;
					cnt++;

					sum = r + g + b;
					if (sum != 0) {
						r_val = (double)r / sum;
						g_val = (double)g / sum;
						b_val = (double)b / sum;
					} else {
						r_val = r;
						g_val = g;
						b_val = b;
					}

					/*
					 * Unlike the first pass, the offsets
					 * are not scaled by lumi / 256.
					 */
					r_gain = r_val -
						(double)nir_attr->offset_r / 1024;
					r_gain = ABS(r_gain) *
						nir_attr->gain_r / 1024;
					g_gain = g_val -
						(double)nir_attr->offset_rb / 1024;
					g_gain = ABS(g_gain) *
						nir_attr->gain_rb / 1024;
					b_gain = b_val -
						(double)nir_attr->offset_b / 1024;
					b_gain = ABS(b_gain) *
						nir_attr->gain_b / 1024;

					dis[i][j] = (unsigned int)
						((ABS(g_gain - r_gain) +
						  ABS(g_gain - b_gain) +
						  ABS(r_gain - b_gain)) * 10000);
				}
			}
		} while (cnt == 0 && (low_lumi > 0 || high_lumi <= 254));

		/* Raise the limit with the widening, 10% for the full range. */
		range = (int)nir_attr->high_lumi_th + 1 -
			(int)nir_attr->low_lumi_th;
		if (range == 256)
			range = 255;	/* keeps the divisor nonzero */
		awb_night_dis_max = nir_attr->awb_night_dis_max *
			(unsigned int)(((256 - range) * 100 +
					(high_lumi - low_lumi + 1 - range) * 10) /
				       (256 - range)) / 100;
	}

	if (revise < 0)
		awb_night_dis_max += nir_attr->revised_dis_max_ratio *
			awb_night_dis_max / 100;

	/* Blocks outside the luminance range have a distance of 0. */
	for (i = 0; i < 24; i++) {
		for (j = 0; j < 32; j++) {
			if (dis[i][j] > awb_night_dis_max)
				non_infrared_cnt++;
		}
	}

	ak_print(10, 6, "[%s:%d] start dis printf:\n", __func__, 0x1ffc);
	memset(line, 0, sizeof(line));
	memset(item, 0, sizeof(item));
	strcpy(line, "\n");
	for (i = 0; i < 24; i++) {
		for (j = 0; j < 32; j++) {
			/* Only the even columns are printed. */
			if (j & 1)
				continue;
			memset(item, 0, sizeof(item));
			snprintf(item, sizeof(item), "%6u ", dis[i][j]);
			strcat(line, item);
		}
		strcat(line, "\n");
	}
	ak_print(10, 6, "[%s:%d] %s", __func__, 0x2011, line);
	ak_print(10, 6, "[%s:%d] end dis printf.\n", __func__, 0x2013);

	if (cnt == 0)
		non_infrared_ratio = 0;
	else
		non_infrared_ratio = non_infrared_cnt * 100 / cnt;

	ak_print(10, 5,
		 "[%s:%d] non_infrared_cnt : %d, cnt : %d, non_infrared_ratio : %d! awb_night_dis_max:%d\n",
		 __func__, 0x201b, non_infrared_cnt, cnt, non_infrared_ratio,
		 awb_night_dis_max);

	*pnon_infrared_ratio = non_infrared_ratio;
	return 0;
}

/*
 * ISP attribute 0x1d is a 24-byte frame-rate block with two layouts. The
 * two-level one has the word layout of AK_ISP_FRAME_RATE_ATTR (ak_isp_drv.h).
 * The three-level one is packed; no header describes it, so its field names
 * come from the vpss_fps_level member stored in each. init_fps_info() reads it
 * back at the same offsets and picks the layout by testing whether the first
 * word has any bit set above its low byte.
 */
int ak_vpss_set_fps_level(int dev, struct vpss_fps_level *fps_level)
{
	struct {
		unsigned int high_fps;
		unsigned int high_fps_exp_time;
		unsigned int high_fps_to_lower_fps_gain;
		unsigned int low_fps;
		unsigned int low_fps_exp_time;
		unsigned int low_fps_to_higher_fps_gain;
	} two_level = { 0 };
	struct {
		unsigned char high_fps;				/* 0x00 */
		unsigned char field_01;
		unsigned char high_fps_to_lower_fps_gain;	/* 0x02 */
		unsigned char field_03;
		unsigned short high_fps_exp_time;		/* 0x04 */
		unsigned char mid_fps;				/* 0x06 */
		unsigned char field_07;
		unsigned char mid_fps_to_low_fps_gain;		/* 0x08 */
		unsigned char field_09;
		unsigned short mid_fps_exp_time;		/* 0x0a */
		unsigned char low_fps;				/* 0x0c */
		unsigned char low_fps_to_higher_fps_gain;	/* 0x0d */
		unsigned short field_0e;
		unsigned short low_fps_exp_time;		/* 0x10 */
		unsigned short field_12;
		unsigned int field_14;
	} three_level = { 0 };
	int ret;

	if ((unsigned int)dev > 3) {
		ak_print(10, 1, "[%s:%d] dev:%d error!\n", __func__, 0x2032,
			 dev);
		return 0x101;
	}
	if (fps_level == NULL) {
		ak_print(10, 1, "[%s:%d] fps_level is null!\n", __func__,
			 0x2038);
		return 0x100;
	}

	/* The result of isp_set_attr() is ignored in both cases. */
	if (fps_level->mid_fps != 0 && fps_level->mid_fps_exp_time != 0 &&
	    fps_level->mid_fps_to_low_fps_gain != 0) {
		/* The int inputs are truncated to the packed field widths. */
		three_level.high_fps = fps_level->high_fps;
		three_level.high_fps_exp_time = fps_level->high_fps_exp_time;
		three_level.high_fps_to_lower_fps_gain =
			fps_level->high_fps_to_lower_fps_gain;
		three_level.mid_fps = fps_level->mid_fps;
		three_level.mid_fps_exp_time = fps_level->mid_fps_exp_time;
		three_level.mid_fps_to_low_fps_gain =
			fps_level->mid_fps_to_low_fps_gain;
		three_level.low_fps = fps_level->low_fps;
		three_level.low_fps_exp_time = fps_level->low_fps_exp_time;
		three_level.low_fps_to_higher_fps_gain =
			fps_level->low_fps_to_higher_fps_gain;
		isp_set_attr(dev, 0x1d, &three_level, sizeof(three_level));
	} else {
		two_level.high_fps = fps_level->high_fps;
		two_level.high_fps_exp_time = fps_level->high_fps_exp_time;
		two_level.high_fps_to_lower_fps_gain =
			fps_level->high_fps_to_lower_fps_gain;
		two_level.low_fps = fps_level->low_fps;
		two_level.low_fps_exp_time = fps_level->low_fps_exp_time;
		two_level.low_fps_to_higher_fps_gain =
			fps_level->low_fps_to_higher_fps_gain;
		isp_set_attr(dev, 0x1d, &two_level, sizeof(two_level));
	}

	ret = init_fps_info(dev);

	/* The exposure limit is updated even when init_fps_info() failed. */
	ak_thread_mutex_lock(&fps_switch_lock[dev]);
	set_exptimemax_by_curfps(dev);
	ak_thread_mutex_unlock(&fps_switch_lock[dev]);

	return ret != 0 ? 0x109 : 0;
}

int ak_vpss_get_fps_level(int dev, struct vpss_fps_level *fps_level)
{
	if ((unsigned int)dev > 3) {
		ak_print(10, 1, "[%s:%d] dev:%d error!\n", __func__, 0x2075,
			 dev);
		return 0x101;
	}
	if (fps_level == NULL) {
		ak_print(10, 1, "[%s:%d] fps_level is null!\n", __func__,
			 0x207b);
		return 0x100;
	}
	if (fps_cfg[dev][13] == 0) {
		ak_print(10, 5, "[%s:%d] dev:%d fps cfg is not init!\n",
			 __func__, 0x2081, dev);
		return 0x105;
	}

	fps_level->low_fps_exp_time = fps_cfg[dev][5];
	fps_level->low_fps_to_higher_fps_gain = fps_cfg[dev][9];
	if (fps_cfg[dev][12] != 2) {
		fps_level->mid_fps = fps_cfg[dev][3];
		fps_level->mid_fps_exp_time = fps_cfg[dev][6];
		fps_level->mid_fps_to_low_fps_gain = fps_cfg[dev][10];
	} else {
		fps_level->mid_fps = 0;
		fps_level->mid_fps_exp_time = 0;
		fps_level->mid_fps_to_low_fps_gain = 0;
	}
	fps_level->high_fps = fps_cfg[dev][4];
	fps_level->high_fps_exp_time = fps_cfg[dev][7];
	fps_level->high_fps_to_lower_fps_gain = fps_cfg[dev][8];
	fps_level->low_fps = fps_cfg[dev][2];

	ak_print(10, 4,
		 "[%s:%d] hight light:\n\tframe_rate=%d, max_exp_time=%d, to lower_light_gain=%d\n",
		 __func__, 0x209e, fps_level->high_fps,
		 fps_level->high_fps_exp_time,
		 fps_level->high_fps_to_lower_fps_gain);
	ak_print(10, 4,
		 "[%s:%d] low light:\n\tframe_rate=%d, max_exp_time=%d, to higher_light_gain=%d\n",
		 __func__, 0x20a3, fps_level->low_fps,
		 fps_level->low_fps_exp_time,
		 fps_level->low_fps_to_higher_fps_gain);
	ak_print(10, 4,
		 "[%s:%d] mid light:\n\tframe_rate=%d, max_exp_time=%d, to low_light_gain=%d\n",
		 __func__, 0x20a8, fps_level->mid_fps,
		 fps_level->mid_fps_exp_time,
		 fps_level->mid_fps_to_low_fps_gain);
	return 0;
}

