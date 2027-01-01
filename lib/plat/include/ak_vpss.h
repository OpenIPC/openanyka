// SPDX-License-Identifier: MIT
/*
 * The interface of Anyka's AK3918AV130 libraries, as programs built for the
 * SDK expect it: the declarations of the SDK's ak_vpss.h without its comments.
 */
#ifndef __AK_VPSS_H__
#define __AK_VPSS_H__

#include "ak_vpss_struct.h"

const char *ak_vpss_get_version(void);

const char* ak_vpss_get_ispsdk_version(void);

int ak_vpss_md_get_stat(int dev, struct vpss_md_info *md);

int ak_vpss_od_get(int dev, struct vpss_od_info *od);

int ak_vpss_af_get_stat(int dev, struct vpss_af_stat_info *af_stat);

int ak_vpss_af_set_attr(int dev, struct vpss_af_attr *af_attr);

int ak_vpss_af_get_attr(int dev, struct vpss_af_attr *af_attr);

int ak_vpss_effect_get(int dev, enum vpss_effect_type type, int *value);

int ak_vpss_effect_set(int dev, enum vpss_effect_type type, const int value);

int ak_vpss_mask_set_area(int dev, const struct vpss_mask_area_info *area);

int ak_vpss_mask_get_area(int dev, struct vpss_mask_area_info *area);

int ak_vpss_mask_set_color(int dev, const struct vpss_mask_color_info *color);

int ak_vpss_mask_get_color(int dev, struct vpss_mask_color_info *color);

int ak_vpss_get_fps_ctrl_stat(int dev, enum vpss_gain_stat *stat, int *need_fps);

int ak_vpss_change_sensor_fps(int dev, int need_fps);

int ak_vpss_set_fps_level(int dev, struct vpss_fps_level *fps_level);

int ak_vpss_get_fps_level(int dev, struct vpss_fps_level *fps_level);

int ak_vpss_get_sensor_fps(int dev, int *fps);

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

int ak_vpss_set_ae_suspend(int dev,  int ae_suspend_flag);

int ak_vpss_get_awb_stat_info(int dev, struct vpss_isp_awb_stat_info *awb_stat_info);

int ak_vpss_get_cur_lumi(int dev, int *lumi);

int ak_vpss_set_auto_day_night_param(int dev, struct ak_auto_day_night_threshold *param);

int ak_vpss_get_auto_day_night_level(int dev, int pre_ir_level, int *new_ir_level);

int ak_vpss_set_force_anti_flicker_flag(int dev, int force_flag);

int ak_vpss_get_force_anti_flicker_flag(int dev, int *force_flag);

int ak_vpss_set_force_anti_flicker_flag_ex(int dev, int force_flag, int sub_antiflicker_value);

int ak_vpss_get_force_anti_flicker_flag_ex(int dev, int *force_flag, int *sub_antiflicker_value);

int ak_vpss_set_anti_flicker_strength(int dev, int strength);

int ak_vpss_get_anti_flicker_strength(int dev, int *strength);

int ak_vpss_get_wdr_attr(int dev, struct vpss_wdr_attr *p_wdr);

int ak_vpss_set_wdr_attr(int dev, struct vpss_wdr_attr *p_wdr);

int ak_vpss_get_weight_attr(int dev, struct vpss_isp_weight_attr *weight_attr);

int ak_vpss_set_weight_attr(int dev, struct vpss_isp_weight_attr *weight_attr);

int ak_vpss_get_rgb_average(int dev,
        unsigned int *r_avr, unsigned int *g_avr, unsigned int *b_avr);

int ak_vpss_get_wb_type(int dev, struct vpss_isp_wb_type_attr *wb_type);

int ak_vpss_set_wb_type(int dev, const struct vpss_isp_wb_type_attr *wb_type);

int ak_vpss_get_3d_nr_attr(int dev, struct vpss_isp_3d_nr_attr *nr_3d_attr);

int ak_vpss_set_3d_nr_attr(int dev, const struct vpss_isp_3d_nr_attr *nr_3d_attr);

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

int ak_vpss_set_contrast_attr(int dev, const struct vpss_contrast_attr *contrast);

int ak_vpss_get_contrast_attr(int dev, struct vpss_contrast_attr *contrast);

int ak_vpss_set_lce_attr(int dev, const struct vpss_lce_attr *lce);

int ak_vpss_get_lce_attr(int dev, struct vpss_lce_attr *lce);

int ak_vpss_set_y_gamma_attr(int dev, const struct vpss_y_gamma_attr *y_gamma);

int ak_vpss_get_y_gamma_attr(int dev, struct vpss_y_gamma_attr *y_gamma);

int ak_vpss_set_raw_lut_attr(int dev, struct vpss_raw_lut_attr *raw_lut);

int ak_vpss_get_raw_lut_attr(int dev, struct vpss_raw_lut_attr *raw_lut);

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

#if 0
int ak_vpss_get_awb_stable(int dev, char *awb_stable_flag);
#endif

int ak_vpss_switch_flip_mirror(int dev, int flip_en, int mirror_en);

int ak_vpss_get_flip_mirror(int dev, int *flip_en, int *mirror_en);

int ak_vpss_set_soft_ps_param(int dev, struct ak_soft_ps_attr *param);

int ak_vpss_get_soft_ps_level(int dev, int pre_ir_level, int *new_ir_level);

int ak_vpss_get_soft_wh_level(int dev, int pre_ir_level, int *new_ir_level);

int ak_vpss_wait_exp_stable(int dev, unsigned int exp_stable_check_frame_num,unsigned int timeout_ms);

int ak_vpss_get_ev(int dev, unsigned int *ev);

int ak_vpss_get_rgb_dis(int dev, unsigned int gain_r, int offset_r, unsigned int gain_b, int offset_b, int *dis);

int ak_vpss_get_blk_lumi(int dev, struct vpss_blk_lumi_attr *blk_lumi);

int ak_vpss_get_non_infrared_ratio(int dev,
    struct ak_non_infrared_ratio_attr *nir_attr, unsigned int *pnon_infrared_ratio);

int ak_vpss_get_3d_nr_ref_size_stat(int dev, struct vpss_3d_nr_ref_size_stat_info *ref_size);

#if defined  __CHIP_AK3918AV130_SERIES

int ak_vpss_get_3dnr_rc_all(int dev, struct ak_vpss_3d_nr_rc *rc_all);

int ak_vpss_set_3dnr_rc(int dev, enum vpss_isp_grp grp, struct vpss_isp_3d_nr_rc *rc);
#endif

#endif
