// SPDX-License-Identifier: MIT
/*
 * The interface of Anyka's AK3918AV130 libraries, as programs built for the
 * SDK expect it: the declarations of the SDK's ak_vpss_struct_av130.h without its comments.
 */
#ifndef __AK_VPSS_STRUCT_AV130_H__
#define __AK_VPSS_STRUCT_AV130_H__

#define VPSS_MD_DIMENSION_H_MAX     32
#define VPSS_MD_DIMENSION_V_MAX     24

#define VPSS_OD_AF_STATICS_MAX      5
#define VPSS_OD_RGB_HIST_MAX        256

#define VPSS_MASK_AREA_MAX	        4

enum vpss_isp_op_type{
    VPSS_OP_TYPE_MANUAL = 0,
    VPSS_OP_TYPE_AUTO = 1,
    VPSS_OP_TYPE_BUTT,
};

enum vpss_isp_grp{
    VPSS_GRP_MANUAL = 0,
    VPSS_GRP_LINK_ENV1 = 1,
    VPSS_GRP_LINK_ENV2,
    VPSS_GRP_LINK_ENV3,
    VPSS_GRP_LINK_ENV4,
    VPSS_GRP_LINK_ENV5,
    VPSS_GRP_LINK_ENV6,
    VPSS_GRP_LINK_ENV7,
    VPSS_GRP_LINK_ENV8,
    VPSS_GRP_LINK_ENV9,
    VPSS_GRP_LINK_ENV10,
    VPSS_GRP_LINK_ENV11,
    VPSS_GRP_LINK_ENV12,
    VPSS_GRP_LINK_ENV13,
    VPSS_GRP_LINK_ENV14,
    VPSS_GRP_LINK_ENV15,
    VPSS_GRP_LINK_ENV16,
    VPSS_GRP_ALL
};

struct vpss_md_info {
    unsigned short stat[VPSS_MD_DIMENSION_V_MAX][VPSS_MD_DIMENSION_H_MAX];
};

struct vpss_od_info {
    unsigned int af_statics[VPSS_OD_AF_STATICS_MAX];
    unsigned int rgb_total;
    unsigned int rgb_hist[VPSS_OD_RGB_HIST_MAX];
};

struct vpss_af_stat_info {
   unsigned int  af_statics[5];
};

struct vpss_af_attr {
    unsigned short  af_win0_left;
    unsigned short  af_win0_right;
    unsigned short  af_win0_top;
    unsigned short  af_win0_bottom;

    unsigned short  af_win1_left;
    unsigned short  af_win1_right;
    unsigned short  af_win1_top;
    unsigned short  af_win1_bottom;

    unsigned short  af_win2_left;
    unsigned short  af_win2_right;
    unsigned short  af_win2_top;
    unsigned short  af_win2_bottom;

    unsigned short  af_win3_left;
    unsigned short  af_win3_right;
    unsigned short  af_win3_top;
    unsigned short  af_win3_bottom;

    unsigned short  af_win4_left;
    unsigned short  af_win4_right;
    unsigned short  af_win4_top;
    unsigned short  af_win4_bottom;

    unsigned short   af_th;

};

struct vpss_isp_exp_type {
    enum vpss_isp_op_type   exp_type;
};

struct vpss_isp_ae_run_info {
    unsigned char   current_calc_avg_lumi;
    unsigned char   current_calc_avg_compensation_lumi;

    unsigned char	current_target_lumi;
    unsigned char	is_stable;

    int  current_a_gain;
    int  current_d_gain;
    int  current_isp_d_gain;
    int  current_exp_time;

    unsigned int  current_a_gain_step;
    unsigned int  current_d_gain_step;
    unsigned int  current_isp_d_gain_step;
    unsigned int  current_exp_time_step;
};

struct vpss_isp_ae_init_info {
    long  a_gain;
    long  d_gain;
    long  isp_d_gain;
    long  exp_time;
};

enum vpss_isp_win_weight_type {
   VPSS_AE_CENTER_WGHT= 0,
   VPSS_AE_AVERAGE = 1,
   VPSS_AE_SPOT ,
   VPSS_AE_WGHT_END ,
};

struct vpss_isp_weight {
   unsigned short	zone_weight[8][16];
};

struct vpss_isp_weight_attr {
    enum vpss_isp_win_weight_type   ae_win_weight_type;
    struct vpss_isp_weight      	win_weight[4];
};

