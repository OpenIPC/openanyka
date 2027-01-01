// SPDX-License-Identifier: MIT
/* libplat_isp_sdk/ak_isp_sdk.c: reconstructed from the machine code of Anyka's AK3918AV130
 * libplat_isp_sdk, which is published without its source.
 */

const char *AK_ISP_get_version(void);
int AK_ISP_set_exposure_attr(int index, void *arg);
int AK_ISP_get_exposure_attr(int index, void *arg);
int AK_ISP_get_ae_run_info(int index, void *arg);
int AK_ISP_get_ae_stat_info(int index, void *arg);
int AK_ISP_set_frame_rate(int index, void *arg);
int AK_ISP_get_frame_rate(int index, void *arg);
int AK_ISP_set_wb_attr(int index, void *arg);
int AK_ISP_get_wb_attr(int index, void *arg);
int AK_ISP_set_awb_ex_attr(int index, void *arg);
int AK_ISP_get_awb_ex_attr(int arg1, void *arg2);
int AK_ISP_set_awb_calib_info(int arg1, void *arg2);
int AK_ISP_get_awb_calib_info(int arg1, void *arg2);
int Ak_ISP_get_awb_stat_info(int arg1, void *arg2);
int Ak_ISP_get_awb_run_info(int arg1, void *arg2);
int AK_ISP_set_af_attr(int arg1, void *arg2);
int AK_ISP_get_af_attr(int arg1, void *arg2);
int AK_ISP_get_af_stat_info(int arg1, void *arg2);
int AK_ISP_set_blc_attr(int arg1, void *arg2);
int AK_ISP_get_blc_attr(int arg1, void *arg2);
int AK_ISP_set_lsc_attr(int index, void *arg);
int AK_ISP_get_lsc_attr(int index, void *arg);
int AK_ISP_set_raw_lut_attr(int index, void *arg);
int AK_ISP_get_raw_lut_attr(int index, void *arg);
int AK_ISP_set_dpc_attr(int index, void *arg);
int AK_ISP_get_dpc_attr(int index, void *arg);
int AK_ISP_set_nr1_attr(int index, void *arg);
int AK_ISP_get_nr1_attr(int index, void *arg);
int AK_ISP_set_gb_attr(int index, void *arg);
int AK_ISP_get_gb_attr(int index, void *arg);
int AK_ISP_set_demo_attr(int index, void *arg);
int AK_ISP_get_demo_attr(int index, void *arg);
int AK_ISP_set_ccm_attr(int index, void *arg);
int AK_ISP_get_ccm_attr(int index, void *arg);
int AK_ISP_set_rgb_gamma_attr(int index, void *arg);
int AK_ISP_get_rgb_gamma_attr(int index, void *arg);
int AK_ISP_set_contrast_attr(int index, void *arg);
int AK_ISP_get_contrast_attr(int index, void *arg);
int AK_ISP_set_lce_attr(int index, void *arg);
int AK_ISP_get_lce_attr(int index, void *arg);
int AK_ISP_set_Y_gamma_attr(int index, void *arg);
int AK_ISP_get_Y_gamma_attr(int index, void *arg);
int AK_ISP_set_saturation_attr(int index, void *arg);
int AK_ISP_get_saturation_attr(int index, void *arg);
int AK_ISP_set_3d_nr_attr(int index, void *arg);
int AK_ISP_get_3d_nr_attr(int index, void *arg);
int AK_ISP_get_3d_nr_stat_info(int index, void *arg);
int AK_ISP_get_3d_nr_ref_size_stat_info(int index, void *arg);
int AK_ISP_set_sharp_attr(int index, void *arg);
int AK_ISP_get_sharp_attr(int index, void *arg);
int AK_ISP_set_sharp_ex_attr(int index, void *arg);
int AK_ISP_get_sharp_ex_attr(int index, void *arg);
int AK_ISP_set_fcs_attr(int index, void *arg);
int AK_ISP_get_fcs_attr(int index, void *arg);
int AK_ISP_set_nr2_attr(int index, void *arg);
int AK_ISP_get_nr2_attr(int index, void *arg);
int AK_ISP_set_uvnr_attr(int index, void *arg);
int AK_ISP_get_uvnr_attr(int index, void *arg);
int AK_ISP_set_hue_attr(int index, void *arg);
int AK_ISP_get_hue_attr(int index, void *arg);
int AK_ISP_set_effect_attr(int index, void *arg);
int AK_ISP_get_effect_attr(int index, void *arg);
int AK_ISP_set_misc_attr(int index, void *arg);
int AK_ISP_get_misc_attr(int index, void *arg);
int AK_ISP_set_isp_capturing(int index, int resume);
int Ak_ISP_Set_Sensor_Fps(int index, void *arg);
int Ak_ISP_Get_Sensor_Fps(int index);
int Ak_ISP_Get_Work_Scene(int index);
int AK_ISP_set_ex_zweight_attr(int index, void *arg);
int AK_ISP_get_ex_zweight_attr(int index, void *arg);

static const char isp_sdk_version[];
extern int isp_sdk_ioctl(int index, unsigned int command, void *arg);
extern int isp_sdk_ioctl(int arg1, unsigned int cmd, void *arg2);

/* SDK ak_isp_sdk.o .rodata+0x0 (24 bytes). */
static const char isp_sdk_version[24] = "libplat_isp_sdk V9.1.00";

const char *AK_ISP_get_version(void)
{
	return isp_sdk_version;
}

int AK_ISP_set_exposure_attr(int index, void *arg)
{
	return isp_sdk_ioctl(index, 0x8004498a, arg);
}

int AK_ISP_get_exposure_attr(int index, void *arg)
{
	return isp_sdk_ioctl(index, 0x8004498b, arg);
}

int AK_ISP_get_ae_run_info(int index, void *arg)
{
	return isp_sdk_ioctl(index, 0x80044952, arg);
}

int AK_ISP_get_ae_stat_info(int index, void *arg)
{
	return isp_sdk_ioctl(index, 0x80044991, arg);
}

int AK_ISP_set_frame_rate(int index, void *arg)
{
	return isp_sdk_ioctl(index, 0x4004494e, arg);
}

int AK_ISP_get_frame_rate(int index, void *arg)
{
	return isp_sdk_ioctl(index, 0x8004494f, arg);
}

int AK_ISP_set_wb_attr(int index, void *arg)
{
	return isp_sdk_ioctl(index, 0x80044986, arg);
}

int AK_ISP_get_wb_attr(int index, void *arg)
{
	return isp_sdk_ioctl(index, 0x80044987, arg);
}

int AK_ISP_set_awb_ex_attr(int index, void *arg)
{
	return isp_sdk_ioctl(index, 0x40044973, arg);
}

int AK_ISP_get_awb_ex_attr(int arg1, void *arg2)
{
	return isp_sdk_ioctl(arg1, 0x80044974, arg2);
}

int AK_ISP_set_awb_calib_info(int arg1, void *arg2)
{
	return isp_sdk_ioctl(arg1, 0x80044988, arg2);
}

int AK_ISP_get_awb_calib_info(int arg1, void *arg2)
{
	return isp_sdk_ioctl(arg1, 0x80044989, arg2);
}

int Ak_ISP_get_awb_stat_info(int arg1, void *arg2)
{
	return isp_sdk_ioctl(arg1, 0x80044959, arg2);
}

int Ak_ISP_get_awb_run_info(int arg1, void *arg2)
{
	return isp_sdk_ioctl(arg1, 0x80044990, arg2);
}

int AK_ISP_set_af_attr(int arg1, void *arg2)
{
	return isp_sdk_ioctl(arg1, 0x40044960, arg2);
}

int AK_ISP_get_af_attr(int arg1, void *arg2)
{
	return isp_sdk_ioctl(arg1, 0x80044961, arg2);
}

int AK_ISP_get_af_stat_info(int arg1, void *arg2)
{
	return isp_sdk_ioctl(arg1, 0x80044962, arg2);
}