struct vpss_isp_ex_zweight_attr {
    unsigned short	win_weight[8][16];
    unsigned short	ex_zone_weight_str;
};

struct vpss_isp_ae_ex_convergence_attr {
    unsigned int   ae_ex_convergence_en;
    unsigned int   control_zone1;
    unsigned int   control_zone2;
    unsigned int   control_zone3;
    unsigned int   control_zone4;
    unsigned int   control_step1;
    unsigned int   control_step2;
    unsigned int   control_step3;
    unsigned int   control_step4;
    unsigned int   control_step_max;
};

enum vpss_isp_ae_strgy_model {
    VPSS_AE_EXP_HIGHLIGHT_PRIOR = 0,
    VPSS_AE_EXP_LOWLIGHT_PRIOR,
    VPSS_AE_STRGY_MODEL_BUFF,
};

struct vpss_isp_ae_strgy_attr {
    unsigned int	hist_weight[16];
};

struct vpss_isp_ae_route_node_attr {
    unsigned int   exp_time;
    unsigned int   again;
    unsigned int   dgain;
    unsigned int   isp_dgain;
};

struct vpss_isp_ae_route_attr{
    unsigned int   ae_route_en;
    unsigned int   ae_route_node_num;
    struct vpss_isp_ae_route_node_attr  ae_route_node[16];
};

struct vpss_isp_ae_attr {
    unsigned int    exp_time_max;
    unsigned int    exp_time_min;
    unsigned int    d_gain_max;
    unsigned int    d_gain_min;
    unsigned int    isp_d_gain_min;
    unsigned int    isp_d_gain_max;
    unsigned int    a_gain_max;
    unsigned int    a_gain_min;
    unsigned int    exp_step;
    unsigned int    exp_stable_range;
    unsigned int    exp_hold_range;
    unsigned int    exp_speed;
    unsigned int    anti_flicker_target_lumi;
    unsigned int    anti_flicker_start_exp;
    unsigned int    exp_lumi_filter_para;
    unsigned int    target_lumiance[16];
    unsigned int    envi_gain_range[16][2];
    unsigned int    blacklight_compensation_en;
    unsigned int    blacklight_detect_scope;
    unsigned int    blacklight_rate_max;
    unsigned int    blacklight_rate_min;
    enum vpss_isp_win_weight_type           ae_win_weight_type;
    struct vpss_isp_weight                  win_weight[4];
    struct vpss_isp_ae_ex_convergence_attr  ae_ex_convergence_para;
    enum vpss_isp_ae_strgy_model            ae_strgy_type;
    struct vpss_isp_ae_strgy_attr           ae_strgy_para[3];
    struct vpss_isp_ae_route_attr           exp_route_para;
};

struct vpss_isp_me_attr {
    unsigned int exp_time;
    unsigned int a_gain;
    unsigned int d_gain;
    unsigned int isp_d_gain;
};

struct vpss_isp_awb_block_stat_info{
    unsigned int r_awb_block_stat[24][32];
    unsigned int g_awb_block_stat[24][32];
    unsigned int b_awb_block_stat[24][32];
};

struct vpss_isp_awb_run_info{
    unsigned short	 r_gain;
    unsigned short	 g_gain;
    unsigned short	 b_gain;
    signed short   r_offset;
    signed short   g_offset;
    signed short   b_offset;
    unsigned char    is_stable;
    unsigned short	 current_colortemp_index;
    unsigned short	 colortemp_stable_cnt[10];
    unsigned short current_colortemp;
};

struct vpss_isp_awb_stat_info {
    unsigned long  total_R[10];
    unsigned long  total_G[10];
    unsigned long  total_B[10];
    unsigned long  total_cnt[10];

    struct vpss_isp_awb_block_stat_info	wb_block_stat_info;
    struct vpss_isp_awb_run_info run_info;
};

struct vpss_isp_wb_type_attr {
    enum vpss_isp_op_type wb_type;
};

struct vpss_isp_mwb_attr {
    unsigned short r_gain;
    unsigned short g_gain;
    unsigned short b_gain;
    short r_offset;
    short g_offset;
    short b_offset;
};