int AK_ISP_set_blc_attr(int arg1, void *arg2)
{
	return isp_sdk_ioctl(arg1, 0x40044902, arg2);
}

int AK_ISP_get_blc_attr(int arg1, void *arg2)
{
	return isp_sdk_ioctl(arg1, 0x80044901, arg2);
}

int AK_ISP_set_lsc_attr(int index, void *arg)
{
	return isp_sdk_ioctl(index, 0x40044904, arg);
}

int AK_ISP_get_lsc_attr(int index, void *arg)
{
	return isp_sdk_ioctl(index, 0x80044903, arg);
}

int AK_ISP_set_raw_lut_attr(int index, void *arg)
{
	return isp_sdk_ioctl(index, 0x4004490a, arg);
}

int AK_ISP_get_raw_lut_attr(int index, void *arg)
{
	return isp_sdk_ioctl(index, 0x80044909, arg);
}

int AK_ISP_set_dpc_attr(int index, void *arg)
{
	return isp_sdk_ioctl(index, 0x40044910, arg);
}

int AK_ISP_get_dpc_attr(int index, void *arg)
{
	return isp_sdk_ioctl(index, 0x8004490f, arg);
}

int AK_ISP_set_nr1_attr(int index, void *arg)
{
	return isp_sdk_ioctl(index, 0x4004490c, arg);
}

int AK_ISP_get_nr1_attr(int index, void *arg)
{
	return isp_sdk_ioctl(index, 0x8004490b, arg);
}

int AK_ISP_set_gb_attr(int index, void *arg)
{
	return isp_sdk_ioctl(index, 0x40044906, arg);
}

int AK_ISP_get_gb_attr(int index, void *arg)
{
	return isp_sdk_ioctl(index, 0x80044905, arg);
}

int AK_ISP_set_demo_attr(int index, void *arg)
{
	return isp_sdk_ioctl(index, 0x4004490e, arg);
}

int AK_ISP_get_demo_attr(int index, void *arg)
{
	return isp_sdk_ioctl(index, 0x8004490d, arg);
}

int AK_ISP_set_ccm_attr(int index, void *arg)
{
	return isp_sdk_ioctl(index, 0x40044912, arg);
}

int AK_ISP_get_ccm_attr(int index, void *arg)
{
	return isp_sdk_ioctl(index, 0x80044911, arg);
}

int AK_ISP_set_rgb_gamma_attr(int index, void *arg)
{
	return isp_sdk_ioctl(index, 0x4004491a, arg);
}

int AK_ISP_get_rgb_gamma_attr(int index, void *arg)
{
	return isp_sdk_ioctl(index, 0x80044919, arg);
}

int AK_ISP_set_contrast_attr(int index, void *arg)
{
	return isp_sdk_ioctl(index, 0x40044939, arg);
}

int AK_ISP_get_contrast_attr(int index, void *arg)
{
	return isp_sdk_ioctl(index, 0x8004493a, arg);
}

int AK_ISP_set_lce_attr(int index, void *arg)
{
	return isp_sdk_ioctl(index, 0x8004498e, arg);
}

int AK_ISP_get_lce_attr(int index, void *arg)
{
	return isp_sdk_ioctl(index, 0x8004498f, arg);
}

int AK_ISP_set_Y_gamma_attr(int index, void *arg)
{
	return isp_sdk_ioctl(index, 0x40044975, arg);
}

int AK_ISP_get_Y_gamma_attr(int index, void *arg)
{
	return isp_sdk_ioctl(index, 0x80044976, arg);
}

int AK_ISP_set_saturation_attr(int index, void *arg)
{
	return isp_sdk_ioctl(index, 0x4004493b, arg);
}

int AK_ISP_get_saturation_attr(int index, void *arg)
{
	return isp_sdk_ioctl(index, 0x8004493c, arg);
}

int AK_ISP_set_3d_nr_attr(int index, void *arg)
{
	return isp_sdk_ioctl(index, 0x4004492f, arg);
}

int AK_ISP_get_3d_nr_attr(int index, void *arg)
{
	return isp_sdk_ioctl(index, 0x80044930, arg);
}