enum vpss_isp_awb_algo_type{
    VPSS_AWB_ALGO_DEFAULT = 0,
    VPSS_AWB_ALGO_AVERAGE_WEIGHT = 1,
    VPSS_AWB_ALGO_BLOCK_ASSIST,
    VPSS_AWB_ALGO_GW,
    VPSS_AWB_ALGO_BUTT,
};

typedef struct vpss_isp_awb_stat_calib_para{
    unsigned short	 gr_low[10];
    unsigned short	 gb_low[10];
    unsigned short	 gr_high[10];
    unsigned short	 gb_high[10];
    unsigned short	 rb_low[10];
    unsigned short	 rb_high[10];
}VPSS_ISP_AWB_STAT_CALIB_PARA;

struct vpss_isp_awb_attr {
    unsigned short g_weight[16];
    unsigned short y_low;
    unsigned short y_high;
    unsigned short err_est;
    unsigned short 	 awb_iso_track_enable;
    VPSS_ISP_AWB_STAT_CALIB_PARA awb_stat_calib_para[16];
    #if 0
    unsigned short gr_low[10];
    unsigned short gb_low[10];
    unsigned short gr_high[10];
    unsigned short gb_high[10];
    unsigned short rb_low[10];
    unsigned short rb_high[10];
    #endif
    unsigned short auto_wb_step;
    unsigned short total_cnt_thresh;
    unsigned short colortemp_stable_cnt_thresh;
    unsigned short colortemp_envi[10];
    enum vpss_isp_awb_algo_type alg_type;
};

struct vpss_fps_level {
    int high_fps;
    int high_fps_exp_time;
    int high_fps_to_lower_fps_gain;

    int mid_fps;
    int mid_fps_exp_time;
    int mid_fps_to_low_fps_gain;

    int low_fps;
    int low_fps_exp_time;
    int low_fps_to_higher_fps_gain;
};

struct vpss_isp_wdr {
    unsigned short   hdr_uv_adjust_level;
    unsigned short   hdr_cnoise_suppress_slop;
    unsigned short   wdr_enable;

    unsigned short	wdr_th1;
    unsigned short	wdr_th2;
    unsigned short	wdr_th3;
    unsigned short	wdr_th4;
    unsigned short	wdr_th5;

    unsigned short	area_tb1[65];
    unsigned short	area_tb2[65];
    unsigned short	area_tb3[65];
    unsigned short	area_tb4[65];
    unsigned short	area_tb5[65];
    unsigned short	area_tb6[65];

    unsigned short	area1_key[16];
    unsigned short	area2_key[16];
    unsigned short	area3_key[16];
    unsigned short	area4_key[16];
    unsigned short	area5_key[16];
    unsigned short	area6_key[16];

    unsigned short   hdr_uv_adjust_enable;
    unsigned short   hdr_cnoise_suppress_yth1;
    unsigned short   hdr_cnoise_suppress_yth2;
    unsigned short   hdr_cnoise_suppress_gain;
};

struct vpss_wdr_attr {
    enum vpss_isp_op_type wdr_mode;
    struct vpss_isp_wdr manual_wdr;
    struct vpss_isp_wdr linkage_wdr[16];
};

struct vpss_isp_3d_nr {
    unsigned short		tnr_enable;
    unsigned short		update_ref;
    unsigned short		tnr_refFrame_format;

    unsigned short		t_mf_th1;
    unsigned short		t_mf_th2;
    unsigned short		t_ex_mf;
    unsigned short		statScale[129];
    unsigned short		statScale_key[16];

    unsigned short		ynr_k;
    unsigned short		ynr_calc_k;
    unsigned short		ynr_weight_tbl[17];
    unsigned short		ylp_k1;
    unsigned short		ylp_k2;
    unsigned short		t_y_th1;
    unsigned short		t_y_th2;
    unsigned short		t_y_low;
    unsigned short		t_y_low2;
    unsigned short		t_y_k1;
    unsigned short		t_y_k2;
    unsigned short		t_y_ex_k;
    unsigned short		t_y_kslop;
    unsigned short		t_y_kslop2;
    unsigned short		y_minstep;
    unsigned short		t_y_src_choose_k_th;
    unsigned short		t_y_uvassist;

    unsigned short		uvnr_k;
    unsigned short		uvlp_k1;
    unsigned short		uvlp_k2;
    unsigned short		t_uv_th1;
    unsigned short		t_uv_th2;
    unsigned short		t_uv_diff_scale;
    unsigned short		t_uv_k_low;
    unsigned short		t_uv_k_low2;
    unsigned short		t_uv_k1;
    unsigned short		t_uv_k2;
    unsigned short		t_uv_ex_k;
    unsigned short		t_uv_kslop;
    unsigned short		t_uv_kslop2;
    unsigned short		t_uv_minstep;
    unsigned short		t_uv_src_choose_k_th;

    unsigned short		sharp_k_th;
    unsigned short		sharp_factor_slop;
    unsigned short		sharp_factor_max;
    unsigned short		motion_filter;
    unsigned int		md_th;
    unsigned short 		tnr_debug_output;
    unsigned short      tnr_ref_statistic_en;
};

struct vpss_isp_3d_nr_attr {
    enum vpss_isp_op_type  _3d_nr_mode;
    struct vpss_isp_3d_nr manual_3d_nr;
    struct vpss_isp_3d_nr linkage_3d_nr[16];
};

struct vpss_isp_3d_nr_rc{
    unsigned short tnr_ref_rc_enable;
    unsigned short tnr_refy_rc_bit;
    unsigned short tnr_refuv_rc_bit;
};

struct ak_vpss_3d_nr_rc {
    struct vpss_isp_3d_nr_rc manual_3dnr_ref_rc;
    struct vpss_isp_3d_nr_rc linkage_3dnr_ref_rc[16];
};

struct vpss_lens_coef{
    unsigned short coef_b[10];
    unsigned short coef_c[10];
};

struct vpss_lsc_attr {
    unsigned short          enable;
    unsigned short          xref;
    unsigned short          yref;
    unsigned short          lsc_shift;
    struct vpss_lens_coef   lsc_r_coef;
    struct vpss_lens_coef   lsc_gr_coef;
    struct vpss_lens_coef   lsc_gb_coef;
    struct vpss_lens_coef   lsc_b_coef;
    unsigned short          range[10];
    unsigned short          lsc_mode;
    unsigned char           linkage_strength[17];
};

struct vpss_yuv_effect_attr {
    unsigned short	y_a;
    signed short    y_b;
    signed short    uv_a;
    signed short    uv_b;
    unsigned short	dark_margin_en;
};

struct vpss_rgb_gamma {
    unsigned short	 r_gamma[129];
    unsigned short	 g_gamma[129];
    unsigned short	 b_gamma [129];
    unsigned short	 r_key[16];
    unsigned short	 g_key[16];
    unsigned short	 b_key[16];
    unsigned short	 rgb_gamma_enable;
};

struct vpss_rgb_gamma_attr {
    unsigned short	        gain_threshold;
    struct vpss_rgb_gamma   linkage_rgb_gamma[2];
};

struct vpss_contrast {
     unsigned short     y_contrast;
     signed short       y_shift;
};

struct vpss_auto_contrast {
    unsigned short	dark_pixel_area;
    unsigned short	dark_pixel_rate;
    unsigned short	shift_max;
};

struct vpss_contrast_attr {
    enum vpss_isp_op_type       cc_mode;
    struct vpss_contrast        manual_contrast;
    struct vpss_auto_contrast	linkage_contrast[16];
};

struct vpss_lce {
    unsigned short	  lce_enable;
    unsigned short	  lce_uv_adjust_en;
    unsigned short	  lce_strength[4][8];
    unsigned short	  lce_hist_weight[8];
    unsigned short	  lce_uv_adjust_level;
    unsigned short	  lce_weight_k;
};

struct vpss_lce_attr {
    enum vpss_isp_op_type	lce_mode;
    struct vpss_lce		    manual_lce;
    struct vpss_lce		    linkage_lce[16];
};

struct vpss_y_gamma_attr {
    unsigned short	  ygamma[129];
    unsigned short	  ygamma_key[16];
    unsigned short	  ygamma_uv_adjust_enable;
    unsigned short	  ygamma_uv_adjust_level;
    unsigned short	  ygamma_cnoise_yth1;
    unsigned short	  ygamma_cnoise_yth2;
    unsigned short	  ygamma_cnoise_slop;
    unsigned short	  ygamma_cnoise_gain ;
};

struct sharp_reduce_factor_attr {
    unsigned short sharp_reduce_factor[24][32];
};

struct vpss_sharp_reduce_factor_attr {
    struct sharp_reduce_factor_attr manual_attr;
    struct sharp_reduce_factor_attr linkage_attr[16];
};