int AK_ISP_get_3d_nr_stat_info(int index, void *arg)
{
	return isp_sdk_ioctl(index, 0x80044970, arg);
}

int AK_ISP_get_3d_nr_ref_size_stat_info(int index, void *arg)
{
	return isp_sdk_ioctl(index, 0x80044985, arg);
}

int AK_ISP_set_sharp_attr(int index, void *arg)
{
	return isp_sdk_ioctl(index, 0x40044925, arg);
}

int AK_ISP_get_sharp_attr(int index, void *arg)
{
	return isp_sdk_ioctl(index, 0x80044926, arg);
}

int AK_ISP_set_sharp_ex_attr(int index, void *arg)
{
	return isp_sdk_ioctl(index, 0x40044927, arg);
}

int AK_ISP_get_sharp_ex_attr(int index, void *arg)
{
	return isp_sdk_ioctl(index, 0x80044928, arg);
}

int AK_ISP_set_fcs_attr(int index, void *arg)
{
	return isp_sdk_ioctl(index, 0x40044936, arg);
}

int AK_ISP_get_fcs_attr(int index, void *arg)
{
	return isp_sdk_ioctl(index, 0x80044935, arg);
}

int AK_ISP_set_nr2_attr(int index, void *arg)
{
	return isp_sdk_ioctl(index, 0x4004492b, arg);
}

int AK_ISP_get_nr2_attr(int index, void *arg)
{
	return isp_sdk_ioctl(index, 0x8004492c, arg);
}

int AK_ISP_set_uvnr_attr(int index, void *arg)
{
	return isp_sdk_ioctl(index, 0x4004497d, arg);
}

int AK_ISP_get_uvnr_attr(int index, void *arg)
{
	return isp_sdk_ioctl(index, 0x8004497e, arg);
}

int AK_ISP_set_hue_attr(int index, void *arg)
{
	return isp_sdk_ioctl(index, 0x40044977, arg);
}

int AK_ISP_get_hue_attr(int index, void *arg)
{
	return isp_sdk_ioctl(index, 0x80044978, arg);
}

int AK_ISP_set_effect_attr(int index, void *arg)
{
	return isp_sdk_ioctl(index, 0x40044941, arg);
}

int AK_ISP_get_effect_attr(int index, void *arg)
{
	return isp_sdk_ioctl(index, 0x80044942, arg);
}

int AK_ISP_set_misc_attr(int index, void *arg)
{
	return isp_sdk_ioctl(index, 0x4004496e, arg);
}

int AK_ISP_get_misc_attr(int index, void *arg)
{
	return isp_sdk_ioctl(index, 0x8004496f, arg);
}

/* The second argument is stored in a stack slot and its address is passed
 * as the ioctl argument; the value returned by isp_sdk_ioctl() is returned. */
int AK_ISP_set_isp_capturing(int index, int resume)
{
	return isp_sdk_ioctl(index, 0x40044972, &resume);
}

int Ak_ISP_Set_Sensor_Fps(int index, void *arg)
{
	return isp_sdk_ioctl(index, 0x4004497a, arg);
}

/* The ioctl result is ignored; the value it wrote to the zeroed slot is returned. */
int Ak_ISP_Get_Sensor_Fps(int index)
{
	int value = 0;

	isp_sdk_ioctl(index, 0x8004497b, &value);
	return value;
}

/* The ioctl result is ignored; the value it wrote to the zeroed slot is returned. */
int Ak_ISP_Get_Work_Scene(int index)
{
	int value = 0;

	isp_sdk_ioctl(index, 0x8004497c, &value);
	return value;
}

/* AK_ISP_SET_EX_ZWEIGHT: the SDK header defines this set command with _IOR. */
int AK_ISP_set_ex_zweight_attr(int index, void *arg)
{
	return isp_sdk_ioctl(index, 0x8004499e, arg);
}

int AK_ISP_get_ex_zweight_attr(int index, void *arg)
{
	return isp_sdk_ioctl(index, 0x8004499f, arg);
}