struct vpss_3d_nr_ref_size_stat_info{
    unsigned int  ref_size_statis[3];
};

struct vpss_ccm {
    unsigned short cc_enable;
    unsigned short cc_cnoise_yth;
    unsigned short cc_cnoise_gain;
    unsigned short cc_cnoise_slop;
    signed short ccm[3][3];
};

struct vpss_auto_ccm {
    unsigned short cc_color_temp;
    struct vpss_ccm auto_ccm_para;
};

struct vpss_ccm_ctr {
    unsigned short cc_start_gain;
    unsigned short cc_min_saturation;
    unsigned short cc_adjust_slop;
};

struct vpss_manual_ccm_attr {
    struct vpss_ccm_ctr manual_ccm_ctrl;
    struct vpss_ccm manual_ccm_para;
};

struct vpss_auto_ccm_attr {
    unsigned short color_matrix_num;
    struct vpss_ccm_ctr auto_ccm_ctrl;
    struct vpss_auto_ccm auto_ccm_para[10];
};

struct vpss_ccm_attr {
    enum vpss_isp_op_type cc_mode;
    struct vpss_manual_ccm_attr manual_ccm;
    struct vpss_auto_ccm_attr auto_ccm;
};

struct vpss_hue {
    unsigned short hue_sat_en;
    signed char hue_lut_a[65];
    signed char hue_lut_b[65];
    unsigned char hue_lut_s[65];
};

struct vpss_auto_hue {
    unsigned short hue_color_temp;
    struct vpss_hue auto_hue_para;
};

struct vpss_auto_hue_attr {
    unsigned short hue_num;
    struct vpss_auto_hue auto_hue_para[10];
};

struct vpss_hue_attr {
    enum vpss_isp_op_type hue_mode;
    struct vpss_hue manual_hue;
    struct vpss_auto_hue_attr auto_hue;
};

struct vpss_gb {
    unsigned short gb_enable;
    unsigned short gb_en_th;
    unsigned short gb_kstep;
    unsigned short gb_threshold;
};

struct vpss_gb_attr {
    enum vpss_isp_op_type gb_mode;
    struct vpss_gb manual_gb;
    struct vpss_gb linkage_gb[16];
};

struct vpss_ddpc {
    unsigned short ddpc_enable;
    unsigned short ddpc_th_base;
    unsigned short ddpc_th_slop;
    unsigned short ddpc_strength;
    unsigned short white_dpc_enable;
    unsigned short black_dpc_enable;
};

struct vpss_ddpc_attr {
    enum vpss_isp_op_type ddpc_mode;
    struct vpss_ddpc manual_ddpc;
    struct vpss_ddpc linkage_ddpc[16];
};

struct vpss_nr1 {
    unsigned short nr1_enable;
    unsigned short nr1_k;
    unsigned short nr_keepth;
    unsigned short nr1_calc_g_k;
    unsigned short nr1_calc_r_k;
    unsigned short nr1_calc_b_k;
    unsigned short nr1_lc_lut[17];
    unsigned short nr1_lc_lut_key[16];
    unsigned short nr1_weight_rtbl[17];
    unsigned short nr1_weight_gtbl[17];
    unsigned short nr1_weight_btbl[17];
};

struct vpss_nr1_attr {
    enum vpss_isp_op_type nr1_mode;
    struct vpss_nr1 manual_nr1;
    struct vpss_nr1 linkage_nr1[16];
};

struct vpss_nr2 {
    unsigned short nr2_enable;
    unsigned short nr2_pass2_enable;
    unsigned short nr2_k;
    unsigned short ynr_keep_th;
    unsigned short ynr_intensity1;
    unsigned short ynr_intensity2;
    unsigned short nr2_calc_y_k;
    unsigned short nr2_weight_tbl[17];

    unsigned short ynr_y_dpc_enable;
    unsigned short ynr_y_dpc_th;
    unsigned short ynr_y_dpc_5_5;
    unsigned short ynr_y_black_dpc_enable;
    unsigned short ynr_y_white_dpc_enable;
};

struct vpss_nr2_attr {
    enum vpss_isp_op_type nr2_mode;
    struct vpss_nr2 manual_nr2;
    struct vpss_nr2 linkage_nr2[16];
};

struct vpss_uvnr {
    unsigned short uvnr_enable;
    unsigned short uvnr_pass2_enable;
    unsigned short uvnr_k;
    unsigned short uvnr_calc_k;
    unsigned short uvnr_weight_rtbl[17];
};

struct vpss_uvnr_attr {
    enum vpss_isp_op_type uvnr_mode;
    struct vpss_uvnr manual_uvnr;
    struct vpss_uvnr linkage_uvnr[16];
};

struct vpss_sharp {
    unsigned short mf_hpf_k;
    unsigned short mf_hpf_shift;

    unsigned short hf_hpf_k;
    unsigned short hf_hpf_shift;

    unsigned short sharp_method;
    unsigned short sharp_debug_output;
    unsigned short sharp_skin_gain_weaken;

    unsigned short sharp_skin_gain_th;
    unsigned short sharp_skin_detect_enable;

    unsigned short ysharp_enable;
    unsigned short ysharp_nr_enable;
    unsigned short ysharp_nr_k;
    unsigned short ysharp_nrweight_tbl[17];
    unsigned short ysharp_nr_calc_k;
    unsigned short sharp_reduce_factor[24][32];

    unsigned short edge_enable;
    unsigned short Vedge_k;
    unsigned short Vedge_mix_th;
    unsigned short Vedge_mix_slop;
    unsigned short VedgaGainW_ob;
    unsigned short VedgaGainW_k;
    unsigned short VedgaGainB_ob;
    unsigned short VedgaGainB_k;

    unsigned short Hedge_k;
    unsigned short Hedge_mix_th;
    unsigned short Hedge_mix_slop;
    unsigned short HedgaGainW_ob;
    unsigned short HedgaGainW_k;
    unsigned short HedgaGainB_ob;
    unsigned short HedgaGainB_k;

    unsigned short TLedge_k;
    unsigned short TLedgaGainW_ob;
    unsigned short TLedgaGainW_k;
    unsigned short TLedgaGainB_ob;
    unsigned short TLedgaGainB_k;

    unsigned short TRedge_k;
    unsigned short TRedgaGainW_ob;
    unsigned short TRedgaGainW_k;
    unsigned short TRedgaGainB_ob;
    unsigned short TRedgaGainB_k;

    unsigned short EdgeGainMax;

    unsigned short Edge_mix_th;
    unsigned short Edge_mix_slop;

    signed short MF_HPF_LUT[256];
    signed short HF_HPF_LUT[256];
    unsigned short MF_LUT_KEY[16];
    unsigned short HF_LUT_KEY[16];
};

struct vpss_sharp_attr {
    enum vpss_isp_op_type ysharp_mode;
    struct vpss_sharp manual_sharp_attr;
    struct vpss_sharp linkage_sharp_attr[16];
};

struct vpss_fcs {
    unsigned short fcs_th;
    unsigned short fcs_gain_slop;
    unsigned short fcs_enable;
    unsigned short fcs_uv_nr_enable;
    unsigned short fcs_uv_nr_th;
};

struct vpss_fcs_attr {
    enum vpss_isp_op_type fcs_mode;
    struct vpss_fcs manual_fcs;
    struct vpss_fcs linkage_fcs[16];
};

struct vpss_saturation {
    unsigned short SE_enable;
    unsigned short SE_th1;
    unsigned short SE_th2;
    unsigned short SE_th3;
    unsigned short SE_th4;
    unsigned short SE_scale_slop1;
    unsigned short SE_scale_slop2;
    unsigned short SE_scale1;
    unsigned short SE_scale2;
    unsigned short SE_scale3;
};

struct vpss_saturation_attr {
    enum vpss_isp_op_type SE_mode;
    struct vpss_saturation manual_sat;
    struct vpss_saturation linkage_sat[16];
};

struct vpss_raw_lut_attr {
    unsigned short raw_gamma_enable;
    unsigned short raw_rgain;
    unsigned short raw_ggain;
    unsigned short raw_bgain;
    unsigned short raw_rgain_rev;
    unsigned short raw_ggain_rev;
    unsigned short raw_bgain_rev;
    unsigned short r_key[16];
    unsigned short g_key[16];
    unsigned short b_key[16];
    unsigned short raw_r[129];
    unsigned short raw_g[129];
    unsigned short raw_b[129];
};

struct vpss_blk_lumi_attr {
    unsigned int blk_lumi[24][32];
};

#endif
